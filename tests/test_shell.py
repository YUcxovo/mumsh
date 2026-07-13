import os
import pty
import re
import signal
import subprocess
import tempfile
import threading
import time
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MUMSH = ROOT / "mumsh"
ANSI_ESCAPE = re.compile(r"\x1b\[[0-?]*[ -/]*[@-~]")


def run_shell(commands, cwd=ROOT, timeout=5):
    return subprocess.run(
        [str(MUMSH)],
        input=commands,
        text=True,
        capture_output=True,
        cwd=cwd,
        timeout=timeout,
        check=False,
    )


class ShellDriver:
    def __init__(self, cwd=ROOT):
        master_fd, slave_fd = pty.openpty()
        self.master_fd = master_fd
        self.output = bytearray()
        self.process = subprocess.Popen(
            [str(MUMSH)],
            stdin=slave_fd,
            stdout=slave_fd,
            stderr=slave_fd,
            cwd=cwd,
            start_new_session=True,
            close_fds=True,
        )
        os.close(slave_fd)
        self.reader = threading.Thread(target=self._read_output, daemon=True)
        self.reader.start()
        self.wait(50)

    def _read_output(self):
        while True:
            try:
                data = os.read(self.master_fd, 4096)
            except OSError:
                break
            if not data:
                break
            self.output.extend(data)

    def writeln(self, line):
        os.write(self.master_fd, f"{line}\n".encode())

    def ctrl_c(self):
        os.killpg(self.process.pid, signal.SIGINT)

    def ctrl_d(self):
        os.write(self.master_fd, b"\x04")

    @staticmethod
    def wait(milliseconds):
        time.sleep(milliseconds / 1000)

    def finish(self, timeout=5):
        try:
            return_code = self.process.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(self.process.pid, signal.SIGKILL)
            self.process.wait()
            raise
        finally:
            self.reader.join(timeout=1)

        return return_code, self.cleaned_output()

    def cleaned_output(self):
        output = self.output.decode(errors="replace").replace("\r", "")
        return ANSI_ESCAPE.sub("", output)

    def close(self):
        if self.process.poll() is None:
            os.killpg(self.process.pid, signal.SIGKILL)
            self.process.wait()
        try:
            os.close(self.master_fd)
        except OSError:
            pass


