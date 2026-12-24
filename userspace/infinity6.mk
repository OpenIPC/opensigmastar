# infinity6 (SSC323, SSC325): the MI libraries from source (docs/infinity6.md).
# Needs GCC 12 or newer for -ftrivial-auto-var-init.
I6 := $(CURDIR)/infinity6

I6_LIBS := $(notdir $(wildcard $(I6)/lib*))

# The sources keep SigmaStar's reads of uninitialized locals. Zeroing locals
# keeps the optimizer from acting on those, and gives the rare paths that reach
# them a defined value.
I6_CFLAGS := -O2 -mthumb -fPIC -fno-strict-aliasing -fno-stack-protector \
	-ftrivial-auto-var-init=zero -D_GNU_SOURCE \
	-Wall -Wno-unused-but-set-variable -Wno-unused-variable \
	-include $(I6)/include/release.h -I$(I6)/include
I6_LDFLAGS := -shared -nostdlib

all: $(I6_LIBS)

define i6_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(I6)/$(1)/$(1).c $(I6)/$(1)/$(1).h $(I6)/include/mi_ioctl.h $(I6)/include/release.h
	@mkdir -p $(OUT)
	$(CC) $(I6_CFLAGS) $(I6_LDFLAGS) -o $$@ $$< -lgcc
.PHONY: $(1)
endef
$(foreach l,$(I6_LIBS),$(eval $(call i6_lib,$(l))))
