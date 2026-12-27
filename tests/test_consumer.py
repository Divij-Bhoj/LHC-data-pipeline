"""Events published before the consumer starts must not be skipped."""

import unittest
from unittest import mock

import pipeline.consumer as consumer


class CreateConsumerTests(unittest.TestCase):
    def test_new_group_starts_at_the_oldest_event(self):
        with mock.patch.object(consumer, "KafkaConsumer") as kafka_consumer:
            consumer.create_consumer("localhost:9092", "topic", "group")
        self.assertEqual(kafka_consumer.call_args.kwargs["auto_offset_reset"], "earliest")


if __name__ == "__main__":
    unittest.main()
