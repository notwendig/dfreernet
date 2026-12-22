#!/usr/bin/env python3
import importlib.util
import socket
import ssl
import struct
import threading
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

source = Path(__file__).resolve().parents[1] / 'rnetbridge/host/wlan_can_gateway.py'
spec = importlib.util.spec_from_file_location('gateway', source)
gateway = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gateway)


class GatewayTest(unittest.TestCase):
    def test_slow_usb_polling_blocks_gateway_start(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary)
            driver=root/'waveusbcan_b'
            (driver/'parameters').mkdir(parents=True)
            module=root/'can-test/device/driver/module'
            module.parent.mkdir(parents=True)
            module.symlink_to(driver)
            parameter=driver/'parameters/poll_interval_ms'
            parameter.write_text('20\n')
            with self.assertRaisesRegex(ValueError, 'poll_interval_ms=1'):
                gateway.validate_can_latency('can-test',root)
            parameter.write_text('1\n')
            gateway.validate_can_latency('can-test',root)
            # Native/non-polling CAN drivers do not need this workaround.
            gateway.validate_can_latency('vcan-test',root)

    def test_strict_identifier_flags_and_dlc(self):
        for flags, identifier in ((0, 0x7ff), (1, 0x1fffffff), (1, 0x123), (3, 0x123)):
            packet = gateway.encode(gateway.FRAME, flags, 8, identifier, b'12345678')
            value = gateway.decode(packet)
            self.assertEqual(value[1:4], (flags, 8, identifier))
        for flags, length, identifier in ((0, 8, 0x800), (1, 8, 0x20000000), (4, 8, 0), (0, 9, 0)):
            with self.assertRaises(ValueError):
                gateway.decode(gateway.encode(gateway.FRAME, flags, length, identifier))

    @unittest.skipUnless(getattr(ssl, 'HAS_PSK', False), 'TLS PSK is required')
    def test_actual_tls_bidirectional_transport_and_heartbeat_timeout(self):
        key = bytes([0xa5]) * 32
        self.assertEqual(len(key), 32)
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.minimum_version = context.maximum_version = ssl.TLSVersion.TLSv1_2
        context.set_ciphers('PSK-AES128-GCM-SHA256')
        context.set_psk_server_callback(lambda identity: key if identity == 'rnetbridge' else b'')
        client_context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        client_context.check_hostname = False
        client_context.verify_mode = ssl.CERT_NONE
        client_context.minimum_version = client_context.maximum_version = ssl.TLSVersion.TLSv1_2
        client_context.set_ciphers('PSK-AES128-GCM-SHA256')
        client_context.set_psk_client_callback(lambda hint: ('rnetbridge', key))
        network_server, network_client = socket.socketpair()
        can_server, can_bus = socket.socketpair(type=socket.SOCK_DGRAM)
        failures = []

        class FakeCan:
            def setsockopt(self, *args):
                pass

            def bind(self, interface):
                self.interface = interface

            def setblocking(self, value):
                can_server.setblocking(value)

            def fileno(self):
                return can_server.fileno()

            def recv(self, count):
                return can_server.recv(count)

            def send(self, value):
                return can_server.send(value)

            def close(self):
                can_server.close()

        def server():
            try:
                with context.wrap_socket(network_server, server_side=True) as peer:
                    # socketpair provides a real TLS stream, but has no TCP_NODELAY.
                    with patch.object(ssl.SSLSocket, 'setsockopt'), patch.object(gateway.socket, 'socket', return_value=FakeCan()):
                        gateway.serve_peer(peer, 'test-can')
            except TimeoutError:
                failures.append('watchdog')
            except Exception as error:
                failures.append(error)

        thread = threading.Thread(target=server, daemon=True)
        thread.start()
        with client_context.wrap_socket(network_client) as client:
            client.settimeout(2)
            client.sendall(gateway.encode(gateway.HEARTBEAT))
            can_bus.settimeout(2)
            can_bus.send(gateway.CAN.pack(socket.CAN_EFF_FLAG | 0x123, 8, b'CANtoESP'))
            buffer = bytearray()
            while True:
                while len(buffer) < gateway.WIRE.size:
                    buffer.extend(client.recv(gateway.WIRE.size - len(buffer)))
                value = gateway.decode(bytes(buffer))
                buffer.clear()
                if value[0] == gateway.FRAME:
                    break
            self.assertEqual(value[1:4], (gateway.EXTENDED, 8, 0x123))
            self.assertEqual(value[5], b'CANtoESP')
            client.sendall(gateway.encode(gateway.FRAME, gateway.EXTENDED | gateway.RTR, 6, 0x321))
            identifier, length, payload = gateway.CAN.unpack(can_bus.recv(gateway.CAN.size))
            self.assertEqual(identifier, socket.CAN_EFF_FLAG | socket.CAN_RTR_FLAG | 0x321)
            self.assertEqual(length, 6)
            # No further peer heartbeat: the connection must terminate autonomously.
            thread.join(2)
            self.assertFalse(thread.is_alive())
            self.assertEqual(failures, ['watchdog'])
        can_bus.close()


if __name__ == '__main__':
    unittest.main()
