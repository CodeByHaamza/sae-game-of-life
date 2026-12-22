#!/usr/bin/env python3
"""Joue le programme dans un vrai pseudo-terminal, puis relit l'écran. Usage : test_terminal.py [binaire]"""

import fcntl
import os
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import termios
import time
import unittest

import pyte

BINARY = os.path.abspath(sys.argv.pop(1)) if len(sys.argv) > 1 else os.path.abspath("bin/life")
UP, DOWN, RIGHT, ENTER = "\x1bOA", "\x1bOB", "\x1bOC", "\r"


class Terminal:
    def __init__(self, *args, cols=110, lines=34):
        self.screen = pyte.Screen(cols, lines)
        self.stream = pyte.ByteStream(self.screen)
        self.process, self.fd = pty.fork()
        if self.process == 0:
            os.environ.update(TERM="xterm-256color", LANG="C.UTF-8")
            fcntl.ioctl(1, termios.TIOCSWINSZ, struct.pack("HHHH", lines, cols, 0, 0))
            os.execv(BINARY, [BINARY, *args])
        self.wait_for(lambda text: text.strip())

    def read(self, seconds=0.05):
        end = time.monotonic() + seconds
        while (left := end - time.monotonic()) > 0:
            if select.select([self.fd], [], [], left)[0]:
                try:
                    self.stream.feed(os.read(self.fd, 65536))
                except OSError:
                    return

    @property
    def text(self):
        return "\n".join(self.screen.display)

    def wait_for(self, wanted, seconds=5):
        check = wanted if callable(wanted) else lambda text: wanted in text
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            self.read()
            if check(self.text):
                return self.text
        raise AssertionError(f"Jamais vu : {wanted}\n{self.text}")

    def press(self, *keys):
        for key in keys:
            os.write(self.fd, key.encode())
            self.read(0.06)

    def resize(self, cols, lines):
        self.screen.resize(lines, cols)
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", lines, cols, 0, 0))
        os.kill(self.process, signal.SIGWINCH)

    def exit_code(self, seconds=3):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            self.read()
            done, status = os.waitpid(self.process, os.WNOHANG)
            if done:
                self.process = None
                return os.waitstatus_to_exitcode(status)
        raise AssertionError("Le programme ne s'est pas arrêté")

    def number(self, word):
        return int(re.search(word + r" +(\d+)", self.text).group(1))

    def close(self):
        if self.process:
            os.kill(self.process, signal.SIGKILL)
            os.waitpid(self.process, 0)
        os.close(self.fd)


class LifeTest(unittest.TestCase):
    def open(self, *args, **size):
        terminal = Terminal(*args, **size)
        self.addCleanup(terminal.close)
        return terminal

    def test_menu_opens_a_pattern_with_the_arrows(self):
        life = self.open()
        life.wait_for("Canon à planeurs")
        while "Pulsar" not in life.screen.display[self.picked(life)]:
            life.press(DOWN)
        life.press(ENTER)
        life.wait_for("période 3")
        life.press("q")
        life.wait_for("Page blanche")
        life.press("q")
        self.assertEqual(life.exit_code(), 0)

    @staticmethod
    def picked(life):
        lines = life.screen.buffer
        return next(y for y in range(life.screen.lines) if lines[y][2].bg not in ("default", "black"))

    def test_keys_answer_at_once_even_when_the_world_is_slow(self):
        life = self.open("-p", "patterns/pulsar.cells")
        life.press("-", "-", "-", "-", "-")
        life.wait_for("1280 ms")
        start = time.monotonic()
        life.press("c")
        life.wait_for("éteint")
        self.assertLess(time.monotonic() - start, 0.5)

    def test_reset_keeps_the_chosen_edges(self):
        life = self.open("-p", "patterns/glider.cells")
        life.press("b", "r")
        life.wait_for("bords reliés")

    def test_drawing_with_the_keyboard(self):
        life = self.open("-p", "patterns/glider.cells")
        life.press("c", ENTER, RIGHT, ENTER, RIGHT, ENTER)
        life.wait_for("population 3")
        life.press("s")
        self.assertEqual(life.number("génération"), 1)
        life.press("s")
        life.wait_for("période 2")

    def test_a_click_fills_one_half_then_the_other(self):
        life = self.open("-p", "patterns/glider.cells")
        life.press("c")
        for expected in (1, 1, 2, 0):
            life.press("\x1b[<0;20;10M", "\x1b[<0;20;10m")
            life.wait_for(lambda _: life.number("population") == expected)

    def test_resizing(self):
        life = self.open("-p", "patterns/pulsar.cells")
        life.resize(40, 10)
        life.wait_for("Agrandissez")
        life.resize(90, 30)
        life.wait_for("population")
        self.assertIn(life.number("population"), (48, 56, 72))

    def test_nothing_overlaps_or_is_cut(self):
        for cols in (64, 90, 100, 110, 200):
            with self.subTest(cols):
                life = self.open("-p", "patterns/gosper_glider_gun.cells", cols=cols, lines=20)
                life.wait_for(" évolue   80 ms, bords ouverts " if cols >= 100 else " évolue ")
                self.assertIn("q menu", life.screen.display[-1])
                life.press(" ")
                self.assertIn("q menu", life.wait_for("espace lancer").splitlines()[-1])

    def test_the_preview_has_a_real_frame(self):
        text = self.open().text
        for corner in "┌┐└┘":
            self.assertEqual(text.count(corner), 1)

    def test_interrupting_restores_the_terminal(self):
        life = self.open()
        os.kill(life.process, signal.SIGTERM)
        self.assertEqual(life.exit_code(), 0)

    def test_command_line(self):
        def run(*args):
            return subprocess.run([BINARY, *args], capture_output=True, text=True)

        result = run("--headless", "30", "--pattern", "patterns/gosper_glider_gun.cells")
        self.assertIn("Génération 30, population 41", result.stdout)
        self.assertEqual(run("-n", "5", "--seed", "7").stdout, run("-n", "5", "--seed", "7").stdout)
        for wrong in (["-n", "abc"], ["-n", "10x"], ["-n", "-1"], ["-s", "0x5"], ["-s", "10"], ["-p"], ["-p", "patterns"],
                      ["-p", "absent"], ["--inconnu"], ["reste"], ["-n", "1", "-s", "5x5", "-p", "patterns/pulsar.cells"]):
            with self.subTest(wrong):
                result = run(*wrong)
                self.assertEqual(result.returncode, 1)
                self.assertTrue(result.stderr)


if __name__ == "__main__":
    unittest.main()
