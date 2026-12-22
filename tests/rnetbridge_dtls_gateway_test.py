#!/usr/bin/env python3
"""Real OpenSSL DTLS against inherited memory-CAN; never opens PF_CAN."""
import argparse
import os
from pathlib import Path
import select
import socket
import struct
import subprocess
import tempfile
import time
import unittest

WIRE = struct.Struct('!4sBBHIQI8s')
CAN = struct.Struct('=IB3x8s')
BINARY = Path(__file__).resolve().parents[1] / 'build/rnetbridge-dtls/rnetbridge_dtls_gateway'


def packet(kind, seq, *, flags=0, dlc=0, identifier=0, data=b'', stamp=None):
    return WIRE.pack(b'RBC3', kind, flags, dlc, identifier,
                     time.monotonic_ns() // 1_000_000 if stamp is None else stamp,
                     seq, data.ljust(8, b'\0'))


class DtlsTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.key = os.urandom(32).hex()
        keyfile = Path(self.temp.name) / 'key'
        keyfile.write_text(self.key + '\n')
        keyfile.chmod(0o600)
        self.can, child = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
        self.addCleanup(self.can.close)
        self.addCleanup(child.close)
        self.can.settimeout(0.7)
        # Reserve a port available at both loopback addresses.
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(('127.0.0.1', 0))
            self.port = probe.getsockname()[1]
        self.host_log = tempfile.TemporaryFile()
        self.addCleanup(self.host_log.close)
        self.host = subprocess.Popen([str(BINARY), '--bind', '127.0.0.1', '--peer', '127.0.0.2',
                                     '--port', str(self.port), '--key-file', str(keyfile),
                                     '--memory-fd', str(child.fileno())], pass_fds=(child.fileno(),),
                                    stdout=subprocess.DEVNULL, stderr=self.host_log)
        self.addCleanup(self.stop, self.host)
        time.sleep(0.05)
        self.assertIsNone(self.host.poll())
        self.client = None
        self.buffer = bytearray()

    @staticmethod
    def stop(process):
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(timeout=2)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
        for stream in (process.stdin, process.stdout):
            if stream:
                stream.close()

    def connect(self, key=None):
        # Random disposable test PSK only; never put the production key in argv.
        self.client_log = tempfile.TemporaryFile()
        self.addCleanup(self.client_log.close)
        self.client = subprocess.Popen(['openssl', 's_client', '-dtls1_2', '-quiet',
                                       '-cipher', 'PSK-AES128-GCM-SHA256',
                                       '-psk_identity', 'rnetbridge', '-psk', key or self.key,
                                       '-bind', f'127.0.0.2:{self.port}',
                                       '-connect', f'127.0.0.1:{self.port}'],
                                      stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                      stderr=self.client_log)
        self.addCleanup(self.stop, self.client)

    def read_packet(self, timeout=1):
        deadline = time.monotonic() + timeout
        while len(self.buffer) < 32:
            left = deadline - time.monotonic()
            if left <= 0 or not select.select([self.client.stdout], [], [], max(0, left))[0]:
                raise TimeoutError('No DTLS application packet')
            chunk = os.read(self.client.stdout.fileno(), 4096)
            if not chunk:
                raise EOFError('DTLS client exited')
            self.buffer.extend(chunk)
        result = bytes(self.buffer[:32])
        del self.buffer[:32]
        return WIRE.unpack(result)

    def write(self, data):
        self.client.stdin.write(data)
        self.client.stdin.flush()

    def ready(self):
        self.connect()
        self.assertEqual(self.read_packet()[1], 2)
        self.write(packet(2, 1))
        time.sleep(0.02)

    def test_bidirectional_eff_rtr_and_watchdog(self):
        self.ready()
        self.write(packet(1, 2, flags=3, dlc=8, identifier=2, data=b'12345678'))
        self.assertEqual(CAN.unpack(self.can.recv(64)), (0xc0000002, 8, b'12345678'))
        self.can.send(CAN.pack(0x80000003, 3, b'abc\0\0\0\0\0'))
        while True:
            p = self.read_packet()
            if p[1] == 1:
                break
        self.assertEqual((p[2], p[3], p[4], p[7]), (1, 3, 3, b'abc\0\0\0\0\0'))
        time.sleep(0.32)
        # Session closed after missing heartbeats; stale client cannot send CAN.
        self.write(packet(1, 3, identifier=7))
        with self.assertRaises(TimeoutError):
            self.can.recv(64)

    def test_lost_sequence_closes_before_can_forward(self):
        self.ready()
        self.write(packet(1, 3, identifier=7))  # deliberately omit sequence 2
        with self.assertRaises(TimeoutError):
            self.can.recv(64)

    def test_expired_packet_is_not_forwarded(self):
        self.ready()
        self.write(packet(1, 2, identifier=7, stamp=time.monotonic_ns() // 1_000_000 - 1000))
        with self.assertRaises(TimeoutError):
            self.can.recv(64)

    def test_wrong_psk_never_opens_memory_can(self):
        self.connect(os.urandom(32).hex())
        with self.assertRaises((TimeoutError, EOFError)):
            self.read_packet(0.7)
        with self.assertRaises(TimeoutError):
            self.can.recv(64)
        self.host_log.seek(0)
        self.assertNotIn(b'Memory-CAN active', self.host_log.read())


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--binary', type=Path, default=BINARY)
    args, remaining = parser.parse_known_args()
    BINARY = args.binary.resolve()
    unittest.main(argv=[__file__, *remaining])
