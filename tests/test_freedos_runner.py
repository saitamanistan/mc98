import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('runner', Path(__file__).with_name('run_freedos.py'))
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


class FakeSession:
    def __init__(self, confirm):
        self.confirm = confirm
        self.commands = []
        self.expected = []

    def wait(self, value):
        self.expected.append(value)

    def command(self, value):
        self.commands.append(value)

    def screen(self):
        return 'Exit MC98? Y/N' if self.confirm else 'A:\\>'


class ScenarioTests(unittest.TestCase):
    def test_without_exit_confirmation(self):
        session = FakeSession(False)
        runner.run_scenario(session)
        self.assertEqual(session.commands, ['MC98', 'NTESTDIR', 'Q'])
        self.assertIn('Directory created', session.expected)

    def test_with_exit_confirmation(self):
        session = FakeSession(True)
        runner.run_scenario(session)
        self.assertEqual(session.commands, ['MC98', 'NTESTDIR', 'Q', 'Y'])
        self.assertEqual(session.expected[-1], 'A:\\>')


if __name__ == '__main__':
    unittest.main()
