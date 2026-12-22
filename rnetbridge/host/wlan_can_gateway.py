#!/usr/bin/env python3
"""Authenticated bidirectional SocketCAN/TLS transport for rnetbridge."""
import argparse
import fcntl
import logging
import os
import re
import select
import socket
import ssl
import struct
import time
from pathlib import Path

WIRE = struct.Struct('!4sBBHIQ8s')
CAN = struct.Struct('=IB3x8s')
MAGIC = b'RBC2'
FRAME, HEARTBEAT, ERROR = 1, 2, 3
EXTENDED, RTR = 1, 2
MAX_AGE_MS = 250


def now_ms():
    return time.monotonic_ns() // 1_000_000


def encode(kind, flags=0, length=0, identifier=0, payload=b''):
    return WIRE.pack(MAGIC, kind, flags, length, identifier, now_ms(), payload.ljust(8, b'\0'))


def decode(packet):
    magic, kind, flags, length, identifier, stamp, payload = WIRE.unpack(packet)
    if magic != MAGIC or kind not in (FRAME, HEARTBEAT, ERROR):
        raise ValueError('Invalid transport header')
    if flags & ~(EXTENDED | RTR) or length > 8:
        raise ValueError('Invalid CAN flags or DLC')
    if kind == FRAME and identifier > (0x1fffffff if flags & EXTENDED else 0x7ff):
        raise ValueError('CAN identifier out of range')
    if kind == HEARTBEAT and (flags or length or identifier or any(payload)):
        raise ValueError('Invalid heartbeat')
    return kind, flags, length, identifier, stamp, payload


def validate_can_latency(interface, sysfs_root=Path('/sys/class/net')):
    module = sysfs_root / interface / 'device/driver/module'
    if not module.exists() or module.resolve().name != 'waveusbcan_b':
        return
    try:
        interval = int((module / 'parameters/poll_interval_ms').read_text().strip())
    except (OSError, ValueError) as error:
        raise ValueError('Cannot verify USB-CAN RX polling interval') from error
    if not 1 <= interval <= 2:
        raise ValueError(f'USB-CAN RX polling is {interval} ms; set waveusbcan_b poll_interval_ms=1 before enabling the gateway')


