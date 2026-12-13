import runpy
import struct
import unittest
from pathlib import Path

parse = runpy.run_path(str(Path(__file__).resolve().parents[1] /
                           "tools/inspect-input-bindings.py"))["parse"]


def words(*values):
    return struct.pack(f"<{len(values)}I", *values)


def profile(data):
    # An earlier binary value contains a decoy name. Respect group and size.
    name = b"Vehicle Inputs\0"
    record = words(5, len(name)) + name
    return (words(0, 1) + record + words(1) + b"X" + words(*([0] * 7), 1) +
            record + words(len(data)) + data)


class ProfileTests(unittest.TestCase):
    sample = words(0xABCDEF01, 2, 0, 1, 2, 0, 18, 1, 47, 0)

    def test_decode(self):
        result = parse(profile(self.sample))
        self.assertEqual(result["action_count"], 2)
        self.assertEqual(result["binding_count"], 1)
        self.assertEqual(result["actions"][0]["bindings"][0]["device"], "pad")
        self.assertEqual(result["actions"][1], {"id": 47, "bindings": []})

    def test_reject(self):
        for blob in [profile(self.sample)[:-1], profile(self.sample[:-1]), words(*([0] * 10)),
                     profile(self.sample + b"X"), profile(words(0, 0)),
                     profile(words(0xABCDEF01, 1, 0, 1, 4, 0, 0, 0))]:
            with self.subTest(size=len(blob)), self.assertRaises(ValueError):
                parse(blob)

    def test_layout_ignores_key_codes_but_not_binding_slots(self):
        def sample(flag, code):
            return parse(profile(words(0xABCDEF01, 1, 0, 1, 0, flag, code, 0)))

        before, changed, other_slot = sample(0, 37), sample(0, 38), sample(1, 37)
        self.assertEqual(before["observed_layout"], "unknown")
        self.assertNotEqual(before["sha256"], changed["sha256"])
        self.assertEqual(before["layout_sha256"], changed["layout_sha256"])
        self.assertNotEqual(before["layout_sha256"], other_slot["layout_sha256"])


if __name__ == "__main__":
    unittest.main()
