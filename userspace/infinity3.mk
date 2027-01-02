# infinity3 (MSC313E, MSC316DC, MSC316DM): SigmaStar's middleware libraries from source (docs/infinity3.md).
I3 := $(CURDIR)/infinity3
I3_PUB := $(shell find $(CURDIR)/../include/infinity3 -name '*.h' 2>/dev/null)

I3_LIBS := $(notdir $(wildcard $(I3)/lib* $(I3)/iqserver))

all: $(I3_LIBS)

I3_CFLAGS := -O2 -mthumb -fPIC -fno-strict-aliasing -D_GNU_SOURCE -ffunction-sections -fdata-sections -Wall \
	-I$(CURDIR)/../include/infinity3
I3_LDFLAGS := -shared -Wl,--hash-style=gnu

I3_CFLAGS_libat := -DMAIN_LOG_ONLY -Wa,--noexecstack -Wno-comment -Wno-unused-variable -Wno-unused-function -Wno-discarded-qualifiers
I3_CFLAGS_libtinyalsa := -I$(I3)/libtinyalsa/include

I3_ISP := -I$(CURDIR)/../include/infinity3/isp -O3 -mfpu=neon-vfpv4 -Wno-packed-not-aligned
I3_CFLAGS_libCamUtil := $(I3_ISP) -Wno-misleading-indentation -Wno-stringop-truncation
I3_DEPS_libCamUtil := libat
I3_LIBS_libCamUtil := -ldl -lpthread
I3_CFLAGS_libISP_procfs := $(I3_ISP)
I3_DEPS_libISP_procfs := libCamUtil

I3_CFLAGS_libCamSensor := $(I3_ISP)
I3_DEPS_libCamSensor := libat libCamUtil

I3_CFLAGS_libISP := $(I3_ISP)
I3_DEPS_libISP := libat libCamUtil
I3_LIBS_libISP := -lpthread

I3_CFLAGS_libISP_hal := $(I3_ISP)
I3_DEPS_libISP_hal := libat libCamUtil
I3_LIBS_libISP_hal := -lpthread -lm
I3_SRC_libISP_hal := $(I3)/libCamUtil/msiomap.c

# The register access functions are the same as in libCamUtil, the register table is that of libISP_hal.
I3_CFLAGS_libCamAlgo := $(I3_ISP) -ffp-contract=off -Wno-address-of-packed-member
I3_DEPS_libCamAlgo := libat libCamUtil
I3_LIBS_libCamAlgo := -lpthread -lm
I3_SRC_libCamAlgo := $(I3)/libCamUtil/isp_sys_api.c $(I3)/libISP_hal/src/iq_reg_map.c

I3_OMX := -I$(CURDIR)/../include/infinity3/openmax -I$(CURDIR)/../include/infinity3/openmax/bellagio
I3_CFLAGS_libOMX_BELA := $(I3_OMX) -Wno-array-bounds -Wno-stringop-overflow
I3_LIBS_libOMX_BELA := -ldl -lpthread

I3_CFLAGS_libOMX_IJPE_MEM_MGR := $(I3_OMX) -Wno-use-after-free
I3_DEPS_libOMX_IJPE_MEM_MGR := libOMX_BELA

I3_CFLAGS_libOMX_IJPE_ENC_HW := $(I3_OMX) -Wno-use-after-free
I3_DEPS_libOMX_IJPE_ENC_HW := libOMX_BELA libOMX_IJPE libOMX_IJPE_MEM_MGR

I3_CFLAGS_libOMX_ASPL := $(I3_OMX)
I3_DEPS_libOMX_ASPL := libOMX_BELA

I3_CFLAGS_libOMX_AVQE_A := $(I3_OMX) -mfpu=neon-vfpv4
I3_DEPS_libOMX_AVQE_A := libOMX_BELA
I3_LIBS_libOMX_AVQE_A := -lm

I3_CFLAGS_libOMX_ALSA := $(I3_OMX) -I$(I3)/libtinyalsa/include
I3_DEPS_libOMX_ALSA := libOMX_BELA libtinyalsa

I3_CFLAGS_libOMX_IJPE := $(I3_OMX) -Wno-use-after-free
I3_LIBS_libOMX_IJPE := -ldl -lpthread
I3_DEPS_libOMX_IJPE := libOMX_BELA libOMX_IJPE_MEM_MGR

I3_CFLAGS_libOMX_VVHE := $(I3_OMX)
I3_DEPS_libOMX_VVHE := libOMX_BELA

I3_CFLAGS_libOMX_VMFE := $(I3_OMX)
I3_DEPS_libOMX_VMFE := libOMX_BELA

I3_CFLAGS_libOMX_VSPL := $(I3_OMX)
I3_DEPS_libOMX_VSPL := libOMX_BELA

I3_CFLAGS_libOMX_ACODEC := $(I3_OMX)
I3_DEPS_libOMX_ACODEC := libOMX_BELA

I3_CFLAGS_libOMX_VSRC := $(I3_OMX) -I$(CURDIR)/../include/infinity3/isp -Wno-stringop-truncation
I3_DEPS_libOMX_VSRC := libOMX_BELA libcamera

I3_CFLAGS_libcamera := $(I3_ISP) -Wno-stringop-truncation
I3_DEPS_libcamera := libat libCamUtil libCamSensor libISP libISP_hal libISP_procfs libCamAlgo
I3_LIBS_libcamera := -lpthread -lm

I3_CFLAGS_libMTE_LINUX := -I$(CURDIR)/../include/infinity3/mi -O3 -mfpu=neon-vfpv4 -ffp-contract=off -fsigned-char -Wno-cpp
I3_LIBS_libMTE_LINUX := -lm

I3_CFLAGS_libmi_isp := $(I3_OMX) -I$(CURDIR)/../include/infinity3/mi -I$(CURDIR)/../include/infinity3/isp
I3_LIBS_libmi_isp := -ldl

I3_CFLAGS_iqserver := -I$(I3)/iqserver/src $(I3_OMX) -I$(CURDIR)/../include/infinity3/mi -I$(CURDIR)/../include/infinity3/isp
I3_DEPS_iqserver := libmi_isp libmi
I3_LIBS_iqserver := -lpthread

I3_CFLAGS_libmi := $(I3_OMX) -I$(CURDIR)/../include/infinity3/mi -mfpu=neon-vfpv4 -fno-common
I3_LIBS_libmi := -ldl -lpthread

define i3_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(shell find $(I3)/$(1) -name '*.[chS]') $(I3_SRC_$(1)) $(I3_PUB) $(I3_DEPS_$(1):%=$(OUT)/%.so)
	@mkdir -p $(OUT)
	$(CC) $(I3_CFLAGS) -I$(I3)/$(1) -fmacro-prefix-map=$(I3)/$(1)/= $$(I3_CFLAGS_$(1)) $(I3_LDFLAGS) -Wl,-soname,$(1).so \
		-o $$@ $(shell find $(I3)/$(1) -name '*.[cS]') $(I3_SRC_$(1)) -L$(OUT) $(I3_DEPS_$(1):lib%=-l%) $$(I3_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(I3_LIBS),$(eval $(call i3_lib,$(l))))
