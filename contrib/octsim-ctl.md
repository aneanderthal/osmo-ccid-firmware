# Per-slot PPS on sysmoOCTSIM

Build with `make -C contrib octsim-ctl` using pkg-config and libusb-1.0 development
headers. The executable needs libusb-1.0 and permission to open the USB device.
Use the complete USB serial and a zero-based slot. Stock firmware lacks these
requests and may stall them with LIBUSB_ERROR_PIPE.

```sh
./octsim-ctl --serial "$SERIAL" --status
./octsim-ctl --serial "$SERIAL" --slot 3 --pps enable
./octsim-ctl --serial "$SERIAL" --slot 3 --status
./octsim-ctl --serial "$SERIAL" --slot 3 --pps disable
```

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
