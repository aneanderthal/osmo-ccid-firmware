CFLAGS=-Wall -g `pkg-config --cflags libusb-1.0`

LDFLAGS=-lasan `pkg-config --libs libusb-1.0`

ccid-control: ccid-control.o
	$(CC) $(LDFLAGS) -o $@ $^

octsim-ctl: octsim-ctl.c ../ccid_common/octsim_usb.h
	$(CC) $(CFLAGS) -o $@ $< $(shell pkg-config --libs libusb-1.0)

%.o: %.c
	$(CC) $(CFLAGS) -o $@ -c $^

clean:
	rm -f octsim-ctl ccid-control *.o
