I6B0 := $(CURDIR)/infinity6b0
I6B0_BASE := $(CURDIR)/infinity6e
I6B0_I6C := $(CURDIR)/infinity6c
I6B0_INC ?= $(CURDIR)/../include/infinity6b0
I6B0_REL := project_commit.a8e28a0 sdk_commit.d0df0a8

I6B0_SAME := libg711 libg726
I6B0_LIBS := $(I6B0_SAME) libAEC_LINUX libAED_LINUX libAPC_LINUX libBF_LINUX libSRC_LINUX libSSL_LINUX libVG_LINUX libcam_fs_wrapper libcam_os_wrapper libMD_LINUX libOD_LINUX libcus3a libispalgo \
	$(patsubst %,libmi_%,ai ao common disp divp gyro ipu iqserver isp ive ldc panel rgn sed sensor shadow sys vdf venc vif vpe)
I6B0_CFLAGS := -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb -O2 -ffunction-sections -fdata-sections -fPIC -DPIC \
	-fno-strict-aliasing -fno-stack-protector -fno-unwind-tables -Wall -Wno-pointer-sign -Wno-unused-variable \
	-Wno-unused-but-set-variable -D_GNU_SOURCE -DCAM_OS_LINUX_USER -DCAM_OS_API_2020 -I$(I6B0)/include -I$(I6B0_INC) \
	-I$(I6B0_BASE)/include -I$(I6B0_BASE)/libcam_os_wrapper \
	-I$(I6B0_BASE)/libcam_fs_wrapper
I6B0_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu

i6b0_ver = -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module $(1) version: $(I6B0_REL) build_time.20201022$(2)'
i6b0_mi_ver = $(call i6b0_ver,$(1),$(2)) -include $(I6B0_BASE)/include/mi_version.h