class MumshTests(unittest.TestCase):
    def test1(self):
        result = run_shell("echo hello\nprintf %s arguments\nexit\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("hello\n", result.stdout)
        self.assertIn("arguments", result.stdout)
        self.assertTrue(result.stdout.endswith("exit\n"))

    def test2(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                "echo 321 > 1.txt\n"
                "echo 123 >> 1.txt\n"
                "cat < 1.txt > 2.txt\n"
                "exit\n",
                cwd=directory,
            )
            self.assertEqual(Path(directory, "1.txt").read_text(), "321\n123\n")
            self.assertEqual(Path(directory, "2.txt").read_text(), "321\n123\n")

        self.assertEqual(result.returncode, 0, result.stderr)

    def test3(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                "echo input > 1.txt\n"
                "echo argument > 2.txt\n"
                "<1.txt>3.txt cat 2.txt\n"
                "exit\n",
                cwd=directory,
            )
            self.assertEqual(Path(directory, "3.txt").read_text(), "argument\n")

        self.assertEqual(result.returncode, 0, result.stderr)

    def test4(self):
        cascade = "echo 123" + " | cat" * 12
        result = run_shell(f"{cascade}\necho exit | ./mumsh\nexit\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("123\n", result.stdout)

        start = time.monotonic()
        result = run_shell("sleep 0.6 | sleep 0.6\nexit\n")
        elapsed = time.monotonic() - start
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertLess(elapsed, 1.0)

    def test5(self):
        driver = ShellDriver()
        try:
            driver.ctrl_d()
            return_code, output = driver.finish()
        finally:
            driver.close()
        self.assertEqual(return_code, 0)
        self.assertIn("exit", output)

        driver = ShellDriver()
        try:
            driver.writeln('echo "unfinished')
            driver.wait(50)
            driver.ctrl_d()
            driver.wait(50)
            driver.writeln("echo recovered")
            driver.writeln("exit")
            return_code, output = driver.finish()
        finally:
            driver.close()
        self.assertEqual(return_code, 0)
        self.assertIn("recovered", output)

    def test6(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                "pwd\n"
                "cd /tmp > a\n"
                "pwd | cat\n"
                "cd /etc/../etc/././../etc\n"
                f"pwd > {directory}/etc.txt\n"
                "cd\n"
                f"pwd > {directory}/home.txt\n"
                "cd /tmp extra\n"
                "exit\n",
                cwd=directory,
            )
            self.assertTrue(Path(directory, "a").exists())
            self.assertEqual(Path(directory, "a").read_text(), "")
            self.assertEqual(Path(directory, "etc.txt").read_text(), "/etc\n")
            self.assertEqual(Path(directory, "home.txt").read_text(), f"{Path.home()}\n")

        self.assertEqual(result.returncode, 0)
        self.assertIn("/tmp\n", result.stdout)
        self.assertIn("mumsh: cd: too many arguments\n", result.stderr)

    def test7(self):
        driver = ShellDriver()
        try:
            driver.writeln("sleep 10")
            driver.wait(100)
            driver.ctrl_c()
            driver.wait(100)
            driver.writeln("echo first-success")
            driver.writeln("sleep 10 | sleep 10")
            driver.wait(100)
            driver.ctrl_c()
            driver.wait(100)
            driver.writeln("echo second-success")
            driver.writeln("exit")
            return_code, output = driver.finish()
        finally:
            driver.close()

        self.assertEqual(return_code, 0)
        self.assertIn("first-success", output)
        self.assertIn("second-success", output)

    def test8(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                '"echo" \'abc def\' "xm""fxh"\n'
                '"echo" "123" "|" | cat > quoted.txt\n'
                "exit\n",
                cwd=directory,
            )
            self.assertEqual(Path(directory, "quoted.txt").read_text(), "123 |\n")

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("abc def xmfxh\n", result.stdout)

    def test9(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                'echo "abc\n'
                'def" > quoted.txt\n'
                "cat quoted.txt\n"
                "exit\n",
                cwd=directory,
            )
            self.assertEqual(Path(directory, "quoted.txt").read_text(), "abc def\n")

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("abc def\n", result.stdout)

    def test10(self):
        with tempfile.TemporaryDirectory() as directory:
            result = run_shell(
                "echo 123 >\n"
                "1.txt\n"
                "cat <\n"
                "1.txt\n"
                "echo 321 |\n"
                "cat\n"
                "exit\n",
                cwd=directory,
            )
            self.assertEqual(Path(directory, "1.txt").read_text(), "123\n")

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("123\n", result.stdout)
        self.assertIn("321\n", result.stdout)

    def test11(self):
        with tempfile.TemporaryDirectory() as directory:
            readonly_file = Path(directory, "readonly.txt")
            readonly_file.write_text("keep\n")
            readonly_file.chmod(0o400)
            result = run_shell(
                "mumsh-non-existent-command abc def\n"
                "cat < missing.txt\n"
                "echo abc > readonly.txt\n"
                "echo abc < 1.txt < 2.txt\n"
                "echo abc > 1.txt > 2.txt\n"
                "echo abc > > > >\n"
                "echo abc > < 1.txt\n"
                "echo abc > | grep abc\n"
                "echo 123 | | grep 123\n"
                "cd missing-directory\n"
                "echo recovered\n"
                "exit\n",
                cwd=directory,
            )

        self.assertEqual(result.returncode, 0)
        self.assertIn("mumsh-non-existent-command: command not found\n", result.stderr)
        self.assertIn("missing.txt: No such file or directory\n", result.stderr)
        self.assertIn("readonly.txt: Permission denied\n", result.stderr)
        self.assertIn("error: duplicated input redirection\n", result.stderr)
        self.assertIn("error: duplicated output redirection\n", result.stderr)
        self.assertIn("syntax error near unexpected token `>'\n", result.stderr)
        self.assertIn("syntax error near unexpected token `<'\n", result.stderr)
        self.assertIn("syntax error near unexpected token `|'\n", result.stderr)
        self.assertIn("error: missing program\n", result.stderr)
        self.assertIn("missing-directory: No such file or directory\n", result.stderr)
        self.assertIn("recovered\n", result.stdout)

    def test12(self):
        result = run_shell(
            "/bin/echo background &\n"
            "sleep 0.2\n"
            "sleep 0.4 | cat &\n"
            "jobs\n"
            "sleep 0.5\n"
            "jobs\n"
            "exit\n"
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("[1] /bin/echo background &\n", result.stdout)
        self.assertIn("[2] sleep 0.4 | cat &\n", result.stdout)
        self.assertIn("[1] done /bin/echo background &\n", result.stdout)
        self.assertIn("[2] running sleep 0.4 | cat &\n", result.stdout)
        self.assertIn("[2] done sleep 0.4 | cat &\n", result.stdout)

    def test13(self):
        result = run_shell("echo invalid & echo tail\necho recovered\nexit\n")
        self.assertEqual(result.returncode, 0)
        self.assertIn("syntax error near unexpected token `&'\n", result.stderr)
        self.assertIn("recovered\n", result.stdout)
        self.assertNotIn("invalid echo tail", result.stdout)


if __name__ == "__main__":
    unittest.main()
