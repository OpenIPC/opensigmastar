IFADO := $(CURDIR)/ifado
IFADO_BASE := $(CURDIR)/infinity6c
IFADO_INC := $(CURDIR)/../include/ifado
IFADO_KERNEL := $(CURDIR)/../kernel/ifado

IFADO_AUDIO := $(patsubst %,lib%_LINUX,AEC AED AGC ANR APC SRC BF_2MIC BF_4MIC SSL_2MIC SSL_4MIC)
IFADO_VISION := libMD_LINUX libOD_LINUX libVG_LINUX
IFADO_LIBS := $(sort $(addprefix libmi_,common sys sensor vif isp scl rgn venc ai ao ipu ive iqserver) \
	libcus3a libispalgo libcam_os_wrapper libcam_fs_wrapper $(IFADO_AUDIO) $(IFADO_VISION) libg711 libg726)

IFADO_CFLAGS := -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mthumb -O2 -ffunction-sections -fdata-sections \
	-fPIC -DPIC -Wall -D_GNU_SOURCE -DCAM_OS_LINUX_USER -DCHIP_IFADO -DMI_FD_TABLE_SIZE=46 -DMI_SYSCALL_CHECK_PID=TRUE
IFADO_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu -Wl,--gc-sections

ifado_src = $(wildcard $(IFADO)/$(1)/*.c) \
	$(filter-out $(addprefix $(IFADO_BASE)/$(1)/,$(notdir $(wildcard $(IFADO)/$(1)/*.c))),$(wildcard $(IFADO_BASE)/$(1)/*.c))
ifado_all = $(foreach l,$(1) $(IFADO_WITH_$(1)),$(call ifado_src,$(l)))
IFADO_WITH_libAPC_LINUX := libANR_LINUX libAGC_LINUX
$(foreach n,2 4,$(eval IFADO_WITH_libSSL_$(n)MIC_LINUX := libSSL_common))
$(foreach n,2 4,$(eval IFADO_WITH_libBF_$(n)MIC_LINUX := libBF_common))
$(foreach l,$(IFADO_AUDIO),$(eval IFADO_WITH_$(l) += libaudio_common))
ifado_uses = $(filter-out $(2),$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l $(1) $(foreach l,$(IFADO_LIBS),$(call ifado_src,$(l)))))))))
ifado_needs = $(foreach l,$(1),$(eval IFADO_DEPS_$(l) += $(2)))

all: $(IFADO_LIBS)

$(call ifado_needs,$(filter-out libmi_sys libmi_common,$(filter libmi_% libcus3a,$(IFADO_LIBS))) $(IFADO_VISION),libmi_sys)
$(call ifado_needs,libOD_LINUX libVG_LINUX,libmi_ive)
$(call ifado_needs,$(call ifado_uses,'MI_COMMON_\|mi_print.h\|mi_syscall.h',libmi_common),libmi_common)
$(call ifado_needs,$(call ifado_uses,'CamOs[A-Z]\|mi_syscall.h',libcam_os_wrapper),libcam_os_wrapper)

IFADO_CFLAGS_libcam_os_wrapper := -Wno-sync-nand -funwind-tables -fstack-protector -DSIGMASTAR_MODULE_VERSION=OpenIPC
IFADO_CFLAGS_libcam_fs_wrapper := -fstack-protector -iquote $(IFADO_BASE)/libcam_os_wrapper \
	-DSIGMASTAR_MODULE_VERSION=OpenIPC
IFADO_CFLAGS_libispalgo := -O3 -I$(IFADO)/libcus3a -I$(IFADO_BASE)/libcus3a \
	$(addprefix -include $(IFADO_INC)/isp/,mi_isp_af_datatype.h ifado/mi_isp_hw_dep_datatype.h \
	mi_isp_ae_datatype.h mi_isp_awb_datatype.h mi_isp_cus3a_api.h) -include $(IFADO)/libcus3a/isp_3a_if.h
IFADO_LIBS_libispalgo := -lm
$(call ifado_needs,libmi_ipu,libcam_fs_wrapper)
IFADO_CFLAGS_libmi_ive := -fvisibility=hidden
IFADO_LIBS_libmi_ive := -lm
IFADO_CFLAGS_libmi_iqserver := -include $(IFADO_INC)/mi_sys.h -DIQSERVER_CHIP='"IFADO"' -DIQSERVER_CHIP_ID=ID_CHIP_IFADO -DIQSERVER_VENC_CHN_NUM=8
# iqserver_api.c and iqserver_iq.c include the shared files of the same name
$(OUT)/libmi_iqserver.so: $(addprefix $(IFADO_BASE)/libmi_iqserver/iqserver_,api.c iq.c)
IFADO_CFLAGS_libmi_isp := -I$(IFADO)/libcus3a -I$(IFADO_BASE)/libcus3a

$(foreach l,$(IFADO_AUDIO) $(IFADO_VISION) libg711 libg726,$(eval IFADO_CFLAGS_$(l) := -O3))
$(foreach l,$(IFADO_AUDIO) libOD_LINUX,$(eval IFADO_LIBS_$(l) := -lm))
$(foreach f,SSL BF,$(foreach n,2 4,$(eval IFADO_CFLAGS_lib$(f)_$(n)MIC_LINUX += -D$(f)_MICS=$(n))))
$(foreach n,2 4,$(eval IFADO_CFLAGS_libBF_$(n)MIC_LINUX += -Wa,--noexecstack -I$(IFADO_BASE)/libANR_LINUX \
	$(IFADO_BASE)/libANR_LINUX/nr_vector.c $(wildcard $(IFADO_BASE)/libBF_common/*.neon.s)))
IFADO_CFLAGS_libAPC_LINUX += -DAGC_SHORT_START

define ifado_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(call ifado_all,$(1)) $(IFADO_DEPS_$(1):%=$(OUT)/%.so) $(wildcard $(IFADO)/$(1)/*.h $(IFADO_BASE)/$(1)/*.h \
		$(IFADO)/include/*.h $(IFADO_BASE)/include/*.h $(IFADO_INC)/*.h $(IFADO_INC)/isp/*.h $(IFADO_INC)/isp/ifado/*.h)
	@mkdir -p $(OUT)
	$(CC) $(IFADO_CFLAGS) $(foreach l,$(1) $(IFADO_WITH_$(1)),-I$(IFADO)/$(l) -I$(IFADO_BASE)/$(l)) -I$(IFADO)/include -I$(IFADO_INC) -I$(IFADO_INC)/isp \
		-I$(IFADO_INC)/isp/ifado -I$(IFADO_BASE)/include -I$(IFADO_KERNEL)/interface/src/$(patsubst libmi_%,%,$(1)) \
		-fmacro-prefix-map=$(IFADO)/$(1)/= -fmacro-prefix-map=$(IFADO_BASE)/$(1)/= $(IFADO_LDFLAGS) \
		-Wl,-soname,$(1).so $(IFADO_CFLAGS_$(1)) -o $$@ $(call ifado_all,$(1)) -L$(OUT) $(IFADO_DEPS_$(1):lib%=-l%) \
		$(IFADO_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(IFADO_LIBS),$(eval $(call ifado_lib,$(l))))

IFADO_TESTS := $(notdir $(basename $(wildcard $(IFADO)/test/*.c)))
IFADO_TEST_LIBS := $(filter libmi_% libcus3a libispalgo libcam_os_wrapper,$(IFADO_LIBS))

define ifado_test
$(OUT)/$(1): $(IFADO)/test/$(1).c $(IFADO_TEST_LIBS:%=$(OUT)/%.so)
	$(CC) $(IFADO_CFLAGS) -I$(IFADO_INC) -I$(IFADO_INC)/isp -I$(IFADO_INC)/isp/ifado -I$(IFADO_INC)/ipu/ifado \
		-I$(IFADO)/libmi_ipu -I$(IFADO_BASE)/libmi_ipu -I$(IFADO_BASE)/libmi_iqserver -o $$@ $$< -L$(OUT) -Wl,-rpath-link,$(OUT) \
		$(IFADO_TEST_LIBS:lib%=-l%) -lm -lpthread
endef
$(foreach t,$(IFADO_TESTS),$(eval $(call ifado_test,$(t))))
tests: $(IFADO_TESTS:%=$(OUT)/%)
.PHONY: tests
