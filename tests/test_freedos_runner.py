import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('runner', Path(__file__).with_name('run_freedos.py'))
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


class WaitTests(unittest.TestCase):
    def test_already_ready(self):
        self.assertEqual(runner.wait_for(lambda: 'ready', lambda _: self.fail('ran'), 'ready', 10, 2), 0)

    def test_last_partial_slice_and_success(self):
        steps = []
        self.assertEqual(runner.wait_for(lambda: 'ready' if sum(steps) == 5 else '', steps.append, 'ready', 5, 3), 5)
        self.assertEqual(steps, [3, 2])

    def test_timeout_includes_screen(self):
        with self.assertRaisesRegex(RuntimeError, '(?s)missing.*last screen'):
            runner.wait_for(lambda: 'last screen', lambda _: None, 'missing', 0, 1)

    def test_alternative_screen(self):
        self.assertEqual(runner.wait_for(lambda: 'confirm', lambda _: None, ('prompt', 'confirm'), 1, 1), 0)

    def test_missing_input(self):
        with self.assertRaises(FileNotFoundError):
            runner.make_disk(None, Path('/nonexistent/mc98.img'), Path('MC98.EXE'))


if __name__ == '__main__':
    unittest.main()
