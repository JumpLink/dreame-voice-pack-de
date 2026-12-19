# Build against libefex (https://github.com/YuzukiTsuru/libefex, MIT), tested with commit 3752e38.
# LIBEFEX is its source checkout, LIBEFEX_A the static library built from it (cmake).
LIBEFEX   ?= ../../../libefex
LIBEFEX_A ?= $(LIBEFEX)/build/libefex.a
CFLAGS    += -O2 -Wall -I$(LIBEFEX)/includes $(shell pkg-config --cflags libusb-1.0)
LDLIBS    += $(LIBEFEX_A) $(shell pkg-config --libs libusb-1.0)

all: fes-enter fes-probe fes-write
clean:
	rm -f fes-enter fes-probe fes-write
