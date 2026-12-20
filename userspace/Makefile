CHIPARCH ?=
CROSS_COMPILE ?= arm-openipc-linux-gnueabihf-
CC := $(CROSS_COMPILE)gcc
OUT := $(CURDIR)/out

ifeq ($(CHIPARCH),)
$(error CHIPARCH must be set, e.g. CHIPARCH=mercury6)
endif

include $(CURDIR)/$(CHIPARCH).mk

clean:
	rm -rf $(OUT)

.PHONY: all clean
