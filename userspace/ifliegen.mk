IFLIEGEN := $(CURDIR)/ifliegen
IFLIEGEN_BASE := $(CURDIR)/infinity6c
IFLIEGEN_INC := $(CURDIR)/../include/ifliegen
IFLIEGEN_KERNEL := $(CURDIR)/../kernel/ifliegen
MI_LIBS ?= $(OUT)

IFLIEGEN_AUDIO := $(patsubst %,lib%_LINUX,AEC AGC ANR APC EQ SRC BF_2MIC BF_4MIC SSL_2MIC SSL_4MIC VAD MIX DH)
IFLIEGEN_VISION := libMD_LINUX libOD_LINUX libVG_LINUX
IFLIEGEN_LIBS := libmi_common libcam_os_wrapper libcam_fs_wrapper libmi_sys libmi_sensor libmi_vif libmi_scl \
	libmi_venc libmi_rgn libmi_ai libmi_ao libmi_ipu libmi_vdf libmi_ive libispalgo libcus3a libmi_isp libmi_iqserver \
	libmi_disp libmi_vdisp libmi_fb libmi_dummy $(IFLIEGEN_AUDIO) $(IFLIEGEN_VISION) libg711 libg726 \
	libfbc_decode

IFLIEGEN_CFLAGS := -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mthumb -O2 -ffunction-sections -fdata-sections \
	-fPIC -DPIC -Wall -D_GNU_SOURCE -DCAM_OS_LINUX_USER -DMI_SYSCALL_CHECK_PID=TRUE
IFLIEGEN_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu -Wl,--gc-sections

IFLIEGEN_CFLAGS_libcam_os_wrapper := -Wno-sync-nand -funwind-tables -fstack-protector -DSIGMASTAR_MODULE_VERSION=OpenIPC
IFLIEGEN_LIBS_libcam_os_wrapper := -Wl,--no-as-needed -ldl -lpthread
IFLIEGEN_CFLAGS_libcam_fs_wrapper := -fstack-protector -iquote $(IFLIEGEN)/libcam_os_wrapper \
	-DSIGMASTAR_MODULE_VERSION=OpenIPC
IFLIEGEN_LIBS_libcam_fs_wrapper := -Wl,--no-as-needed -ldl -lpthread
IFLIEGEN_CFLAGS_libmi_vdf := -I$(IFLIEGEN_KERNEL)/interface/include/vdf
IFLIEGEN_CFLAGS_libmi_dummy := -I$(IFLIEGEN_KERNEL)/interface/include/dummy
IFLIEGEN_SRCS_libmi_fb := $(IFLIEGEN_KERNEL)/interface/src/fb/fb_api.c
IFLIEGEN_CFLAGS_libmi_ive := -I$(IFLIEGEN_KERNEL)/interface/include/debug -fvisibility=hidden
IFLIEGEN_LIBS_libmi_ive := -lm
IFLIEGEN_CFLAGS_libispalgo := -O3 -ffp-contract=off
IFLIEGEN_LIBS_libispalgo := -lm
IFLIEGEN_CFLAGS_libcus3a := -I$(IFLIEGEN)/libispalgo
IFLIEGEN_CFLAGS_libmi_isp := -I$(IFLIEGEN)/libcus3a -I$(IFLIEGEN)/libispalgo -I$(IFLIEGEN_KERNEL)/interface/include/isp
IFLIEGEN_LIBS_libmi_isp := -lm
IFLIEGEN_CFLAGS_libmi_iqserver := -fvisibility=hidden
IFLIEGEN_CFLAGS_libfbc_decode := -DINI_BUFFERSIZE=4096

