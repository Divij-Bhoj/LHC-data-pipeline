"""The dashboard's trigger counts must cover every stored event."""

import json
import os
import sqlite3
import tempfile
import unittest

import dashboard.server as server

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TRIGGERS = ("single_muon", "dimuon_z", "multi_jet", "high_met")


def write_events(path, groups):
    """groups: (number of events, names of the triggers that fired) pairs, oldest first."""
    conn = sqlite3.connect(path)
    with open(os.path.join(ROOT, "database", "schema.sql")) as f:
        conn.executescript(f.read())
    event_id = 0
    for count, fired in groups:
        bits = json.dumps({**{t: t in fired for t in TRIGGERS}, "any_trigger": bool(fired)})
        for _ in range(count):
            event_id += 1
            conn.execute(
                "INSERT INTO events (event_id, run_number, timestamp_ms, event_type, met, triggered, trigger_bits) "
                "VALUES (?, 1, 0, 'qcd', 0, ?, ?)",
                (event_id, bool(fired), bits),
            )
    conn.commit()
    conn.close()


class TriggerCountTests(unittest.TestCase):
    def stats(self, groups):
        with tempfile.TemporaryDirectory() as folder:
            server.DB_PATH = os.path.join(folder, "events.db")
            write_events(server.DB_PATH, groups)
            response = server.app.test_client().get("/api/stats")
            self.assertEqual(response.status_code, 200)
            return response.get_json()

    def test_counts_cover_more_than_5000_triggered_events(self):
        data = self.stats([
            (6000, ("dimuon_z", "single_muon")),
            (3000, ("high_met",)),
            (1000, ()),
        ])
        self.assertEqual(data["total_events"], 10000)
        self.assertEqual(data["trigger_counts"], {
            "single_muon": 6000, "dimuon_z": 6000, "multi_jet": 0, "high_met": 3000,
        })

    def test_empty_database(self):
        data = self.stats([])
        self.assertEqual(data["trigger_counts"], dict.fromkeys(TRIGGERS, 0))


if __name__ == "__main__":
    unittest.main()
