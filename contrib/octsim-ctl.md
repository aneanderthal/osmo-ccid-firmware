# Per-slot PPS on sysmoOCTSIM

Build with `make -C contrib octsim-ctl` using pkg-config and libusb-1.0 development
headers. The executable needs libusb-1.0 and permission to open the USB device.
Stock firmware lacks these requests and may stall them with LIBUSB_ERROR_PIPE.

## Selecting readers and slots

Choose exactly one reader selector, either `--serial SERIAL` with the complete
USB serial or `--all-readers` for every connected sysmoOCTSIM (1d50:6141).
Choose exactly one operation. Slot numbers are zero-based.

| Operation | No slot selector | `--slot N` | `--all` |
| --- | --- | --- | --- |
| `--status` or `--stats` | All eight slots | Slot N | All eight slots |
| `--pps enable`, `--pps disable` or `--reset-stats` | Error | Slot N | All eight slots |

The same slot selection applies to each selected reader. For example,
`--all-readers --slot 3` selects slot 3 on each reader.

```sh
./octsim-ctl --serial "$SERIAL" --status
./octsim-ctl --serial "$SERIAL" --slot 3 --pps enable
./octsim-ctl --serial "$SERIAL" --all --pps disable
./octsim-ctl --serial "$SERIAL" --all --reset-stats
./octsim-ctl --all-readers --stats
./octsim-ctl --all-readers --slot 3 --status
./octsim-ctl --all-readers --all --pps enable
./octsim-ctl --all-readers --all --reset-stats
```

Fleet operations enumerate once and print a heading per reader with its USB
bus, address and serial when available. Writes are sequential. A failure
does not undo successful writes or stop writes to the remaining slots and
readers. Exit status is 0 for success, 1 for device errors or no matching
reader, and 2 for invalid arguments. A duplicate serial blocks a named
selection before any changes are made.

## PPS settings

Settings start disabled and remain in RAM until the reader reboots.
The utility reads back each change. It does not claim the CCID interface,
reset a card or change a running negotiation. The next CCID IccPowerOn
(including warm reset) samples the setting. Subsequent SetParameters requests
use the existing firmware PPS exchange when enabled. A failed negotiation
can deactivate the card. Disable PPS and reactivate to return to stock timing.

PPS (next) is the configured policy, not proof of negotiation. Clock and baud
are the firmware's programmed targets, not physical measurements. Inactive or
transitioning slots can show unavailable. Status reads use separate transfers.
Query a powered card after negotiation to check for a speed change.

## USB protocol

These are vendor requests to the device on EP0. wIndex selects slots 0–7.

| Request | bmRequestType | bRequest | wValue | Data |
| --- | --- | --- | --- | --- |
| SET_PPS | 0x40 | 0xC0 | 0 or 1 | None |
| GET_PPS | 0xC0 | 0xC1 | 0 | One byte, 0 or 1 |
| GET_SPEED | 0xC0 | 0xC2 | 0 | Two little-endian uint32 values, Hz and bps, both zero if unavailable |
| GET_STATS | 0xC0 | 0xC3 | 0 | Nine little-endian uint32 counters in the order below |
| RESET_STATS | 0x40 | 0xC4 | 0 | None |

## Diagnostics

```sh
./octsim-ctl --serial "$SERIAL" --slot 0 --reset-stats
./octsim-ctl --serial "$SERIAL" --slot 1 --reset-stats
# Run the parallel workload, then capture both slots.
./octsim-ctl --serial "$SERIAL" --stats
./octsim-ctl --serial "$SERIAL" --slot 1 --stats
```

Reading leaves the counters intact. Reset leaves PPS and card power alone. Each slot is sampled separately. Counts wrap at
2^32 and persist across card resets and reinsertion until explicitly cleared
or the reader reboots.

| Counter | Incremented when |
| --- | --- |
| UART overrun | SERCOM reports receive buffer overflow |
| UART parity | SERCOM reports a parity error |
| UART framing | SERCOM reports a framing error |
| Waiting time expired | A card UART deadline expires, including during ATR or PPS |
| TPDU failed | The slot processes a failed TPDU indication |
| Unexpected procedure | The T=0 state machine rejects a procedure byte |
| PPS failed | PPS fails, is unsupported, or its speed cannot be applied |
| Card removed | Firmware detects a present-to-absent transition |
| Error deactivation | The slot powers down on a communication or activation error |

One incident can increment several counters. UART counts reflect observed
flags, not a count of lost bytes. A PC/SC removal event alone does not
increment Card removed. An unexpected procedure byte is counted at detection
even if the parent state machine does not process the failure indication.
