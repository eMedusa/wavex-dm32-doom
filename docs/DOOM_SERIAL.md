# Doom serial WAD transport (prototype)

This document specifies the host helper and the first firmware cable-mode integration. It does **not** change the existing WaveX PC-link protocol. The `Doom data` cable mode is appended after the six existing modes.

## Purpose

The DM-32 has no microSD slot available for this port. The host computer therefore serves small random-access reads from a Freedoom WAD over the programming cable. The radio must request data asynchronously; the Doom engine must never wait for a serial response inside a resource read.

This milestone provides an asynchronous, single-outstanding WAD read API plus a four-page (1 KiB) LRU cache. The cache is not yet connected to the Doom engine or Games app.

## Physical link

- WaveX programming cable UART0
- 115200 baud, 8 data bits, no parity, 1 stop bit
- One host and one radio; half-duplex turn-taking
- Host sends a response only after receiving a complete valid request
- The radio must retain WaveX's existing RX/PTT masking behavior

The existing `port_write()` routine waits for line quiet and can block. It must not be used for streaming chunks from the main loop. Firmware transmission is incremental (up to 16 bytes per main-loop pass), bounded, and nonblocking. RX parsing is limited to 256 bytes per pass. `doom_wad_request()` queues one read; `doom_wad_take()` returns 0 while pending, -1 on host error, or the received byte count when complete. `doom_wad_cache_read()` is nonblocking and returns 1 for a cache hit, 0 while a page is being fetched, or -1 for an invalid/unavailable range.

## Frame format

All multibyte integers are little-endian. A frame is:

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 4 | ASCII magic `WXDM` |
| 4 | 1 | Protocol version, currently `1` |
| 5 | 1 | Type: request `1`, data response `2`, error `3` |
| 6 | 2 | Request ID |
| 8 | 1 | WAD selector: `1` = Freedoom Phase 1, `2` = Phase 2 |
| 9 | 1 | Reserved, must be zero |
| 10 | 4 | WAD byte offset |
| 14 | 2 | Payload length, maximum 256 |
| 16 | 0–256 | Payload bytes |
| 16 + length | 2 | CRC-16/CCITT-FALSE over header and payload |

CRC parameters: polynomial `0x1021`, initial value `0xFFFF`, no reflection, xor-out `0x0000`. The check value for ASCII `123456789` is `0x29B1`. The CRC is transmitted low byte first.

A request has type `1` and payload length zero. Its length field asks for 1–256 bytes. A successful response has type `2`, the same request ID, WAD selector and offset, and the requested number of payload bytes (or a shorter nonempty final page at end-of-file). An error response has type `3` and zero payload. The host must reject unknown versions, types, selectors, nonzero reserved bytes, invalid lengths, out-of-range reads, and bad CRCs.

The host does not initiate transfers. This avoids unsolicited traffic and keeps the radio in control of when it can safely receive.

## Host helper

Install the optional serial dependency:

```sh
python3 -m pip install pyserial
```

Run on macOS (replace the port with the programming cable's device):

```sh
python3 tools/doom_wad_server.py \
  --port /dev/cu.usbserial-XXXX \
  --wad1 /path/to/freedoom1.wad \
  --wad2 /path/to/freedoom2.wad
```

On Windows, use the assigned COM port, for example `--port COM5`.

The helper is read-only. It opens WAD files for reading and never writes to the radio or its flash.

## Firmware acceptance criteria

Before connecting this to the Doom resource loader, the firmware test must demonstrate:

1. A request for a known 256-byte range returns exactly the expected bytes.
2. Bad CRC, wrong request ID, wrong offset, and truncated frames are rejected.
3. RX parsing and TX progress are bounded per main-loop pass.
4. No call to `port_write()` is made for WAD payload streaming.
5. Radio tick, UI tick, PTT handling, and receive processing continue during repeated transfers.
6. Selecting and leaving Doom data mode does not disturb the other six cable modes.
6. Sustained throughput and cache hit rate are measured on the actual cable.

Do not assume 115200 baud is fast enough for random texture reads. The measured result determines cache size and prefetch policy.
