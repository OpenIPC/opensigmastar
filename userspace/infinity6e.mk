I6E := $(CURDIR)/infinity6e
I6E_I6C := $(CURDIR)/infinity6c
I6E_INC ?= $(CURDIR)/../include/infinity6e
I6E_REL := project_commit.ceb04c4 sdk_commit.dc99390
I6E_SDK_REL := project_commit.52ea7c8 sdk_commit.61c0d73

I6E_OWN := $(filter-out libaudio_common libAPC_common,$(notdir $(wildcard $(I6E)/lib*)))
I6E_SAME := libfbc_decode libg711 libg726
I6E_LIBS := $(I6E_OWN) $(I6E_SAME)
I6E_CFLAGS := -mtune=cortex-a9 -march=armv7-a+simd -mfpu=neon -mfloat-abi=hard -mthumb -O2 -ffunction-sections \
	-fdata-sections -fPIC -DPIC -fno-strict-aliasing -fno-stack-protector -fno-unwind-tables -Wall -Wno-pointer-sign -Wno-unused-variable \
	-Wno-unused-but-set-variable -D_GNU_SOURCE -DCAM_OS_LINUX_USER -I$(I6E)/include -I$(I6E)/libcam_os_wrapper \
	-I$(I6E)/libcam_fs_wrapper -I$(I6E_INC)
I6E_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu

i6e_ver = -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module $(1) version: $(I6E_REL) build_time.20220607$(2)'
i6e_sdk_ver = -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module $(1) version: $(I6E_SDK_REL) build_time.20210913$(2)' \
	-include $(I6E)/include/mi_version.h
i6e_mi_ver = $(call i6e_ver,$(1),$(2)) -include $(I6E)/include/mi_version.h

