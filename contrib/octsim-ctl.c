// SPDX-License-Identifier: GPL-2.0-or-later
#include <getopt.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <libusb.h>
#include "../ccid_common/octsim_usb.h"

static void usage(FILE *out)
{
	fprintf(out, "Usage: octsim-ctl --serial SERIAL [--slot 0-7] --status\n"
		     "       octsim-ctl --serial SERIAL --slot 0-7 --pps enable|disable\n");
}

static libusb_device_handle *find_reader(const char *serial)
{
	libusb_device **devices;
	libusb_device_handle *found = NULL;
	ssize_t n = libusb_get_device_list(NULL, &devices);

	if (n < 0) {
		fprintf(stderr, "USB enumeration: %s\n", libusb_error_name(n));
		return NULL;
	}
	for (ssize_t i = 0; i < n; i++) {
		struct libusb_device_descriptor desc;
		libusb_device_handle *h;
		unsigned char id[256];

		if (libusb_get_device_descriptor(devices[i], &desc) ||
		    desc.idVendor != 0x1d50 || desc.idProduct != 0x6141 || !desc.iSerialNumber)
			continue;
		int rc = libusb_open(devices[i], &h);
		if (rc < 0) {
			fprintf(stderr, "Cannot open OCTSIM: %s\n", libusb_error_name(rc));
			continue;
		}
		rc = libusb_get_string_descriptor_ascii(h, desc.iSerialNumber, id, sizeof(id));
		if (rc < 0 || (size_t)rc != strlen(serial) || memcmp(id, serial, rc)) {
			libusb_close(h);
			continue;
		}
		if (found) {
			fprintf(stderr, "Duplicate serial %s, refusing to select a reader\n", serial);
			libusb_close(h);
			libusb_close(found);
			libusb_free_device_list(devices, 1);
			return NULL;
		}
		found = h;
	}
	libusb_free_device_list(devices, 1);
	if (!found)
		fprintf(stderr, "No accessible OCTSIM with serial %s\n", serial);
	return found;
}

static int transfer(libusb_device_handle *h, unsigned slot, uint8_t cmd, int value,
		    unsigned char *data, uint16_t len)
{
	int type = LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_DEVICE |
		   (len ? LIBUSB_ENDPOINT_IN : LIBUSB_ENDPOINT_OUT);
	int rc = libusb_control_transfer(h, type, cmd, value, slot, data, len, 1000);
	if (rc == len)
		return 0;
	fprintf(stderr, "Slot %u request 0x%02x: %s%s\n", slot, cmd,
		rc < 0 ? libusb_error_name(rc) : "short USB response",
		rc == LIBUSB_ERROR_PIPE ? " (check PPS firmware support)" : "");
	return -1;
}

static uint32_t read_le32(const unsigned char *p)
{
	return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int query(libusb_device_handle *h, int slot, int setting)
{
	unsigned char enabled, speed[8];
	if (setting >= 0 && transfer(h, slot, OCTSIM_SET_PPS, setting, NULL, 0))
		return -1;
	if (transfer(h, slot, OCTSIM_GET_PPS, 0, &enabled, 1))
		return -1;
	if (enabled > 1 || (setting >= 0 && enabled != setting)) {
		fprintf(stderr, "Slot %d: unexpected PPS setting %u\n", slot, enabled);
		return -1;
	}
	if (setting >= 0) {
		printf("Slot %d: PPS %s on next activation\n", slot, enabled ? "enabled" : "disabled");
		return 0;
	}
	if (transfer(h, slot, OCTSIM_GET_SPEED, 0, speed, sizeof(speed)))
		return -1;
	printf("%4d  %-10s  ", slot, enabled ? "enabled" : "disabled");
	if (read_le32(speed))
		printf("%10" PRIu32 "  %10" PRIu32 "\n", read_le32(speed), read_le32(speed + 4));
	else
		puts("inactive or speed unavailable");
	return 0;
}

int main(int argc, char **argv)
{
	static const struct option opts[] = {
		{"serial", required_argument, NULL, 's'}, {"slot", required_argument, NULL, 'n'},
		{"pps", required_argument, NULL, 'p'}, {"status", no_argument, NULL, 'q'},
		{"help", no_argument, NULL, 'h'}, {NULL, 0, NULL, 0}
	};
	const char *serial = NULL;
	int slot = -1, setting = -1, status = 0, opt;

	while ((opt = getopt_long(argc, argv, "", opts, NULL)) != -1) {
		switch (opt) {
		case 's':
			if (serial || !*optarg) goto invalid;
			serial = optarg;
			break;
		case 'n':
			if (slot >= 0 || *optarg < '0' || *optarg > '7' || optarg[1]) goto invalid;
			slot = *optarg - '0';
			break;
		case 'p':
			if (setting >= 0) goto invalid;
			if (!strcmp(optarg, "enable")) setting = 1;
			else if (!strcmp(optarg, "disable")) setting = 0;
			else goto invalid;
			break;
		case 'q': status = 1; break;
		case 'h': usage(stdout); return 0;
		default: goto invalid;
		}
	}
	if (!serial || optind != argc || status == (setting >= 0) || (!status && slot < 0))
		goto invalid;

	int rc = libusb_init(NULL);
	if (rc < 0) {
		fprintf(stderr, "libusb: %s\n", libusb_error_name(rc));
		return 1;
	}
	libusb_device_handle *h = find_reader(serial);
	if (h) {
		if (status)
			puts("Slot  PPS (next)  Clock (Hz)  Baud (bps)");
		for (int i = 0; i < 8; i++)
			if ((slot < 0 || slot == i) && query(h, i, setting)) {
				rc = 1;
				break;
			}
		libusb_close(h);
	} else {
		rc = 1;
	}
	libusb_exit(NULL);
	return rc;
invalid:
	usage(stderr);
	return 2;
}
