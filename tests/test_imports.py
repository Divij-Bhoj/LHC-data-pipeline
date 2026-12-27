"""The Kafka modules must import with the versions requirements.txt installs."""

import importlib
import unittest


class ImportTests(unittest.TestCase):
    def test_producer_and_consumer_import(self):
        for name in ("pipeline.producer", "pipeline.consumer"):
            with self.subTest(module=name):
                importlib.import_module(name)


if __name__ == "__main__":
    unittest.main()