I6E_CFLAGS_libcus3a := $(call i6e_ver,misc_cus3a,095210)
I6E_CFLAGS_libispalgo := $(call i6e_ver,misc_ispalgo,095210) -Wno-unused-function -Wno-address
I6E_CFLAGS_libmi_ai := $(call i6e_mi_ver,mi_ai,094207) -Wno-array-bounds
I6E_CFLAGS_libmi_ao := $(call i6e_mi_ver,mi_ao,094204)
I6E_CFLAGS_libmi_divp := $(call i6e_mi_ver,mi_divp,094217)
I6E_CFLAGS_libmi_ipu := $(call i6e_mi_ver,mi_ipu,094203)
I6E_CFLAGS_libmi_iqserver := $(call i6e_mi_ver,mi_iqserver,094153) -Wno-maybe-uninitialized
I6E_CFLAGS_libmi_isp := $(call i6e_mi_ver,mi_isp,094153)
I6E_CFLAGS_libmi_rgn := $(call i6e_mi_ver,mi_rgn,094204)
I6E_CFLAGS_libmi_sensor := $(call i6e_mi_ver,mi_sensor,094202)
I6E_CFLAGS_libmi_shadow := $(call i6e_mi_ver,mi_shadow,094203)
I6E_CFLAGS_libmi_sys := $(call i6e_mi_ver,mi_sys,094221) -Wno-stringop-truncation
I6E_CFLAGS_libmi_venc := $(call i6e_mi_ver,mi_venc,094225)
I6E_CFLAGS_libmi_vif := $(call i6e_mi_ver,mi_vif,094204)
I6E_CFLAGS_libmi_vpe := $(call i6e_mi_ver,mi_vpe,094212)
I6E_CFLAGS_libmi_cipher := $(call i6e_sdk_ver,mi_cipher,182226)
I6E_CFLAGS_libmi_common := $(call i6e_sdk_ver,mi_common,182107)
I6E_CFLAGS_libmi_disp := $(call i6e_sdk_ver,mi_disp,182233)
I6E_CFLAGS_libmi_gyro := $(call i6e_sdk_ver,mi_gyro,182138)
I6E_CFLAGS_libmi_ldc := $(call i6e_sdk_ver,mi_ldc,182146)
I6E_CFLAGS_libmi_mipitx := $(call i6e_sdk_ver,mi_mipitx,182104)
I6E_CFLAGS_libmi_panel := $(call i6e_sdk_ver,mi_panel,182330)
I6E_CFLAGS_libmi_vdisp := $(call i6e_sdk_ver,mi_vdisp,182337)
I6E_CFLAGS_libfbc_decode := -DINI_BUFFERSIZE=4096
I6E_AUDIO := -O3 -I$(I6E_I6C)/libaudio_common $(I6E)/libaudio_common/audio_ic.c
I6E_FFT := $(I6E)/libaudio_common/audio_fft.c $(addprefix $(I6E_I6C)/libaudio_common/,NE10_fft.c NE10_rfft_float32.neonintrinsic.c)
I6E_AEC := $(I6E_I6C)/libAEC_LINUX/aec_tables.c $(addprefix $(I6E_I6C)/libaudio_common/,audio_math.c audio_noise.c audio_tables.c)
I6E_CFLAGS_libSRC_LINUX := $(I6E_AUDIO)
I6E_CFLAGS_libSSL_LINUX := $(I6E_AUDIO) $(I6E_FFT)
I6E_BF := $(wildcard $(I6E)/libBF_LINUX/*.s) $(wildcard $(I6E_I6C)/libBF_common/NE10_*.neon.s) $(I6E_I6C)/libANR_LINUX/nr_vector.c $(I6E_I6C)/libaudio_common/audio_math.c
I6E_CFLAGS_libBF_LINUX := $(I6E_AUDIO) $(filter-out %/audio_fft.c,$(I6E_FFT)) $(I6E_BF) -Wa,--noexecstack -I$(I6E_I6C)/libANR_LINUX -I$(I6E_I6C)/libBF_common
I6E_CFLAGS_libAEC_LINUX := $(I6E_AUDIO) $(I6E_FFT) $(I6E_AEC)
I6E_APC := $(wildcard $(I6E)/libAPC_common/*.c) $(I6E_I6C)/libaudio_common/audio_tables.c
I6E_CFLAGS_libAPC_LINUX := $(I6E_AUDIO) $(filter-out %/audio_fft.c,$(I6E_FFT)) $(I6E_APC) -I$(I6E)/libAPC_common -DAPC_API_2021
I6E_AED := $(addprefix $(I6E_I6C)/libAED_LINUX/aed_,agc.c ann.c detector.c enhancer.c ns.c tables.c) \
	$(wildcard $(I6E)/libSRC_LINUX/*.c) $(addprefix $(I6E_I6C)/libaudio_common/,audio_math.c audio_tables.c)
I6E_CFLAGS_libAED_LINUX := $(I6E_AUDIO) $(filter-out %/audio_fft.c,$(I6E_FFT)) $(I6E_AED) -I$(I6E_I6C)/libAED_LINUX \
	-I$(I6E)/libSRC_LINUX -fvisibility=hidden
I6E_CFLAGS_libmi_ive := -O3 -fvisibility=hidden
I6E_CFLAGS_libMD_LINUX := -O3
I6E_CFLAGS_libOD_LINUX := -O3
I6E_CFLAGS_libVG_LINUX := -O3
I6E_CFLAGS_libcam_os_wrapper := -funwind-tables -fstack-protector -Wno-sync-nand
I6E_CFLAGS_libcam_fs_wrapper := -funwind-tables -fstack-protector

i6e_uses = $(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l $(1) $(I6E_OWN:%=$(I6E)/%/*.[ch]))))))
I6E_CAMOS_USERS := $(filter-out libcam_os_wrapper,$(call i6e_uses,'CamOs[A-Z]'))
I6E_CAMFS_USERS := $(filter-out libcam_fs_wrapper,$(call i6e_uses,'CamFs[A-Z]'))
I6E_SYS_USERS := $(filter-out libmi_sys,$(call i6e_uses,'MI_SYS_[A-Z]\|mi_syscall.h'))
$(foreach l,$(I6E_SYS_USERS),$(eval I6E_DEPS_$(l) += libmi_sys))
$(foreach l,$(I6E_CAMFS_USERS),$(eval I6E_DEPS_$(l) += libcam_fs_wrapper))
$(foreach l,$(I6E_CAMOS_USERS),$(eval I6E_DEPS_$(l) += libcam_os_wrapper))
I6E_LIBS_libispalgo := -lm
I6E_LIBS_libmi_ive := -lm
I6E_LIBS_libMD_LINUX := -lm
I6E_LIBS_libOD_LINUX := -lm
I6E_DEPS_libOD_LINUX += libmi_ive
I6E_LIBS_libVG_LINUX := -lm
I6E_DEPS_libVG_LINUX += libmi_ive
I6E_LIBS_libSSL_LINUX := -lm
I6E_LIBS_libAEC_LINUX := -lm
I6E_LIBS_libBF_LINUX := -lm
I6E_LIBS_libAPC_LINUX := -lm
I6E_LIBS_libAED_LINUX := -lm

all: $(I6E_LIBS)

i6e_dir = $(if $(filter $(1),$(I6E_SAME)),$(I6E_I6C),$(I6E))/$(1)

define i6e_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(wildcard $(i6e_dir)/*.c $(i6e_dir)/*.h $(I6E)/include/*.h $(I6E)/libcam_*_wrapper/*.h $(I6E_INC)/*.h) $(I6E_DEPS_$(1):%=$(OUT)/%.so)
	@mkdir -p $(OUT)
	$(CC) -I$(i6e_dir) $(I6E_CFLAGS) -fmacro-prefix-map=$(i6e_dir)/= $(I6E_LDFLAGS) -Wl,-soname,$(1).so \
		$$(I6E_CFLAGS_$(1)) -o $$@ $(wildcard $(i6e_dir)/*.c) -L$(OUT) $(I6E_DEPS_$(1):lib%=-l%) $(I6E_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(I6E_LIBS),$(eval $(call i6e_lib,$(l))))
I6E_FFT_USERS := $(addprefix $(OUT)/,libAEC_LINUX.so libAED_LINUX.so libAPC_LINUX.so libBF_LINUX.so libSSL_LINUX.so)
$(OUT)/libSRC_LINUX.so $(I6E_FFT_USERS): $(I6E)/libaudio_common/audio_ic.c
$(OUT)/libSRC_LINUX.so $(I6E_FFT_USERS): $(wildcard $(I6E_I6C)/libaudio_common/*.h)
$(I6E_FFT_USERS): $(I6E_FFT)
$(OUT)/libAEC_LINUX.so: $(I6E_AEC) $(wildcard $(I6E_I6C)/libAEC_LINUX/*.h)
$(OUT)/libAED_LINUX.so: $(I6E_AED) $(wildcard $(I6E_I6C)/libAED_LINUX/*.h $(I6E)/libSRC_LINUX/*.h)
$(OUT)/libAPC_LINUX.so: $(I6E_APC) $(wildcard $(I6E)/libAPC_common/*.h)
$(OUT)/libBF_LINUX.so: $(I6E_BF) $(wildcard $(I6E_I6C)/libANR_LINUX/*.h $(I6E_I6C)/libBF_common/*.h)
