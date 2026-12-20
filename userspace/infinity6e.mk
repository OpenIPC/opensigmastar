I6E := $(CURDIR)/infinity6e

I6E_LIBS := $(notdir $(wildcard $(I6E)/lib*))
I6E_CFLAGS := -march=armv7-a+fp -mfpu=vfpv3-d16 -O2 -fPIC -DPIC \
	-fno-stack-protector -fno-unwind-tables -Wall -Wno-unused-variable
I6E_LDFLAGS := -shared -Wl,--hash-style=gnu

all: $(I6E_LIBS)

define i6e_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(wildcard $(I6E)/$(1)/*.c) $(wildcard $(I6E)/$(1)/*.h)
	@mkdir -p $(OUT)
	$(CC) $(I6E_CFLAGS) -I$(I6E)/$(1) -fmacro-prefix-map=$(I6E)/$(1)/= $(I6E_LDFLAGS) -o $$@ $(wildcard $(I6E)/$(1)/*.c)
.PHONY: $(1)
endef
$(foreach l,$(I6E_LIBS),$(eval $(call i6e_lib,$(l))))
