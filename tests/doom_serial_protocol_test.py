#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "tools" / "doom_wad_server.py"
SPEC = importlib.util.spec_from_file_location("doom_wad_server", MODULE_PATH)
server = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(server)


class DoomSerialProtocolTests(unittest.TestCase):
    def test_crc16_ccitt_false_check_value(self):
        self.assertEqual(server.crc16_ccitt_false(b"123456789"), 0x29B1)

    def test_request_round_trip_split_across_reads(self):
        request = server.encode_frame(server.REQUEST, 0x1234, 2, 0x10203040,
                                      b"", requested_length=256)
        parser = server.FrameParser()
        self.assertEqual(parser.feed(request[:7]), [])
        frames = parser.feed(request[7:])
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0], {
            "type": server.REQUEST,
            "request_id": 0x1234,
            "wad_id": 2,
            "offset": 0x10203040,
            "payload": b"",
            "length": 256,
        })

    def test_data_response_payload_round_trip(self):
        payload = bytes(range(256))
        response = server.encode_frame(server.DATA, 7, 1, 512, payload)
        frames = server.FrameParser().feed(response)
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0]["payload"], payload)
        self.assertEqual(frames[0]["offset"], 512)
        self.assertEqual(frames[0]["type"], server.DATA)

    def test_short_final_page_response_round_trip(self):
        payload = bytes(range(37))
        response = server.encode_frame(server.DATA, 11, 2, 0x100, payload)
        frames = server.FrameParser().feed(response)
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0]["length"], 37)
        self.assertEqual(frames[0]["payload"], payload)

    def test_bad_crc_is_discarded_and_next_frame_recovers(self):
        good = server.encode_frame(server.REQUEST, 9, 1, 0, b"", requested_length=1)
        bad = bytearray(good)
        bad[-1] ^= 0x80
        frames = server.FrameParser().feed(bytes(bad) + good)
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0]["request_id"], 9)

    def test_noise_before_magic_is_discarded(self):
        frame = server.encode_frame(server.REQUEST, 3, 2, 100, b"", requested_length=32)
        frames = server.FrameParser().feed(b"noise" + frame)
        self.assertEqual(len(frames), 1)
        self.assertEqual(frames[0]["offset"], 100)

    def test_invalid_payload_size_is_rejected(self):
        with self.assertRaises(ValueError):
            server.encode_frame(server.DATA, 1, 1, 0, b"x" * 257)


if __name__ == "__main__":
    unittest.main()