I6B0_CFLAGS_libcus3a := $(call i6b0_ver,misc_cus3a,150139)
I6B0_CFLAGS_libispalgo := $(call i6b0_ver,misc_ispalgo,150135) -Wno-unused-function -Wno-address
I6B0_CFLAGS_libmi_ai := $(call i6b0_mi_ver,mi_ai,150048) -Wno-array-bounds
I6B0_CFLAGS_libmi_ao := $(call i6b0_mi_ver,mi_ao,145954)
I6B0_CFLAGS_libmi_divp := $(call i6b0_mi_ver,mi_divp,150043)
I6B0_CFLAGS_libmi_iqserver := $(call i6b0_mi_ver,mi_iqserver,150010) -Wno-maybe-uninitialized
I6B0_CFLAGS_libmi_isp := $(call i6b0_mi_ver,mi_isp,150004)
I6B0_CFLAGS_libmi_rgn := $(call i6b0_mi_ver,mi_rgn,150040)
I6B0_CFLAGS_libmi_sensor := $(call i6b0_mi_ver,mi_sensor,145948)
I6B0_CFLAGS_libmi_shadow := $(call i6b0_mi_ver,mi_shadow,150003)
I6B0_CFLAGS_libmi_sys := $(call i6b0_mi_ver,mi_sys,150026) -Wno-stringop-truncation
I6B0_CFLAGS_libmi_venc := $(call i6b0_mi_ver,mi_venc,150056)
I6B0_CFLAGS_libmi_vif := $(call i6b0_mi_ver,mi_vif,150036)
I6B0_CFLAGS_libmi_vpe := $(call i6b0_mi_ver,mi_vpe,150000)
I6B0_CFLAGS_libmi_common := $(call i6b0_mi_ver,mi_common,145950)
I6B0_CFLAGS_libmi_disp := $(call i6b0_mi_ver,mi_disp,150032)
I6B0_CFLAGS_libmi_gyro := $(call i6b0_mi_ver,mi_gyro,150008)
I6B0_CFLAGS_libmi_panel := $(call i6b0_mi_ver,mi_panel,150059)
I6B0_CFLAGS_libmi_ipu := -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module version: project_commit.d5ad0f4 sdk_commit.d5ad0f4 build_time.20191219143353' -Wno-unused-function
I6B0_CFLAGS_libmi_ldc := -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module version: project_commit.1d72ea1 sdk_commit.1d72ea1 build_time.20190531001201'
I6B0_AUDIO := -O3 -DIC_VERSION=0xf2 -I$(I6B0_I6C)/libaudio_common $(I6B0_BASE)/libaudio_common/audio_ic.c
I6B0_FFT := $(I6B0_BASE)/libaudio_common/audio_fft.c $(addprefix $(I6B0_I6C)/libaudio_common/,NE10_fft.c NE10_rfft_float32.neonintrinsic.c)
I6B0_CFLAGS_libSRC_LINUX := $(I6B0_AUDIO) -DSRC_VERSION_DATE=0x1205
I6B0_AEC := $(I6B0_I6C)/libAEC_LINUX/aec_tables.c $(addprefix $(I6B0_I6C)/libaudio_common/,audio_math.c audio_noise.c audio_tables.c)
I6B0_BF := $(wildcard $(I6B0_BASE)/libBF_LINUX/*.s) $(wildcard $(I6B0_I6C)/libBF_common/NE10_*.neon.s) $(I6B0_I6C)/libANR_LINUX/nr_vector.c $(I6B0_I6C)/libaudio_common/audio_math.c
I6B0_CFLAGS_libBF_LINUX := $(I6B0_AUDIO) $(filter-out %/audio_fft.c,$(I6B0_FFT)) $(I6B0_BF) -Wa,--noexecstack -I$(I6B0_I6C)/libANR_LINUX -I$(I6B0_I6C)/libBF_common -DBF_VERSION_DATE=0x1205
I6B0_CFLAGS_libAEC_LINUX := $(I6B0_AUDIO) $(I6B0_FFT) $(I6B0_AEC) -DAEC_VERSION_DATE=0x1205
I6B0_APC := $(wildcard $(I6B0_BASE)/libAPC_common/*.c) $(I6B0_I6C)/libaudio_common/audio_tables.c
I6B0_CFLAGS_libAPC_LINUX := $(I6B0_AUDIO) $(filter-out %/audio_fft.c,$(I6B0_FFT)) $(I6B0_APC) -I$(I6B0_BASE)/libAPC_common
I6B0_AED := $(addprefix $(I6B0_I6C)/libAED_LINUX/aed_,ann.c detector.c tables.c) $(wildcard $(I6B0_BASE)/libSRC_LINUX/*.c) \
	$(wildcard $(I6B0)/libAPC_LINUX/*.c) $(I6B0_APC)
I6B0_CFLAGS_libAED_LINUX := $(I6B0_AUDIO) $(filter-out %/audio_fft.c,$(I6B0_FFT)) $(I6B0_AED) -I$(I6B0_I6C)/libAED_LINUX \
	-I$(I6B0_BASE)/libSRC_LINUX -I$(I6B0)/libAPC_LINUX -I$(I6B0_BASE)/libAPC_common -DAED_API_2019 -DAED_VERSION_YEAR=0x2019 \
	-DAED_VERSION_DATE=0x1205 -DAPC_POINTS=256 -DAGC_RATIO -DSRC_VERSION_DATE=0x1205 -Wl,-Bsymbolic-functions
I6B0_CFLAGS_libSSL_LINUX := $(I6B0_AUDIO) $(I6B0_FFT) -DSSL_VERSION_DATE=0x1205
I6B0_CFLAGS_libmi_ive := -O3 -fvisibility=hidden -DMVE_API_2020
I6B0_CFLAGS_libMD_LINUX := -O3 -DMD_LIGHT_SWITCH
I6B0_CFLAGS_libOD_LINUX := -O3 -DIC_VERSION=0xf2 -DOD_VERSION=20200730 -DMVE_API_2020
I6B0_CFLAGS_libVG_LINUX := -O3 -DIC_VERSION=0xf2 -DVG_VERSION=20200330 -DVG_BUILD=20201564 -DMVE_API_2020
I6B0_CFLAGS_libmi_sed := -Wno-unused-function
I6B0_CFLAGS_libcam_fs_wrapper := -funwind-tables -fstack-protector
I6B0_CFLAGS_libcam_os_wrapper := -funwind-tables -fstack-protector -Wno-sync-nand

I6B0_WITHOUT_libmi_iqserver := iqserver_uart_func.c
I6B0_WITHOUT_libAPC_LINUX := $(notdir $(wildcard $(I6B0_BASE)/libAPC_LINUX/*.c))
I6B0_WITHOUT_libispalgo := drv_cam_autofocus.c hal_cam_autofocus.c
i6b0_src = $(wildcard $(I6B0)/$(1)/*.c) $(filter-out $(addprefix $(I6B0_BASE)/$(1)/,$(notdir \
	$(wildcard $(I6B0)/$(1)/*.c)) $(I6B0_WITHOUT_$(1))),$(wildcard $(I6B0_BASE)/$(1)/*.c)) \
	$(if $(filter $(1),$(I6B0_SAME)),$(wildcard $(I6B0_I6C)/$(1)/*.c))
i6b0_hdr = $(foreach d,$(if $(filter $(1),$(I6B0_SAME)),$(I6B0_I6C)/$(1)) $(I6B0)/$(1) $(I6B0_BASE)/$(1) $(I6B0)/include $(I6B0_BASE)/include \
	$(I6B0_BASE)/libcam_*_wrapper $(I6B0_INC),$(wildcard $(d)/*.h))

i6b0_uses = $(foreach l,$(I6B0_LIBS),$(if $(shell grep -l $(1) $(call i6b0_src,$(l)) $(I6B0)/$(l)/*.h \
	$(I6B0_BASE)/$(l)/*.h 2>/dev/null),$(l)))
I6B0_CAMOS_USERS := $(filter-out libcam_os_wrapper,$(call i6b0_uses,'CamOs[A-Z]'))
I6B0_CAMFS_USERS := $(filter-out libcam_fs_wrapper,$(call i6b0_uses,'CamFs[A-Z]'))
I6B0_SYS_USERS := $(filter-out libmi_sys,$(call i6b0_uses,'MI_SYS_[A-Z]\|mi_syscall.h'))
$(foreach l,$(I6B0_SYS_USERS),$(eval I6B0_DEPS_$(l) += libmi_sys))
$(foreach l,$(I6B0_CAMFS_USERS),$(eval I6B0_DEPS_$(l) += libcam_fs_wrapper))
$(foreach l,$(I6B0_CAMOS_USERS),$(eval I6B0_DEPS_$(l) += libcam_os_wrapper))
I6B0_LIBS_libispalgo := -lm
I6B0_LIBS_libmi_ive := -lm
I6B0_LIBS_libMD_LINUX := -lm
I6B0_LIBS_libOD_LINUX := -lm
I6B0_DEPS_libOD_LINUX += libmi_ive
I6B0_LIBS_libVG_LINUX := -lm
I6B0_DEPS_libVG_LINUX += libmi_ive
I6B0_LIBS_libSSL_LINUX := -lm
I6B0_LIBS_libAEC_LINUX := -lm
I6B0_LIBS_libBF_LINUX := -lm
I6B0_LIBS_libAPC_LINUX := -lm
I6B0_LIBS_libAED_LINUX := -lm

all: $(I6B0_LIBS)

define i6b0_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(call i6b0_src,$(1)) $(call i6b0_hdr,$(1)) $(I6B0_DEPS_$(1):%=$(OUT)/%.so)
	@mkdir -p $(OUT)
	$(CC) -I$(I6B0)/$(1) $(I6B0_CFLAGS) -I$(I6B0_BASE)/$(1) $(if $(filter $(1),$(I6B0_SAME)),-I$(I6B0_I6C)/$(1)) -fmacro-prefix-map=$(I6B0)/$(1)/= \
		-fmacro-prefix-map=$(I6B0_BASE)/$(1)/= $(I6B0_LDFLAGS) -Wl,-soname,$(1).so $$(I6B0_CFLAGS_$(1)) -o $$@ \
		$(call i6b0_src,$(1)) -L$(OUT) $(I6B0_DEPS_$(1):lib%=-l%) $(I6B0_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(I6B0_LIBS),$(eval $(call i6b0_lib,$(l))))
I6B0_FFT_USERS := $(addprefix $(OUT)/,libAEC_LINUX.so libAED_LINUX.so libAPC_LINUX.so libBF_LINUX.so libSSL_LINUX.so)
$(OUT)/libSRC_LINUX.so $(I6B0_FFT_USERS): $(I6B0_BASE)/libaudio_common/audio_ic.c
$(OUT)/libSRC_LINUX.so $(I6B0_FFT_USERS): $(wildcard $(I6B0_I6C)/libaudio_common/*.h)
$(I6B0_FFT_USERS): $(I6B0_FFT)
$(OUT)/libAEC_LINUX.so: $(I6B0_AEC) $(wildcard $(I6B0_I6C)/libAEC_LINUX/*.h)
$(OUT)/libAED_LINUX.so: $(I6B0_AED) $(wildcard $(I6B0_I6C)/libAED_LINUX/*.h $(I6B0_BASE)/libSRC_LINUX/*.h $(I6B0)/libAPC_LINUX/*.h $(I6B0_BASE)/libAPC_common/*.h)
$(OUT)/libAPC_LINUX.so: $(I6B0_APC) $(wildcard $(I6B0_BASE)/libAPC_common/*.h)
$(OUT)/libBF_LINUX.so: $(I6B0_BF) $(wildcard $(I6B0_I6C)/libANR_LINUX/*.h $(I6B0_I6C)/libBF_common/*.h)
