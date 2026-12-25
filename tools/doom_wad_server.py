#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Read-only host server for the WaveX Doom WAD serial protocol prototype."""
import argparse
import sys
import time
from pathlib import Path

MAGIC = b"WXDM"
VERSION = 1
REQUEST = 1
DATA = 2
ERROR = 3
HEADER_SIZE = 16
MAX_PAYLOAD = 256


def crc16_ccitt_false(data):
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def encode_frame(kind, request_id, wad_id, offset, payload=b"", requested_length=None):
    payload = bytes(payload)
    length = len(payload) if requested_length is None else requested_length
    if not 0 <= request_id <= 0xFFFF:
        raise ValueError("request ID is outside uint16")
    if wad_id not in (1, 2):
        raise ValueError("WAD selector must be 1 or 2")
    if not 0 <= offset <= 0xFFFFFFFF:
        raise ValueError("offset is outside uint32")
    if not 0 <= length <= MAX_PAYLOAD or len(payload) != (0 if kind == REQUEST else length):
        raise ValueError("invalid frame payload length")
    header = (MAGIC + bytes((VERSION, kind)) + request_id.to_bytes(2, "little")
              + bytes((wad_id, 0)) + offset.to_bytes(4, "little")
              + length.to_bytes(2, "little"))
    body = header + payload
    return body + crc16_ccitt_false(body).to_bytes(2, "little")


class FrameParser:
    """Incremental parser; malformed bytes are discarded until the next magic."""
    def __init__(self):
        self.buffer = bytearray()

    def feed(self, data):
        self.buffer.extend(data)
        frames = []
        while True:
            at = self.buffer.find(MAGIC)
            if at < 0:
                keep = min(len(self.buffer), len(MAGIC) - 1)
                if keep:
                    del self.buffer[:-keep]
                else:
                    self.buffer.clear()
                break
            if at:
                del self.buffer[:at]
            if len(self.buffer) < HEADER_SIZE:
                break
            if self.buffer[4] != VERSION or self.buffer[9] != 0:
                del self.buffer[0]
                continue
            kind = self.buffer[5]
            wad_id = self.buffer[8]
            length = int.from_bytes(self.buffer[14:16], "little")
            if (kind not in (REQUEST, DATA, ERROR) or wad_id not in (1, 2)
                    or length > MAX_PAYLOAD
                    or (kind in (REQUEST, DATA) and length == 0)
                    or (kind == ERROR and length != 0)):
                del self.buffer[0]
                continue
            payload_length = 0 if kind in (REQUEST, ERROR) else length
            total = HEADER_SIZE + payload_length + 2
            if len(self.buffer) < total:
                break
            raw = bytes(self.buffer[:total])
            expected = int.from_bytes(raw[-2:], "little")
            if crc16_ccitt_false(raw[:-2]) != expected:
                del self.buffer[0]
                continue
            frames.append({
                "type": kind,
                "request_id": int.from_bytes(raw[6:8], "little"),
                "wad_id": wad_id,
                "offset": int.from_bytes(raw[10:14], "little"),
                "payload": raw[16:16 + payload_length],
                "length": length,
            })
            del self.buffer[:total]
        return frames


def serve(port_name, wad1, wad2, baud):
    try:
        import serial
    except ImportError:
        raise SystemExit("pyserial is required: python3 -m pip install pyserial")

    paths = {1: Path(wad1), 2: Path(wad2)}
    files = {}
    for wad_id, path in paths.items():
        if not path.is_file():
            raise SystemExit("WAD file not found: {}".format(path))
        files[wad_id] = path.open("rb")

    parser = FrameParser()
    print("Serving WADs on {} at {} baud; Ctrl-C to stop".format(port_name, baud), flush=True)
    print("  1: {} ({} bytes)".format(paths[1], paths[1].stat().st_size), flush=True)
    print("  2: {} ({} bytes)".format(paths[2], paths[2].stat().st_size), flush=True)
    try:
        with serial.Serial(port_name, baudrate=baud, bytesize=8,
                           parity=serial.PARITY_NONE, stopbits=1,
                           timeout=0.05, write_timeout=1) as port:
            while True:
                incoming = port.read(512)
                if not incoming:
                    continue
                for frame in parser.feed(incoming):
                    if frame["type"] != REQUEST:
                        continue
                    wad_id = frame["wad_id"]
                    offset = frame["offset"]
                    length = frame["length"]
                    request_id = frame["request_id"]
                    if wad_id not in files or length < 1 or frame["payload"]:
                        response = encode_frame(ERROR, request_id, wad_id if wad_id in (1, 2) else 1,
                                                offset, b"")
                    else:
                        f = files[wad_id]
                        f.seek(0, 2)
                        size = f.tell()
                        if offset > size or offset + length > size:
                            response = encode_frame(ERROR, request_id, wad_id, offset, b"")
                        else:
                            f.seek(offset)
                            payload = f.read(length)
                            response = encode_frame(DATA, request_id, wad_id, offset, payload)
                    port.write(response)
                    port.flush()
                    if response[5] == DATA:
                        print("WAD{} id={} offset={} bytes={}".format(
                            wad_id, request_id, offset, len(response) - HEADER_SIZE - 2), flush=True)
                    else:
                        print("Rejected request id={} wad={} offset={} length={}".format(
                            request_id, wad_id, offset, length), file=sys.stderr, flush=True)
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        for f in files.values():
            f.close()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--port", required=True, help="serial device, e.g. /dev/cu.usbserial-XXXX or COM5")
    ap.add_argument("--wad1", required=True, help="Freedoom Phase 1 WAD")
    ap.add_argument("--wad2", required=True, help="Freedoom Phase 2 WAD")
    ap.add_argument("--baud", type=int, default=115200)
    args = ap.parse_args()
    if args.baud != 115200:
        ap.error("the prototype protocol uses 115200 baud")
    serve(args.port, args.wad1, args.wad2, args.baud)


if __name__ == "__main__":
    main()
