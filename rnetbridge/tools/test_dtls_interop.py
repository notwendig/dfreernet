#!/usr/bin/env python3
"""Build ESP-IDF's Mbed TLS natively, run actual firmware DTLS on memory-CAN."""
import argparse
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
CAN = struct.Struct('=IB3x8s')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mbedtls-source', type=Path, required=True,
                        help='ESP-IDF components/mbedtls/mbedtls source directory')
    parser.add_argument('--build-dir', type=Path, default=ROOT / 'build/rnetbridge-dtls-interop')
    parser.add_argument('--gateway', type=Path, default=ROOT / 'build/rnetbridge-dtls/rnetbridge_dtls_gateway')
    args = parser.parse_args()
    build = args.build_dir.resolve()
    build.mkdir(parents=True, exist_ok=True)
    shims = ROOT / 'tests/rnetbridge_dtls_host_shims'
    lib = build / 'mbedtls'
    subprocess.run(['cmake', '-S', str(args.mbedtls_source.resolve()), '-B', str(lib),
                    '-DGEN_FILES=OFF', '-DENABLE_TESTING=OFF', '-DENABLE_PROGRAMS=OFF',
                    '-DCMAKE_C_COMPILER=/usr/bin/gcc', f'-DCMAKE_C_FLAGS=-I{shims}'], check=True)
    subprocess.run(['cmake', '--build', str(lib), '-j4'], check=True)
    source = args.mbedtls_source.resolve()
    client = build / 'firmware-dtls-client'
    env = dict(os.environ, CCACHE_DISABLE='1')
    libraries = [lib / 'library/libmbedtls.a', lib / 'library/libmbedx509.a',
                 lib / 'tf-psa-crypto/core/libtfpsacrypto.a']
    # PSA's CMake version may split additional implementation archives.
    libraries += sorted(p for p in (lib / 'tf-psa-crypto').rglob('*.a') if p not in libraries)
    subprocess.run(['/usr/bin/g++', '-std=c++17', '-Wall', '-Wextra', '-Werror',
                    '-I', str(shims), '-I', str(source / 'include'),
                    '-I', str(source / 'tf-psa-crypto/include'),
                    '-I', str(source / 'tf-psa-crypto/drivers/builtin/include'),
                    '-I', str(lib / 'tf-psa-crypto/include'),
                    str(ROOT / 'tests/rnetbridge_dtls_interop_client.cpp'),
                    str(ROOT / 'rnetbridge/main/dtls_can_transport.cpp'),
                    '-Wl,--start-group', *map(str, libraries), '-Wl,--end-group',
                    '-pthread', '-o', str(client)], check=True, env=env)
    with tempfile.TemporaryDirectory() as temporary:
        key = os.urandom(32).hex()
        keyfile = Path(temporary) / 'key'
        keyfile.write_text(key + '\n')
        keyfile.chmod(0o600)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(('127.0.0.1', 0))
            port = probe.getsockname()[1]
        bus, inherited = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
        host = peer = None
        try:
            bus.settimeout(6)
            host = subprocess.Popen([str(args.gateway.resolve()), '--bind', '127.0.0.1',
                                     '--peer', '127.0.0.2', '--port', str(port),
                                     '--key-file', str(keyfile), '--memory-fd', str(inherited.fileno())],
                                    pass_fds=(inherited.fileno(),))
            time.sleep(0.05)
            peer = subprocess.Popen([str(client)], env=dict(env, RNETBRIDGE_TEST_KEY=key,
                                                           RNETBRIDGE_TEST_PORT=str(port)))
            if CAN.unpack(bus.recv(64)) != (0xc0000002, 8, bytes(range(1, 9))):
                raise RuntimeError('Firmware-to-host frame mismatch')
            bus.send(CAN.pack(0x80000003, 3, bytes([9, 8, 7, 0, 0, 0, 0, 0])))
            if peer.wait(timeout=6) != 0:
                raise RuntimeError('Firmware DTLS test failed')
            print('physical_can_opened: false')
        finally:
            for process in (peer, host):
                if process is not None and process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=2)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()
            bus.close()
            inherited.close()


if __name__ == '__main__':
    main()
