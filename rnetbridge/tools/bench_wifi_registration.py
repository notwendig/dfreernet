#!/usr/bin/env python3
"""Measure ESP32 enrollment response latency using an in-memory CAN bus only.

Never opens a physical CAN socket. Keep the real gateway stopped. The firmware
receives synthetic boot/serial requests and responds through the real TLS link.
"""
import argparse
import importlib.util
import json
from pathlib import Path
import select
import socket
import ssl
import statistics
from collections import Counter
import urllib.request
import struct
import multiprocessing
import time

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('gateway', ROOT / 'host/wlan_can_gateway.py')
gateway = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gateway)


class MemoryCan:
    def __init__(self, endpoint):
        self.endpoint = endpoint
    def setsockopt(self, *args):
        pass
    def bind(self, interface):
        assert interface == ('memory-only',)
    def setblocking(self, value):
        self.endpoint.setblocking(value)
    def fileno(self):
        return self.endpoint.fileno()
    def recv(self, size):
        return self.endpoint.recv(size)
    def send(self, data):
        return self.endpoint.send(data)
    def close(self):
        self.endpoint.close()


def serve_memory_tls(bind, port, key, memory, listening, connected):
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = context.maximum_version = ssl.TLSVersion.TLSv1_2
    context.set_ciphers('PSK-AES128-GCM-SHA256')
    context.set_psk_server_callback(lambda peer: key if peer == 'rnetbridge' else b'')
    with socket.create_server((bind, port)) as listener:
        listener.settimeout(15)
        listening.set()
        connection, _ = listener.accept()
        connection.settimeout(3)
        with context.wrap_socket(connection, server_side=True) as peer:
            connected.set()
            try:
                gateway.serve_peer(peer, 'memory-only', can_factory=lambda: MemoryCan(memory))
            except (OSError, ValueError, TimeoutError):
                pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bind', default='192.168.77.3')
    parser.add_argument('--port', type=int, default=39020)
    parser.add_argument('--key-file', type=Path, default=ROOT / 'private/gateway.key')
    parser.add_argument('--profile', type=Path, default=ROOT / 'private/enrollment.json')
    parser.add_argument('--full-profile', action='store_true', help='Replay initial tables/config and a registered restart on memory CAN')
    parser.add_argument('--rounds', type=int, default=3)
    parser.add_argument('--background', type=int, default=0, help='Memory-CAN frames before/after each query')
    args = parser.parse_args()
    if not 1 <= args.rounds <= 10:
        parser.error('Use 1..10 rounds')
    if not 0 <= args.background <= 32:
        parser.error('Use 0..32 background frames')
    key = bytes.fromhex(args.key_file.read_text().strip())
    profile = json.loads(args.profile.read_text())
    identity = bytes.fromhex(profile['identity'])
    assert len(key) == 32 and len(identity) == 8
    memory, test = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
    test.setblocking(False)
    values = []

    def send(identifier):
        flags = socket.CAN_EFF_FLAG if identifier > 0x7ff else 0
        test.send(gateway.CAN.pack(identifier | flags, 0, bytes(8)))

    def receive_until(predicate, timeout):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if select.select([test], [], [], min(.01, max(0, end-time.monotonic())))[0]:
                identifier, length, payload = gateway.CAN.unpack(test.recv(gateway.CAN.size))
                identifier &= 0x1fffffff
                if predicate(identifier, length, payload):
                    return identifier, length, payload
        raise TimeoutError('No matching ESP32 enrollment response on the memory CAN bus')

    def send_data(identifier, payload):
        flags=socket.CAN_EFF_FLAG if identifier>0x7ff else 0
        test.send(gateway.CAN.pack(identifier|flags,len(payload),payload.ljust(8,b'\0')))

    requests=[bytes.fromhex(v) for v in ['2380000010000000','4380000000000000','2381000006000100',
        '438f000000000000','2381000002000000','438f000000000000','2380000000000000']]
    configuration=profile.get('resume_reference',{}).get('configuration',['00000000','00000000'])
    replies=[bytes.fromhex(v) for v in ['4080000000000000','2080000010000000','4081000000000000',
        '208f0000'+configuration[0],'4081000000000000','208f0000'+configuration[1],'4080000000000000']]

    def full_profile():
        send(0x00c)
        receive_until(lambda identifier,length,payload:identifier&0xfff00000==0x1f700000,2)
        for index in range(4):
            offset=(3-index)*2;word=identity[offset]|(identity[offset+1]<<8)
            send(0x1f800010+index)
            receive_until(lambda identifier,length,payload:identifier==(0x1f900000|(index<<16)|word),.5)
        for word in profile['other_high_words']:send(0x1f930000|word)
        send(0x1f800020)
        receive_until(lambda identifier,length,payload:identifier&0xfffffff0==0x1fa00010,1)
        send(0x1f800030)
        receive_until(lambda identifier,length,payload:identifier==0x1fb00000 and payload==identity,1)
        for slot in range(1,5):send_data(0x1fb00000+slot,bytes.fromhex(profile['identities'][slot]))
        reference=profile['startup_tables'];origin=reference[0]['ms']
        peers=[r for r in reference if (int(r['id'],16)>>16)&15]
        expected=Counter((int(r['id'],16),bytes.fromhex(r['data'])) for r in reference if not ((int(r['id'],16)>>16)&15))
        observed=Counter();peer_index=step=0;marker=False
        started=time.monotonic()+.06;deadline=started+30
        while time.monotonic()<deadline:
            while peer_index<len(peers) and (time.monotonic()-started)*1000>=peers[peer_index]['ms']-origin:
                record=peers[peer_index];peer_index+=1;identifier=int(record['id'],16);payload=bytes.fromhex(record['data'])
                marker|=identifier==0x1ec42040 and payload==bytes.fromhex('0103000000000000')
                send_data(identifier,payload)
            if select.select([test],[],[],.001)[0]:
                identifier,length,payload=gateway.CAN.unpack(test.recv(gateway.CAN.size));identifier&=0x1fffffff
                if identifier==0x780:
                    assert marker and step<7 and payload==requests[step], 'Unexpected initial configuration request'
                    send_data(0x793,replies[step]);step+=1
                elif identifier&0xffff0000==0x1ec00000:
                    observed[(identifier,payload)]+=1
                else:
                    raise AssertionError('Unexpected CAN output during initial registration')
            if peer_index==len(peers) and observed==expected and step==7:
                time.sleep(.1)
                status=json.load(urllib.request.urlopen('http://192.168.77.26/api/status',timeout=2))
                assert not status['bgm_registration_ready'] and not status['ble_active']
                assert status['registration_status'].startswith('Initial registration complete'),status
                print('Full initial profile: all own table records and marker-gated configuration verified; restart required',flush=True)
                break
        else:raise TimeoutError('Initial profile replay incomplete')

        # A separate, matching registered boot must finish readiness before BLE.
        send(0x00c)
        receive_until(lambda identifier,length,payload:identifier&0xfff00000==0x1f700000,2)
        keys=bytes.fromhex(profile['announcement_keys'])
        for slot in range(1,5):
            for part,value in enumerate(bytes.fromhex(profile['identities'][slot])):
                send(0x1f000000|(part<<20)|(slot<<16)|(keys[part]<<8)|value)
        send(0x7b0);step=0;ready=False;deadline=time.monotonic()+10;heartbeat=0
        while time.monotonic()<deadline:
            if time.monotonic()-heartbeat>=.1:
                heartbeat=time.monotonic();send_data(0x00e,bytes.fromhex(profile['identities'][1]))
            if select.select([test],[],[],.005)[0]:
                identifier,length,payload=gateway.CAN.unpack(test.recv(gateway.CAN.size));identifier&=0x1fffffff
                if identifier==0x780:
                    if step<7:
                        assert payload==requests[step];send_data(0x793,replies[step]);step+=1
                    elif payload==bytes.fromhex('4340000000000000'):
                        send_data(0x793,bytes.fromhex('20400000'+profile['resume_reference']['flags']))
                    elif payload==bytes.fromhex('4350000000000000'):
                        send_data(0x793,bytes.fromhex('20500000'+profile['resume_reference']['profiles']))
                    else:raise AssertionError('Unexpected registered config request')
                elif identifier==0x040:
                    assert length==4 and payload[:4] in (bytes(4),bytes.fromhex('80000000'))
                    for slot in range(1,5):send_data(0x040+slot,payload[:4])
                    ready=payload[0]==0x80
                else:raise AssertionError('Unexpected registered-startup CAN output')
            if ready:
                status=json.load(urllib.request.urlopen('http://192.168.77.26/api/status',timeout=2))
                if status['bgm_registration_ready'] and status['ble_active']:
                    print('Registered restart: readiness confirmed and BLE radio enabled; no takeover requested',flush=True)
                    return
        raise TimeoutError('Registered restart incomplete')

    # Separate processes avoid measuring Python GIL contention between the
    # synthetic CAN sender and the production gateway event loop.
    process_context = multiprocessing.get_context('fork')
    listening, connected = process_context.Event(), process_context.Event()
    worker = process_context.Process(target=serve_memory_tls,
        args=(args.bind, args.port, key, memory, listening, connected))
    worker.start()
    try:
        assert listening.wait(5), 'Diagnostic TLS listener failed'
        print('Memory CAN only; waiting for ESP32 TLS connection', flush=True)
        assert connected.wait(15), 'ESP32 did not connect'
        time.sleep(.15)
        for round_number in range(args.rounds):
            send(0x00c)
            receive_until(lambda identifier, length, payload: identifier & 0xfff00000 == 0x1f700000, 2)
            for i in range(20):
                index = i % 4
                offset = (3-index)*2
                word = identity[offset] | (identity[offset+1] << 8)
                expected = 0x1f900000 | (index << 16) | word
                for _ in range(args.background):test.send(gateway.CAN.pack(0x123,8,bytes(8)))
                start = time.monotonic_ns()
                send(0x1f800010+index)
                for _ in range(args.background):test.send(gateway.CAN.pack(0x123,8,bytes(8)))
                receive_until(lambda identifier, length, payload: identifier == expected and length == 0, .5)
                values.append(round((time.monotonic_ns()-start)/1_000_000, 3))
                time.sleep(.02)
            print('Round', round_number+1, 'complete', flush=True)
        if args.full_profile:full_profile()
    finally:
        worker.terminate()
        worker.join(timeout=3)
        memory.close()
    test.close()
    ordered = sorted(values)
    result = {'samples': len(values), 'min_ms': min(values), 'median_ms': statistics.median(values),
              'p95_ms': ordered[int((len(ordered)-1)*.95)], 'max_ms': max(values), 'values_ms': values,
              'physical_can_opened': False, 'background_frames_per_query':args.background*2}
    print(json.dumps(result), flush=True)


if __name__ == '__main__':
    main()