ifliegen_src = $(wildcard $(IFLIEGEN)/$(1)/*.c) $(if $(filter $(IFLIEGEN_AUDIO) $(IFLIEGEN_VISION) \
	libaudio_common libSSL_common libBF_common libg711 libg726,$(1)),$(filter-out \
	$(addprefix $(IFLIEGEN_BASE)/$(1)/,$(notdir $(wildcard $(IFLIEGEN)/$(1)/*.c)) $(IFLIEGEN_WITHOUT_$(1))),$(wildcard \
	$(IFLIEGEN_BASE)/$(1)/*.c)))
IFLIEGEN_WITHOUT_libMD_LINUX := ive_add.c ive_ccl.c ive_soft.c
IFLIEGEN_WITHOUT_libAPC_LINUX := $(notdir $(wildcard $(IFLIEGEN)/libEQ_LINUX/*.c))
IFLIEGEN_WITH_libAPC_LINUX := libANR_LINUX libAGC_LINUX libEQ_LINUX
$(foreach n,2 4,$(eval IFLIEGEN_WITH_libSSL_$(n)MIC_LINUX := libSSL_common))
$(foreach n,2 4,$(eval IFLIEGEN_WITH_libBF_$(n)MIC_LINUX := libBF_common))
$(foreach l,$(IFLIEGEN_AUDIO),$(eval IFLIEGEN_WITH_$(l) += libaudio_common))
$(foreach l,$(IFLIEGEN_AUDIO) $(IFLIEGEN_VISION) libg711 libg726,$(eval IFLIEGEN_CFLAGS_$(l) := -O3 \
	$(foreach d,$(l) $(IFLIEGEN_WITH_$(l)),-I$(IFLIEGEN)/$(d) -I$(IFLIEGEN_BASE)/$(d)) -I$(IFLIEGEN_BASE)/include))
$(foreach l,$(IFLIEGEN_AUDIO) libOD_LINUX,$(eval IFLIEGEN_LIBS_$(l) := -lm))
$(foreach l,MD OD VG,$(eval IFLIEGEN_CFLAGS_lib$(l)_LINUX += \
	-include $(IFLIEGEN)/lib$(l)_LINUX/$(shell echo $(l) | tr A-Z a-z)_internal.h))
$(foreach f,SSL BF,$(foreach n,2 4,$(eval IFLIEGEN_CFLAGS_lib$(f)_$(n)MIC_LINUX += -D$(f)_MICS=$(n))))
$(foreach n,2 4,$(eval IFLIEGEN_CFLAGS_libBF_$(n)MIC_LINUX += -Wa,--noexecstack -I$(IFLIEGEN_BASE)/libANR_LINUX \
	$(IFLIEGEN_BASE)/libANR_LINUX/nr_vector.c $(wildcard $(IFLIEGEN_BASE)/libBF_common/*.neon.s)))
IFLIEGEN_CFLAGS_libVAD_LINUX += -I$(IFLIEGEN)/libBF_common -I$(IFLIEGEN_BASE)/libBF_common
IFLIEGEN_SRCS_libVAD_LINUX := $(IFLIEGEN)/libBF_common/vad_api.c \
	$(patsubst %,$(IFLIEGEN_BASE)/libBF_common/vad_%.c,core filterbank gmm sp)
$(foreach l,$(IFLIEGEN_AUDIO),$(eval IFLIEGEN_CFLAGS_$(l) += -include $(IFLIEGEN)/libaudio_common/audio_log.h \
	-I$(IFLIEGEN_BASE)/libANR_LINUX $(if $(filter libANR_LINUX libAPC_LINUX,$(l)),,$(IFLIEGEN_BASE)/libANR_LINUX/cJSON.c)))
IFLIEGEN_CFLAGS_libAPC_LINUX += -DAGC_SHORT_START -iquote $(IFLIEGEN)/libEQ_LINUX -include $(IFLIEGEN)/libAPC_LINUX/apc_types.h \
	-include AudioSRCProcess.h -D__AUDIO_SRC_PROCESS_H__ -I$(IFLIEGEN)/libSRC_LINUX -I$(IFLIEGEN_BASE)/libSRC_LINUX \
	$(IFLIEGEN_BASE)/libSRC_LINUX/src_filter.c $(IFLIEGEN_BASE)/libSRC_LINUX/src_coefficients.c
IFLIEGEN_CFLAGS_libSRC_LINUX += -D__AUDIO_SRC_PROCESS_H__ -include AudioSRCProcess.h
IFLIEGEN_CFLAGS_libAEC_LINUX += -include aec_internal.h
IFLIEGEN_CFLAGS_libEQ_LINUX += -include AudioEqProcess.h
IFLIEGEN_CFLAGS_libAGC_LINUX += -include AudioAgcProcess.h
IFLIEGEN_CFLAGS_libANR_LINUX += -include AudioAnrProcess.h -include AudioSRCProcess.h \
	-D__AUDIO_SRC_PROCESS_H__ -I$(IFLIEGEN_BASE)/libSRC_LINUX \
	$(IFLIEGEN_BASE)/libSRC_LINUX/src_filter.c $(IFLIEGEN_BASE)/libSRC_LINUX/src_coefficients.c

IFLIEGEN_SAMPLE_LIBS := mi_sys mi_common mi_sensor mi_vif mi_isp mi_scl mi_venc mi_ai mi_rgn \
	mi_ipu cus3a ispalgo cam_fs_wrapper cam_os_wrapper

all: $(IFLIEGEN_LIBS)

define ifliegen_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(IFLIEGEN_SRCS_$(1)) $(foreach l,$(1) $(IFLIEGEN_WITH_$(1)),$(call ifliegen_src,$(l))) \
		$(wildcard $(IFLIEGEN)/$(1)/*.h $(IFLIEGEN)/include/*.h $(IFLIEGEN_INC)/*.h \
		$(IFLIEGEN_INC)/isp/*.h $(IFLIEGEN_INC)/isp/ifliegen/*.h $(IFLIEGEN_KERNEL)/interface/src/$(patsubst libmi_%,%,$(1))/*.h)
	@mkdir -p $(OUT)
	$(CC) $(IFLIEGEN_CFLAGS) -I$(IFLIEGEN)/$(1) -I$(IFLIEGEN)/include -I$(IFLIEGEN_INC) -I$(IFLIEGEN_INC)/isp/ifliegen \
		-I$(IFLIEGEN_INC)/isp -I$(IFLIEGEN_KERNEL)/interface/src/$(patsubst libmi_%,%,$(1)) \
		-fmacro-prefix-map=$(IFLIEGEN)/$(1)/= $(IFLIEGEN_LDFLAGS) -Wl,-soname,$(1).so $(IFLIEGEN_CFLAGS_$(1)) \
		-o $$@ $$(filter %.c,$$^) $(IFLIEGEN_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(IFLIEGEN_LIBS),$(eval $(call ifliegen_lib,$(l))))

samples: $(OUT)/stream
$(OUT)/stream: $(CURDIR)/infinity6c/samples/stream.c $(IFLIEGEN_SAMPLE_LIBS:%=$(MI_LIBS)/lib%.so)
	@mkdir -p $(@D)
	$(CC) -std=gnu11 -O2 -Wall -D_GNU_SOURCE -DIFLIEGEN -I$(IFLIEGEN_INC) \
		-I$(IFLIEGEN_INC)/isp/ifliegen -I$(IFLIEGEN_INC)/isp \
		-o $@ $< -L$(MI_LIBS) -Wl,--no-as-needed $(IFLIEGEN_SAMPLE_LIBS:%=-l%) -ldl -lm -lpthread

.PHONY: samples
