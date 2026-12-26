"""The test runner itself: a mistake must never look like a success."""
import os
import subprocess
import unittest

RUN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "run.sh")


class RunnerTest(unittest.TestCase):
    def test_a_pattern_that_matches_nothing_is_a_failure(self):
        r = subprocess.run(["bash", RUN, "no-such-test"], capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0, r.stdout)
        self.assertIn("no test", r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
