M6 := $(CURDIR)/mercury6
M6_REL := project_commit.4314ad5 sdk_commit.0912413

M6_LIBS := $(notdir $(wildcard $(M6)/lib*))
M6_CFLAGS := -march=armv7-a+simd -mfpu=neon -O3 -ffunction-sections -fdata-sections -fPIC -DPIC \
	-fno-stack-protector -fno-unwind-tables -Wall -Wno-unused-variable -I$(CURDIR)/../include/mercury6
M6_LDFLAGS := -shared -Wl,--hash-style=gnu

m6_ver = -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module $(1) version: $(M6_REL) build_time.$(2)'

M6_CFLAGS_libcus3a := $(call m6_ver,mi_cus3a,20211116181439)
M6_CFLAGS_libispalgo := -fno-asynchronous-unwind-tables -fgnu89-inline $(call m6_ver,mi_ispalgo,20211116181550)
M6_CFLAGS_libmi_ai := -Wl,--gc-sections -DEXTRA_MODULE_NAME=ai $(call m6_ver,mi_ai,20211116181554)
M6_CFLAGS_libmi_ao := -Wl,--gc-sections -DEXTRA_MODULE_NAME=ao $(call m6_ver,mi_ao,20211116181452)
M6_CFLAGS_libmi_common := $(call m6_ver,mi_common,20211116181448)
M6_CFLAGS_libmi_divp := -O0
M6_CFLAGS_libmi_iqserver := $(call m6_ver,mi_iqserver,20211116181504)
M6_CFLAGS_libmi_isp := $(call m6_ver,mi_isp,20211116181511)
M6_CFLAGS_libmi_ldc := $(call m6_ver,mi_ldc,20211116181520)
M6_CFLAGS_libmi_rgn := $(call m6_ver,mi_rgn,20211116181541)
M6_CFLAGS_libmi_scl := $(call m6_ver,mi_scl,20211116181612)
M6_CFLAGS_libmi_sed := -I$(M6)/libcam_os_wrapper $(call m6_ver,mi_sed,20211116181522)
M6_CFLAGS_libmi_sensor := $(call m6_ver,mi_sensor,20211116181447)
M6_CFLAGS_libmi_shadow := $(call m6_ver,mi_shadow,20211116181504)
M6_CFLAGS_libmi_sys := $(call m6_ver,mi_sys,20211116181613)
M6_CFLAGS_libmi_vdf := -I$(M6)/libcam_os_wrapper $(call m6_ver,mi_vdf,20211116181458)
M6_CFLAGS_libmi_venc := -Wl,--gc-sections -DEXTRA_MODULE_NAME=venc $(call m6_ver,mi_venc,20211116181612)
M6_CFLAGS_libmi_vif := $(call m6_ver,mi_vif,20211116181538)
M6_CFLAGS_libmi_vpe := -O0

M6_CAMOS_CFLAGS := -O2 -funwind-tables -fstack-protector -DCAM_OS_LINUX_USER
M6_CAMOS_LIBS := -Wl,--no-as-needed -l:libdl.so.2 -l:libpthread.so.0
M6_CFLAGS_libcam_os_wrapper := $(M6_CAMOS_CFLAGS) -Wno-sync-nand \
	-D'SIGMASTAR_MODULE_VERSION=Sigmastar Module version: kernel_commit.ec6ea55 build_time.20201214193424'
M6_LIBS_libcam_os_wrapper := $(M6_CAMOS_LIBS)
M6_CFLAGS_libcam_fs_wrapper := $(M6_CAMOS_CFLAGS) -I$(M6)/libcam_os_wrapper
M6_LIBS_libcam_fs_wrapper := $(M6_CAMOS_LIBS)

all: $(M6_LIBS)

M6_CAMOS_USERS := libcus3a libispalgo libmi_ai libmi_ao libmi_hdmi libmi_ipu libmi_jpd libmi_rgn libmi_sed \
	libmi_shadow libmi_vdf libmi_venc
$(foreach l,$(M6_CAMOS_USERS),$(eval M6_LIBS_$(l) += -L$(OUT) -lcam_os_wrapper))
$(foreach l,$(M6_CAMOS_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libcam_os_wrapper.so))
M6_LIBS_libispalgo += -lm

M6_SYSFD_USERS := $(filter-out libmi_sys,$(notdir $(patsubst %/,%,$(dir $(wildcard $(M6)/libmi_*/mi_syscall.h)))))
$(foreach l,$(M6_SYSFD_USERS),$(eval M6_LIBS_$(l) += -L$(OUT) -lmi_sys))
$(foreach l,$(M6_SYSFD_USERS),$(eval $(OUT)/$(l).so: $(OUT)/libmi_sys.so))

$(OUT)/libmi_ai.so $(OUT)/libmi_ao.so: $(M6)/include/mi_aio_rwlock.h

define m6_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(wildcard $(M6)/$(1)/*.c) $(wildcard $(M6)/$(1)/*.h)
	@mkdir -p $(OUT)
	$(CC) $(M6_CFLAGS) -I$(M6)/$(1) -fmacro-prefix-map=$(M6)/$(1)/= $$(M6_CFLAGS_$(1)) $(M6_LDFLAGS) -o $$@ $(wildcard $(M6)/$(1)/*.c) $$(M6_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(M6_LIBS),$(eval $(call m6_lib,$(l))))
