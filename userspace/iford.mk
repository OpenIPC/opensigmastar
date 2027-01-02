IFORD := $(CURDIR)/iford
IFORD_BASE := $(CURDIR)/infinity6c
# Files come from iford, then from ifado (or from ifliegen, where that is the closer relative), then from infinity6c
IFORD_LIKE_IFLIEGEN := libmi_rgn libmi_ive libSSL_common libBF_common $(patsubst %,lib%_LINUX,AEC BF_2MIC BF_4MIC \
	SSL_2MIC SSL_4MIC VAD MIX MD OD VG)
# From iford and ifliegen only
IFORD_IFLIEGEN := libmi_disp libmi_fb libmi_vdisp libfbc_decode
# From iford only
IFORD_OWN := libmi_ldc libsstaralgo_% libalgo_log libaudio100_common $(patsubst %,lib%_LINUX,VAD100 SSL100 BF100 SE VC) \
	libmi_sed libmi_divp libmi_vpe libmi_gyro libmi_mipitx libmi_panel libmi_vdec libmi_jpd libmi_hdmi libgdl libsigma3a
iford_dirs = $(IFORD) $(if $(filter $(IFORD_OWN),$(1)),,$(if $(filter libaudio_common,$(1)),$(IFORD_BASE) $(CURDIR)/ifliegen,$(CURDIR)/$(if $(filter \
	$(1),$(IFORD_LIKE_IFLIEGEN) $(IFORD_IFLIEGEN)),ifliegen,ifado) $(if $(filter $(1),$(IFORD_IFLIEGEN)),,$(IFORD_BASE))))
IFORD_DIRS := $(call iford_dirs)
IFORD_INC := $(CURDIR)/../include/iford
IFORD_KERNEL := $(addprefix $(CURDIR)/../kernel/,ifado infinity6c)
iford_interface = $(if $(filter $(1),$(IFORD_IFLIEGEN)),$(CURDIR)/../kernel/ifliegen/interface,$(IFORD_KERNEL:%=%/interface))

IFORD_AUDIO := $(patsubst %,lib%_LINUX,AEC AED AGC ANR APC EQ SRC BF_2MIC BF_4MIC SSL_2MIC SSL_4MIC VAD MIX)
IFORD_AUDIO100 := $(patsubst %,lib%_LINUX,VAD100 SSL100 BF100 SE VC)
IFORD_VISION := libMD_LINUX libOD_LINUX libVG_LINUX
# SigmaStar ships these for glibc only and builds them with the headers of the chips before this one
IFORD_V1 := $(addprefix libmi_,sed divp vpe gfx gyro mipitx panel vdec jpd hdmi) libsigma3a
IFORD_ALGO := $(addprefix libsstaralgo_,cls ovseg hseg hgr hpose det ovcls fr)
IFORD_LIBS := $(sort $(addprefix libmi_,common sys sensor vif isp scl rgn venc ai ao shadow ipu ive iqserver disp fb vdisp vdf ldc dummy) \
	libcus3a libispalgo libfbc_decode libcam_os_wrapper libcam_fs_wrapper $(IFORD_AUDIO) $(IFORD_AUDIO100) $(IFORD_VISION) libSED_LINUX libg711 libg726 libss_mbx libgdl $(IFORD_ALGO) $(IFORD_V1))

IFORD_CFLAGS := -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mthumb -O2 -ffunction-sections -fdata-sections \
	-fPIC -DPIC -Wall -D_GNU_SOURCE -DCAM_OS_LINUX_USER -DCHIP_IFADO -DCHIP_IFORD
IFORD_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu -Wl,--gc-sections

