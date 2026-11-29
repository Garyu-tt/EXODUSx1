import io
import tempfile
import unittest
from pathlib import Path
from contextlib import redirect_stdout
from unittest.mock import Mock, patch, call
from client import session
from test_client import BODY

class WorkspaceStatusTests(unittest.TestCase):
    def run_batch(self, command, status, expected, unsafe=False):
        body = BODY.replace(b'command=all\n', b'command='+command.encode()+b'\n')
        if status is not None:
            body += b'fs_status='+status+b'\n'
        if unsafe:
            body = body.replace(b'repeat_safe=yes', b'repeat_safe=no')
        frame = b'REPORT %d\n'%len(body)+body
        sock = Mock()
        with tempfile.TemporaryDirectory() as output, patch('builtins.input', side_effect=['repeat '+command+' 3', EOFError]), redirect_stdout(io.StringIO()):
            session(sock, io.BytesIO(frame*3), Path(output))
        self.assertEqual(sock.sendall.call_args_list, [call(command.encode()+b'\n')]*expected)

    def test_missing(self): self.run_batch('run bench', None, 1)
    def test_pass(self): self.run_batch('run bench', b'pass', 3)
    def test_error(self): self.run_batch('run bench', b'argument', 1)
    def test_empty(self): self.run_batch('run bench', b'', 1)
    def test_legacy(self): self.run_batch('all', None, 3)
    def test_legacy_explicit_error(self): self.run_batch('all', b'argument', 1)
    def test_unsafe(self): self.run_batch('run bench', b'pass', 1, True)
