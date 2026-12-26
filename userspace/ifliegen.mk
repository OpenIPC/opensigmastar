IFLIEGEN_SDK_INC := $(CURDIR)/../include/ifliegen
MI_LIBS ?= $(error MI_LIBS must name the directory with the SDK's libmi_*.so)
IFLIEGEN_LIBS := mi_sys mi_common mi_sensor mi_vif mi_isp mi_scl mi_venc mi_ai mi_rgn \
	mi_ipu cus3a ispalgo cam_fs_wrapper cam_os_wrapper

all: samples

samples: $(OUT)/stream
$(OUT)/stream: $(CURDIR)/infinity6c/samples/stream.c
	@mkdir -p $(@D)
	$(CC) -std=gnu11 -O2 -Wall -D_GNU_SOURCE -DIFLIEGEN -I$(IFLIEGEN_SDK_INC) \
		-I$(IFLIEGEN_SDK_INC)/isp/ifliegen -I$(IFLIEGEN_SDK_INC)/isp \
		-o $@ $< -L$(MI_LIBS) -Wl,--no-as-needed $(IFLIEGEN_LIBS:%=-l%) -ldl -lm -lpthread

.PHONY: samples