iford_names = $(sort $(notdir $(foreach d,$(call iford_dirs,$(1)),$(wildcard $(d)/$(1)/*.c))))
iford_src = $(foreach f,$(filter-out $(IFORD_WITHOUT_$(1)),$(iford_names)),$(firstword $(wildcard $(addsuffix /$(1)/$(f),$(call iford_dirs,$(1))))))
iford_all = $(filter-out $(addprefix %/,$(IFORD_WITHOUT_$(1))),$(foreach l,$(1) $(IFORD_WITH_$(1)),$(call iford_src,$(l)))) $(IFORD_SRCS_$(1))
iford_inc = $(foreach l,$(1) $(IFORD_WITH_$(1)),$(foreach d,$(call iford_dirs,$(l)),-I$(d)/$(l)))
IFORD_WITH_libAPC_LINUX := libANR_LINUX libAGC_LINUX
$(foreach n,2 4,$(eval IFORD_WITH_libSSL_$(n)MIC_LINUX := libSSL_common))
$(foreach n,2 4,$(eval IFORD_WITH_libBF_$(n)MIC_LINUX := libBF_common))
$(foreach l,$(IFORD_AUDIO),$(eval IFORD_WITH_$(l) += libaudio_common))
$(foreach l,$(IFORD_ALGO),$(eval IFORD_WITH_$(l) := libsstaralgo_common libalgo_log))
$(foreach l,$(IFORD_AUDIO100),$(eval IFORD_WITH_$(l) := libaudio100_common libalgo_log))
iford_uses = $(filter-out $(2),$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l $(1) $(foreach l,$(IFORD_LIBS),$(call iford_src,$(l)))))))))
iford_needs = $(foreach l,$(1),$(eval IFORD_DEPS_$(l) += $(2)))

all: $(IFORD_LIBS) libKWS_LINUX

$(call iford_needs,$(filter-out libmi_sys libmi_common,$(filter libmi_% libcus3a,$(IFORD_LIBS))) $(IFORD_VISION),libmi_sys)
$(call iford_needs,libOD_LINUX libVG_LINUX libMD_LINUX,libmi_ive)
$(call iford_needs,libmi_vdf,libmi_shadow)
$(call iford_needs,libmi_sed,libmi_vdf libmi_venc libmi_ive)
$(call iford_needs,libSED_LINUX,libmi_sys libmi_ipu)
$(call iford_needs,$(IFORD_ALGO),libmi_ipu)
$(call iford_needs,libsstaralgo_hseg,libmi_sys libmi_ive)
$(call iford_needs,libsstaralgo_det libsstaralgo_ovcls libsstaralgo_fr,libmi_sys)
$(call iford_needs,$(call iford_uses,'MI_COMMON_\|mi_print.h\|mi_syscall.h',libmi_common),libmi_common)
$(call iford_needs,$(call iford_uses,'CamOs[A-Z]\|mi_syscall.h',libcam_os_wrapper),libcam_os_wrapper)
$(call iford_needs,libmi_ipu libmi_isp,libcam_fs_wrapper)

IFORD_CFLAGS_libcam_os_wrapper := -Wno-sync-nand -funwind-tables -fstack-protector -DSIGMASTAR_MODULE_VERSION=OpenIPC
IFORD_CFLAGS_libcam_fs_wrapper := -fstack-protector -iquote $(IFORD)/libcam_os_wrapper \
	-DSIGMASTAR_MODULE_VERSION=OpenIPC
IFORD_CFLAGS_libispalgo := -O3 -DMinMaxNormalization=MinMaxNormalizationS32 $(IFORD_DIRS:%=-I%/libcus3a) \
	-include $(IFORD_INC)/mi_common_datatype.h $(addprefix -include $(IFORD_INC)/isp/,mi_isp_af_datatype.h iford/mi_isp_hw_dep_datatype.h \
	mi_isp_ae_datatype.h mi_isp_awb_datatype.h mi_isp_cus3a_api.h) -include $(CURDIR)/ifado/libcus3a/isp_3a_if.h
IFORD_LIBS_libispalgo := -lm
IFORD_CFLAGS_libgdl := -O3 -fvisibility=hidden
IFORD_SRCS_libgdl := $(wildcard $(IFORD)/libgdl/*.cpp)
IFORD_LIBS_libgdl := -lm
IFORD_CFLAGS_libmi_ipu := -I$(IFORD)/libcam_fs_wrapper
IFORD_CFLAGS_libmi_ive := -fvisibility=hidden $(IFORD_KERNEL:%=-I%/interface/include/debug)
IFORD_WITHOUT_libmi_ive := ive_check.c ive_device.c ive_memory.c mve_engine.c op_box_avg.c
IFORD_LIBS_libmi_ive := -lm
IFORD_CFLAGS_libfbc_decode := -DINI_BUFFERSIZE=4096
IFORD_SRCS_libmi_fb := $(CURDIR)/../kernel/ifliegen/interface/src/fb/fb_api.c
IFORD_CFLAGS_libmi_iqserver := -include $(IFORD_INC)/mi_sys.h -DIQSERVER_VENC_CHN_NUM=8 \
	-fmacro-prefix-map=$(IFORD)/libmi_iqserver/../../infinity6c/libmi_iqserver/=
# These files include the shared files of the same name
$(OUT)/libmi_iqserver.so: $(addprefix $(IFORD_BASE)/libmi_iqserver/iqserver_,api.c common.c iq.c net_fun.c)
IFORD_SRCS_libmi_ldc := $(foreach d,eptz eis eis_map,$(wildcard $(IFORD)/libmi_ldc/$(d)/*.c))
IFORD_CFLAGS_libmi_ldc := -fwrapv -ffp-contract=off -Wno-parentheses -Wno-pointer-sign $(foreach d,eptz eis eis_map,-I$(IFORD)/libmi_ldc/$(d)) \
	-I$(IFORD)/libcam_fs_wrapper -fmacro-prefix-map=$(IFORD)/libmi_ldc/ldc_disalgo=src/dis/ldc_disalgo
IFORD_LIBS_libmi_ldc := -lm
$(OUT)/libmi_ldc.so: $(wildcard $(IFORD)/libmi_ldc/*/*.h)
IFORD_CFLAGS_libmi_sed := -I$(CURDIR)/mercury6/libcam_os_wrapper -I$(CURDIR)/../include/mercury6
IFORD_V1_SYSCALL := -include $(IFORD)/include_v1/mi_syscall.h
IFORD_CFLAGS_libmi_gfx := $(IFORD_V1_SYSCALL) -I$(CURDIR)/../include/infinity6c
$(foreach l,mipitx panel,$(eval IFORD_CFLAGS_libmi_$(l) := $(IFORD_V1_SYSCALL) -I$(CURDIR)/mercury6/libmi_$(l) -I$(CURDIR)/../include/mercury6) \
	$(eval IFORD_SRCS_libmi_$(l) := $(CURDIR)/mercury6/libmi_$(l)/$(l)_api.c))
IFORD_CFLAGS_libmi_panel += -DMI_SYSCALL_SOC
IFORD_CFLAGS_libmi_vdec := $(IFORD_V1_SYSCALL) -I$(IFORD_BASE)/include -I$(CURDIR)/mercury6/libmi_vdec -I$(CURDIR)/../include/mercury6
IFORD_SRCS_libmi_vdec := $(CURDIR)/mercury6/libmi_vdec/vdec_framing.c
IFORD_CFLAGS_libmi_jpd := $(IFORD_V1_SYSCALL) -I$(IFORD_BASE)/include -I$(IFORD_BASE)/libmi_jpd -I$(CURDIR)/../include/infinity6c
IFORD_CFLAGS_libmi_hdmi := $(IFORD_V1_SYSCALL) -I$(IFORD_BASE)/include -I$(CURDIR)/mercury6/libmi_hdmi -I$(CURDIR)/../include/infinity6c
# The oldest ones do not use the table of open devices
IFORD_OLD_SYSCALL := -include $(IFORD_BASE)/libmi_gyro/mi_syscall.h
$(foreach l,divp vpe gyro,$(eval IFORD_CFLAGS_libmi_$(l) := $(IFORD_OLD_SYSCALL) -I$(CURDIR)/mercury6/libmi_$(l) -I$(CURDIR)/../include/mercury6) \
	$(eval IFORD_SRCS_libmi_$(l) := $(CURDIR)/mercury6/libmi_$(l)/$(l)_api.c))
IFORD_CFLAGS_libsigma3a := -I$(CURDIR)/infinity6e/libsigma3a -Wno-unused-variable
IFORD_SRCS_libsigma3a := $(wildcard $(CURDIR)/infinity6e/libsigma3a/*.c)
IFORD_CFLAGS_libmi_isp := -I$(IFORD)/libcam_fs_wrapper $(IFORD_DIRS:%=-I%/libcus3a) \
	-DENABLE_EARLY_AWB_DONE -DID_API_CUS_EARLY_AWB_DONE=ID_API_CUS_ERALY_AWB_DONE

$(foreach l,$(IFORD_AUDIO) $(IFORD_VISION) libg711 libg726,$(eval IFORD_CFLAGS_$(l) := -O3))
$(foreach l,$(IFORD_AUDIO) libOD_LINUX,$(eval IFORD_LIBS_$(l) := -lm))
$(foreach f,SSL BF,$(foreach n,2 4,$(eval IFORD_CFLAGS_lib$(f)_$(n)MIC_LINUX += -D$(f)_MICS=$(n))))
$(foreach l,MD OD VG,$(eval IFORD_CFLAGS_lib$(l)_LINUX += -include $(shell echo $(l) | tr A-Z a-z)_internal.h))
$(foreach l,$(IFORD_VISION),$(eval IFORD_CFLAGS_$(l) += -I$(IFORD)/libmi_ive))
IFORD_CFLAGS_libSED_LINUX := -O3 -ffp-contract=off
IFORD_LIBS_libSED_LINUX := -lm
$(foreach l,$(IFORD_ALGO) $(IFORD_AUDIO100),$(eval IFORD_CFLAGS_$(l) := -O3 -ffp-contract=off)$(eval IFORD_LIBS_$(l) := -lm))
IFORD_CFLAGS_libVC_LINUX += -fvisibility=hidden -fwrapv
IFORD_CFLAGS_libsstaralgo_hseg += -iquote $(IFORD)/libcam_os_wrapper
IFORD_WITHOUT_libMD_LINUX := ive_add.c ive_ccl.c ive_soft.c
$(foreach l,$(filter-out libAED_LINUX,$(IFORD_AUDIO)),$(eval IFORD_CFLAGS_$(l) += -include $(CURDIR)/ifliegen/libaudio_common/audio_log.h -I$(IFORD_BASE)/libANR_LINUX -I$(IFORD)/libcam_fs_wrapper))
$(foreach l,$(filter-out libAED_LINUX libANR_LINUX libAPC_LINUX,$(IFORD_AUDIO)),$(eval IFORD_SRCS_$(l) += $(IFORD_BASE)/libANR_LINUX/cJSON.c))
$(foreach n,2 4,$(eval IFORD_CFLAGS_libBF_$(n)MIC_LINUX += -Wa,--noexecstack))
$(foreach n,2 4,$(eval IFORD_SRCS_libBF_$(n)MIC_LINUX += $(IFORD_BASE)/libANR_LINUX/nr_vector.c $(wildcard $(IFORD_BASE)/libBF_common/*.neon.s)))
IFORD_CFLAGS_libVAD_LINUX += $(foreach d,$(call iford_dirs,libBF_common),-I$(d)/libBF_common)
IFORD_SRCS_libVAD_LINUX += $(foreach f,vad_api.c vad_core.c vad_filterbank.c vad_gmm.c vad_sp.c,$(firstword \
	$(wildcard $(addsuffix /libBF_common/$(f),$(call iford_dirs,libBF_common)))))
IFORD_WITHOUT_libAED_LINUX := audio_debug.c audio_ic.c audio_json.c audio_log.c
IFORD_SRCS_libAED_LINUX += $(IFORD_BASE)/libaudio_common/audio_ic.c
IFORD_WITHOUT_libAEC_LINUX := aec_api.c
IFORD_SRCS_libAEC_LINUX += $(IFORD_BASE)/libAEC_LINUX/aec_api.c
IFORD_CFLAGS_libAEC_LINUX += -include $(CURDIR)/ifliegen/libAEC_LINUX/aec_internal.h
IFORD_CFLAGS_libAPC_LINUX += -DAGC_SHORT_START
IFORD_CFLAGS_libEQ_LINUX += -I$(IFORD_BASE)/libAPC_LINUX -DEQ_VERSION=\"2024.0329.0000\"
IFORD_SRCS_libEQ_LINUX += $(addprefix $(IFORD_BASE)/libAPC_LINUX/eq_,api.c filter.c stream.c tables.c)

IFORD_FLAGS = $(IFORD_CFLAGS) $(iford_inc) $(foreach d,$(call iford_dirs,$(1)),-fmacro-prefix-map=$(d)/$(1)/=) $(IFORD_CFLAGS_$(1)) \
	$(IFORD_DIRS:%=-I%/include) -I$(IFORD_INC) -I$(IFORD_INC)/isp -I$(IFORD_INC)/isp/iford -I$(IFORD_INC)/ipu/iford \
	$(patsubst %,-I%/src/$(patsubst libmi_%,%,$(1)),$(iford_interface))

define iford_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(call iford_all,$(1)) $(IFORD_DEPS_$(1):%=$(OUT)/%.so) $(wildcard $(foreach l,$(1) $(IFORD_WITH_$(1)),$(foreach d,$(call iford_dirs,$(l)),$(d)/$(l)/*.h)) $(IFORD_DIRS:%=%/include/*.h) \
		$(IFORD_INC)/*.h $(IFORD_INC)/isp/*.h $(IFORD_INC)/isp/iford/*.h $(IFORD_INC)/ipu/iford/*.h)
	@mkdir -p $(OUT)
	$(if $(filter %.cpp,$(call iford_all,$(1))),$(CROSS_COMPILE)g++,$(CC)) $(call IFORD_FLAGS,$(1)) $(IFORD_LDFLAGS) -Wl,-soname,$(1).so -o $$@ $(call iford_all,$(1)) \
		-L$(OUT) $(IFORD_DEPS_$(1):lib%=-l%) $(IFORD_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(IFORD_LIBS),$(eval $(call iford_lib,$(l))))

# Keyword spotting is a static library: the decoder of WeNet with the parts of Kaldi and OpenFst it uses
IFORD_KWS := $(IFORD)/libKWS_LINUX
IFORD_KWS_SRCS := $(foreach d,$(IFORD_KWS) $(IFORD)/libaudio100_common $(IFORD)/libalgo_log,$(wildcard $(d)/*.c $(d)/*.cc)) \
	$(foreach d,decoder utils post_processor kaldi/* openfst/lib,$(wildcard $(IFORD_KWS)/wenet/$(d)/*.cc))
IFORD_KWS_OBJS := $(patsubst $(IFORD)/%,$(OUT)/obj/%.o,$(IFORD_KWS_SRCS))
IFORD_KWS_FLAGS := $(IFORD_CFLAGS) -O3 -ffp-contract=off -fmacro-prefix-map=$(IFORD_KWS)/wenet/= -I$(IFORD_KWS) \
	$(addprefix -isystem $(IFORD_KWS)/wenet,/ /openfst /kaldi) -I$(IFORD)/libaudio100_common -I$(IFORD)/libalgo_log -I$(IFORD_INC) -I$(IFORD_INC)/ipu/iford
$(IFORD_KWS_OBJS): IFORD_KWS_MODE := -fvisibility=hidden -DNDEBUG
$(filter $(OUT)/obj/libKWS_LINUX/wenet/%,$(IFORD_KWS_OBJS)): IFORD_KWS_MODE += -w
$(filter $(OUT)/obj/libKWS_LINUX/wenet/openfst/%,$(IFORD_KWS_OBJS)): IFORD_KWS_MODE := -w -fno-exceptions
$(OUT)/obj/%.c.o: $(IFORD)/%.c
	@mkdir -p $(@D)
	$(CC) $(IFORD_KWS_FLAGS) $(IFORD_KWS_MODE) -MMD -c -o $@ $<
$(OUT)/obj/%.cc.o: $(IFORD)/%.cc
	@mkdir -p $(@D)
	$(CROSS_COMPILE)g++ -std=gnu++17 $(IFORD_KWS_FLAGS) $(IFORD_KWS_MODE) -MMD -c -o $@ $<
-include $(IFORD_KWS_OBJS:.o=.d)
$(OUT)/libKWS_LINUX.a: $(IFORD_KWS_OBJS)
	rm -f $@
	$(CROSS_COMPILE)ar rcs $@ $^
libKWS_LINUX: $(OUT)/libKWS_LINUX.a
.PHONY: libKWS_LINUX
