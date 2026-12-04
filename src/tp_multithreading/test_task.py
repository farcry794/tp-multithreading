import unittest

import numpy as np

from tp_multithreading.task import Task


class TestTask(unittest.TestCase):
    def test_resolution(self):
        task = Task()
        task.work()
        np.testing.assert_allclose(task.a @ task.x, task.b, rtol=1e-5, atol=1e-5)

    def test_json(self):
        a = Task()
        txt = a.to_json()
        b = Task.from_json(txt)
        self.assertEqual(a, b)


if __name__ == "__main__":
    unittest.main()
