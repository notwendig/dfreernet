"""Pipe-only repository discovery. No CAN sockets, adapters or device writes."""
from pathlib import Path
import selectors
import os
import subprocess
import sys
import tempfile
import time
import unittest

EXE = str(Path(sys.argv.pop(1)).resolve())


class StdioTest(unittest.TestCase):
    def test_discovery_via_pipes_only(self):
        with tempfile.TemporaryDirectory() as folder:
            child = subprocess.Popen([EXE, '--stdio', folder+'/snapshot', 'inspect'],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, bufsize=0)
            lines = []; nodes = []; buffered = b''
            selector = selectors.DefaultSelector(); selector.register(child.stdout, selectors.EVENT_READ)
            try:
                end = time.monotonic()+10
                while time.monotonic() < end:
                    if not selector.select(.2):
                        if child.poll() is not None: break
                        continue
                    data = os.read(child.stdout.fileno(), 4096)
                    if not data: break
                    buffered += data
                    while b'\n' in buffered:
                        raw, buffered = buffered.split(b'\n', 1)
                        line = raw.decode()+'\n'; lines.append(line)
                        if line.startswith('TX '):
                            frame = line.strip().split()[1]; identifier, data = frame.split('#')
                            self.assertEqual(identifier, '78F'); self.assertEqual(len(data), 16)
                            self.assertEqual(data[2:], '80000000000000')
                            node = int(data[:2], 16) & 15; nodes.append(node)
                            tc = '2f' if node == 2 else 'cf'
                            child.stdin.write(f'RX {0x790+node:x}#{tc}80000000000000\n'.encode()); child.stdin.flush()
                self.assertEqual(child.wait(timeout=2), 0, child.stderr.read())
                self.assertEqual(nodes, [0, 1, 2, 3])
                self.assertIn('REPOSITORY node=2 owner_status=0', ''.join(lines))
                self.assertFalse(Path(folder+'/snapshot/configuration-labels.json').exists())
            finally:
                if child.poll() is None: child.kill(); child.wait()
                selector.close()
                for pipe in (child.stdin, child.stdout, child.stderr): pipe.close()


if __name__ == '__main__': unittest.main()
