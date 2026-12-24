I6C := $(CURDIR)/infinity6c
I6C_KERNEL := $(CURDIR)/../kernel/infinity6c

I6C_LIBS := $(notdir $(wildcard $(I6C)/lib*))
I6C_CFLAGS := -march=armv7-a+simd -mfpu=neon -O3 -ffunction-sections -fdata-sections -fPIC -DPIC -Wall \
	-I$(I6C)/include -I$(CURDIR)/../include/infinity6c
I6C_LDFLAGS := -shared -Wl,--hash-style=gnu

i6c_mod = $(patsubst libmi_%,%,$(1))

all: $(I6C_LIBS)

I6C_SYSCALL_USERS := $(filter-out libmi_sys libmi_common,$(I6C_LIBS))
$(foreach l,$(I6C_SYSCALL_USERS),$(eval I6C_LIBS_$(l) += -L$(OUT) -lmi_sys))
$(foreach l,$(I6C_SYSCALL_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libmi_sys.so))

I6C_PRINT_USERS := $(filter-out libmi_common,$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l mi_print.h $(I6C_LIBS:%=$(I6C)/%/*.c)))))))
$(foreach l,$(I6C_PRINT_USERS),$(eval I6C_LIBS_$(l) += -lmi_common))
$(foreach l,$(I6C_PRINT_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libmi_common.so))

define i6c_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(wildcard $(I6C)/$(1)/*.c) $(wildcard $(I6C)/$(1)/*.h) $(wildcard $(I6C)/include/*.h)
	@mkdir -p $(OUT)
	$(CC) $(I6C_CFLAGS) -I$(I6C)/$(1) -I$(I6C_KERNEL)/interface/src/$(call i6c_mod,$(1)) \
		-fmacro-prefix-map=$(I6C)/$(1)/= $(I6C_LDFLAGS) -Wl,-soname,$(1).so -o $$@ $(wildcard $(I6C)/$(1)/*.c) \
		$$(I6C_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(I6C_LIBS),$(eval $(call i6c_lib,$(l))))
