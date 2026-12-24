I6C := $(CURDIR)/infinity6c
I6C_KERNEL := $(CURDIR)/../kernel/infinity6c

I6C_LIBS := $(filter-out libaudio_common libSSL_common libBF_common,$(notdir $(wildcard $(I6C)/lib*)))
I6C_AUDIO_USERS := $(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l audio_common.h $(I6C_LIBS:%=$(I6C)/%/*.[ch]))))))
I6C_CFLAGS := -march=armv7-a+simd -mfpu=neon -O3 -ffunction-sections -fdata-sections -fPIC -DPIC -Wall \
	-I$(I6C)/include -I$(CURDIR)/../include/infinity6c
I6C_LDFLAGS := -shared -Wl,--hash-style=gnu

i6c_mod = $(patsubst libmi_%,%,$(1))

all: $(I6C_LIBS)

I6C_SYSCALL_USERS := $(filter-out libmi_sys libmi_common libcam_os_wrapper libcam_fs_wrapper libispalgo libfbc_decode libg711 libg726 $(I6C_AUDIO_USERS),$(I6C_LIBS))
$(foreach l,$(I6C_SYSCALL_USERS),$(eval I6C_LIBS_$(l) += -L$(OUT) -lmi_sys))
$(foreach l,$(I6C_SYSCALL_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libmi_sys.so))

I6C_PRINT_USERS := $(filter-out libmi_common,$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l mi_print.h $(I6C_LIBS:%=$(I6C)/%/*.c)))))))
$(foreach l,$(I6C_PRINT_USERS),$(eval I6C_LIBS_$(l) += -lmi_common))
$(foreach l,$(I6C_PRINT_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libmi_common.so))

I6C_CFLAGS_libcam_os_wrapper := -O2 -Wno-sync-nand -funwind-tables -fstack-protector -D_GNU_SOURCE -DCAM_OS_LINUX_USER \
	-DSIGMASTAR_MODULE_VERSION=OpenIPC
I6C_CFLAGS_libcam_fs_wrapper := -O2 -funwind-tables -fstack-protector -D_GNU_SOURCE -DCAM_OS_LINUX_USER \
	-iquote $(I6C)/libcam_os_wrapper -DSIGMASTAR_MODULE_VERSION=OpenIPC

I6C_CAMOS_USERS := $(filter-out libcam_os_wrapper,$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l 'CamOs[A-Z]' $(I6C_LIBS:%=$(I6C)/%/*.[ch])))))))
$(foreach l,$(I6C_CAMOS_USERS),$(eval I6C_LIBS_$(l) += -L$(OUT) -lcam_os_wrapper))
$(foreach l,$(I6C_CAMOS_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libcam_os_wrapper.so))

I6C_LIBS_libmi_ipu += -lcam_fs_wrapper
$(OUT)/libmi_ipu.so: $(OUT)/libcam_fs_wrapper.so
I6C_LIBS_libmi_vdf += -lmi_shadow
$(OUT)/libmi_vdf.so: $(OUT)/libmi_shadow.so
I6C_CFLAGS_libmi_ive := -fvisibility=hidden
I6C_LIBS_libmi_ive += -lm
I6C_LIBS_libOD_LINUX += -lm -lmi_ive
$(OUT)/libOD_LINUX.so: $(OUT)/libmi_ive.so
I6C_LIBS_libVG_LINUX += -lmi_ive
$(OUT)/libVG_LINUX.so: $(OUT)/libmi_ive.so
I6C_LIBS_libmi_vpe += -lmi_isp
$(OUT)/libmi_vpe.so: $(OUT)/libmi_isp.so
I6C_LIBS_libmi_sed += -lmi_vdf -lmi_ive -lmi_scl -lmi_venc -lmi_ipu -lpthread
$(OUT)/libmi_sed.so: $(foreach l,vdf ive scl venc ipu,$(OUT)/libmi_$(l).so)

$(foreach f,SSL BF,$(foreach n,2 4,$(eval I6C_CFLAGS_lib$(f)_$(n)MIC_LINUX += -D$(f)_MICS=$(n) \
	-I$(I6C)/lib$(f)_common $(wildcard $(I6C)/lib$(f)_common/*.c $(I6C)/lib$(f)_common/*.neon.s))))
$(foreach f,SSL BF,$(foreach n,2 4,$(eval $(OUT)/lib$(f)_$(n)MIC_LINUX.so: $(wildcard $(I6C)/lib$(f)_common/*))))
$(foreach n,2 4,$(eval I6C_CFLAGS_libBF_$(n)MIC_LINUX += -Wa,--noexecstack -I$(I6C)/libANR_LINUX $(I6C)/libANR_LINUX/nr_vector.c))
$(foreach n,2 4,$(eval $(OUT)/libBF_$(n)MIC_LINUX.so: $(wildcard $(I6C)/libANR_LINUX/nr_vector.*)))

$(foreach l,$(I6C_AUDIO_USERS),$(eval I6C_CFLAGS_$(l) += -I$(I6C)/libaudio_common $(wildcard $(I6C)/libaudio_common/*.c)))
$(foreach l,$(I6C_AUDIO_USERS),$(eval I6C_LIBS_$(l) += -Wl,--gc-sections -lm))
$(foreach l,$(I6C_AUDIO_USERS),$(eval $(OUT)/$(l).so: $(wildcard $(I6C)/libaudio_common/*)))

I6C_CFLAGS_libAPC_LINUX += -DAGC_SHORT_START -I$(I6C)/libANR_LINUX -I$(I6C)/libAGC_LINUX $(wildcard $(I6C)/libANR_LINUX/*.c $(I6C)/libAGC_LINUX/*.c)
$(OUT)/libAPC_LINUX.so: $(wildcard $(I6C)/libANR_LINUX/* $(I6C)/libAGC_LINUX/*)

define i6c_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(wildcard $(I6C)/$(1)/*.c) $(wildcard $(I6C)/$(1)/*.h) $(wildcard $(I6C)/include/*.h)
	@mkdir -p $(OUT)
	$(CC) $(I6C_CFLAGS) -I$(I6C)/$(1) -I$(I6C_KERNEL)/interface/src/$(call i6c_mod,$(1)) \
		-fmacro-prefix-map=$(I6C)/$(1)/= $(I6C_LDFLAGS) -Wl,-soname,$(1).so \
		$$(I6C_CFLAGS_$(1)) -o $$@ $(wildcard $(I6C)/$(1)/*.c) \
		$$(I6C_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(I6C_LIBS),$(eval $(call i6c_lib,$(l))))