def serve_peer(peer, interface, can_factory=None):
    if can_factory is None:
        validate_can_latency(interface)
    peer.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    peer.settimeout(0.1)
    can = can_factory() if can_factory else socket.socket(socket.PF_CAN, socket.SOCK_RAW, socket.CAN_RAW)
    # Explicitly exclude our own transmitted frames. Other local senders remain visible.
    can.setsockopt(socket.SOL_CAN_RAW, socket.CAN_RAW_RECV_OWN_MSGS, 0)
    can.setsockopt(socket.SOL_CAN_RAW, socket.CAN_RAW_ERR_FILTER, struct.pack('=I', 0x1fffffff))
    can.bind((interface,))
    can.setblocking(False)
    incoming = bytearray()
    offset = None
    last_stamp = 0
    last_received = now_ms()
    last_heartbeat = 0
    received = transmitted = 0
    try:
        while True:
            now = now_ms()
            if now - last_received > MAX_AGE_MS:
                raise TimeoutError('ESP32 heartbeat expired')
            if now - last_heartbeat >= 50:
                peer.sendall(encode(HEARTBEAT))
                last_heartbeat = now
            readable, _, _ = select.select([peer, can], [], [], 0 if peer.pending() else 0.001)
            if peer in readable or peer.pending():
                chunk = peer.recv(WIRE.size * 64)
                if not chunk:
                    return
                incoming.extend(chunk)
                while len(incoming) >= WIRE.size:
                    packet = bytes(incoming[:WIRE.size])
                    del incoming[:WIRE.size]
                    kind, flags, length, identifier, stamp, data = decode(packet)
                    now = now_ms()
                    if offset is None:
                        if kind != HEARTBEAT:
                            raise ValueError('A session must start with a heartbeat')
                        offset = now - stamp
                    age = now - stamp - offset
                    if stamp < last_stamp or age > MAX_AGE_MS or age < -50:
                        raise TimeoutError('Stale or nonmonotonic transport packet')
                    last_stamp = stamp
                    last_received = now
                    if kind == FRAME:
                        can_id = identifier | (socket.CAN_EFF_FLAG if flags & EXTENDED else 0)
                        can_id |= socket.CAN_RTR_FLAG if flags & RTR else 0
                        if can.send(CAN.pack(can_id, length, data)) != CAN.size:
                            raise OSError('Incomplete SocketCAN write')
                        transmitted += 1
                    elif kind == ERROR:
                        raise ValueError('Peer reported CAN transport failure')
            if can in readable:
                # Bound each turn so a busy bus cannot starve the peer watchdog.
                outgoing = bytearray()
                for _ in range(64):
                    try:
                        raw = can.recv(CAN.size)
                    except BlockingIOError:
                        break
                    if len(raw) != CAN.size:
                        raise ValueError('Unexpected CAN frame size')
                    identifier, length, data = CAN.unpack(raw)
                    if length > 8:
                        raise ValueError('Invalid SocketCAN DLC')
                    flags = (EXTENDED if identifier & socket.CAN_EFF_FLAG else 0)
                    flags |= RTR if identifier & socket.CAN_RTR_FLAG else 0
                    kind = ERROR if identifier & socket.CAN_ERR_FLAG else FRAME
                    if can_factory is None and identifier == 0x00c and length == 0:
                        validate_can_latency(interface)
                    mask = 0x1fffffff if flags & EXTENDED or kind == ERROR else 0x7ff
                    outgoing.extend(encode(kind, flags, length, identifier & mask, data))
                    received += 1
                if outgoing:
                    peer.sendall(outgoing)
    finally:
        can.close()
        logging.info('Session ended: CAN→ESP %d, ESP→CAN %d', received, transmitted)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--interface', default='can0')
    parser.add_argument('--bind', default='192.168.77.3')
    parser.add_argument('--port', type=int, default=39020)
    parser.add_argument('--key-file', type=Path, required=True)
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO, format='%(asctime)s %(levelname)s %(message)s')
    if not re.fullmatch(r'[A-Za-z0-9_.-]{1,15}', args.interface):
        parser.error('Invalid SocketCAN interface name')
    try:
        validate_can_latency(args.interface)
    except ValueError as error:
        parser.error(str(error))
    if not getattr(ssl, 'HAS_PSK', False):
        parser.error('Python/OpenSSL with TLS PSK support is required')
    key = bytes.fromhex(args.key_file.read_text().strip())
    if len(key) != 32:
        parser.error('The key file must contain 64 hexadecimal characters')
    if args.key_file.stat().st_mode & 0o077:
        parser.error('The key file must be private (chmod 600)')
    lock_path = Path(f'/tmp/rnet-socketcan-{os.getuid()}-{args.interface}.lock')
    descriptor = os.open(lock_path, os.O_CREAT | os.O_RDWR | os.O_NOFOLLOW, 0o600)
    with os.fdopen(descriptor, 'w') as lease:
        fcntl.flock(lease, fcntl.LOCK_EX | fcntl.LOCK_NB)
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.minimum_version = context.maximum_version = ssl.TLSVersion.TLSv1_2
        context.set_ciphers('PSK-AES128-GCM-SHA256')
        context.set_psk_server_callback(lambda identity: key if identity == 'rnetbridge' else b'')
        with socket.create_server((args.bind, args.port)) as listener:
            logging.info('Gateway %s ↔ TLS %s:%d ready', args.interface, args.bind, args.port)
            while True:
                connection, address = listener.accept()
                try:
                    connection.settimeout(3)
                    with context.wrap_socket(connection, server_side=True) as peer:
                        logging.info('Authenticated ESP32 session from %s', address[0])
                        serve_peer(peer, args.interface)
                except (OSError, ValueError, TimeoutError) as error:
                    logging.warning('Transport stopped: %s', error)
                finally:
                    connection.close()


if __name__ == '__main__':
    main()
