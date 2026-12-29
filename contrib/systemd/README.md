# Configure sysmoOCTSIM PPS before pcscd starts

This optional setup applies one PPS setting to all slots on all connected
sysmoOCTSIM readers. It requires firmware with USB PPS control and the
[octsim-ctl utility](../octsim-ctl.md) with `--all-readers` and `--all`.

The first start of pcscd after boot pulls in the oneshot, including when
a client connects to pcscd.socket. pcscd waits for the command to finish.
A successful run stays active until shutdown, so later pcscd starts skip it.
If configuration fails, pcscd can still start. A later pcscd start can
trigger the failed unit again.

## Install

Build from the firmware repository root on the target host. On Debian the
build dependencies are build-essential, pkg-config and libusb-1.0-0-dev.

```sh
make -C contrib octsim-ctl
sudo install -Dm755 contrib/octsim-ctl /usr/local/bin/octsim-ctl
sudo install -Dm644 contrib/systemd/octsim-pps /etc/default/octsim-pps
sudo install -Dm644 contrib/systemd/octsim-pps.service /etc/systemd/system/octsim-pps.service
sudo install -Dm644 contrib/systemd/pcscd.service.d/octsim-pps.conf /etc/systemd/system/pcscd.service.d/octsim-pps.conf
sudo systemctl daemon-reload
```

The sample sets `PPS=enable`. To turn PPS off, set `PPS=disable` in
`/etc/default/octsim-pps`. The drop-in starts the oneshot automatically.
There is no separate enable step. The baud-rate limit remains a libccid
setting.

## Apply and inspect

If pcscd is already running, use the following command to apply the policy
now. Use it again after changing the default file or attaching another reader.

```sh
sudo systemctl restart octsim-pps.service
systemctl status octsim-pps.service
journalctl -b -u octsim-pps.service
sudo /usr/local/bin/octsim-ctl --all-readers --status
```

The command sets PPS for the next card activation. Existing sessions keep
their negotiated speed. Only readers present when the command runs are
configured. Stopping the unit does not undo a setting.

## Remove

To leave the readers with PPS disabled, apply `PPS=disable` before removal.

```sh
sudo systemctl stop octsim-pps.service
sudo rm /etc/systemd/system/pcscd.service.d/octsim-pps.conf
sudo rm /etc/systemd/system/octsim-pps.service /etc/default/octsim-pps
sudo systemctl daemon-reload
```
