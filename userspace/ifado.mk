IFADO := $(CURDIR)/ifado
IFADO_BASE := $(CURDIR)/infinity6c
IFADO_INC := $(CURDIR)/../include/ifado
IFADO_KERNEL := $(CURDIR)/../kernel/ifado

IFADO_LIBS := $(sort $(addprefix libmi_,common sys sensor vif isp scl rgn venc ai ao ive) \
	libcus3a libispalgo libcam_os_wrapper libcam_fs_wrapper)

IFADO_CFLAGS := -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mthumb -O2 -ffunction-sections -fdata-sections \
	-fPIC -DPIC -Wall -D_GNU_SOURCE -DCAM_OS_LINUX_USER -DMI_FD_TABLE_SIZE=46 -DMI_SYSCALL_CHECK_PID=TRUE
IFADO_LDFLAGS := -shared -Wl,--hash-style=gnu -Wl,--gc-sections

ifado_src = $(wildcard $(IFADO)/$(1)/*.c) \
	$(filter-out $(addprefix $(IFADO_BASE)/$(1)/,$(notdir $(wildcard $(IFADO)/$(1)/*.c))),$(wildcard $(IFADO_BASE)/$(1)/*.c))
ifado_uses = $(filter-out $(2),$(sort $(notdir $(patsubst %/,%,$(dir $(shell grep -l $(1) $(foreach l,$(IFADO_LIBS),$(call ifado_src,$(l)))))))))
ifado_needs = $(foreach l,$(1),$(eval IFADO_DEPS_$(l) += $(2)))

all: $(IFADO_LIBS)

$(call ifado_needs,$(filter-out libmi_sys libmi_common libcam_% libispalgo,$(IFADO_LIBS)),libmi_sys)
$(call ifado_needs,$(call ifado_uses,'MI_COMMON_\|mi_print.h\|mi_syscall.h',libmi_common),libmi_common)
$(call ifado_needs,$(call ifado_uses,'CamOs[A-Z]\|mi_syscall.h',libcam_os_wrapper),libcam_os_wrapper)

IFADO_CFLAGS_libcam_os_wrapper := -Wno-sync-nand -funwind-tables -fstack-protector -DSIGMASTAR_MODULE_VERSION=OpenIPC
IFADO_CFLAGS_libcam_fs_wrapper := -funwind-tables -fstack-protector -iquote $(IFADO_BASE)/libcam_os_wrapper \
	-DSIGMASTAR_MODULE_VERSION=OpenIPC
IFADO_CFLAGS_libispalgo := -O3 -DISPALGO_IFADO -I$(IFADO)/libcus3a -I$(IFADO_BASE)/libcus3a
IFADO_LIBS_libispalgo := -lm
IFADO_CFLAGS_libmi_ive := -fvisibility=hidden -DIVE_RETURN_OWNER
IFADO_LIBS_libmi_ive := -lm
IFADO_CFLAGS_libmi_isp := -I$(IFADO)/libcus3a -I$(IFADO_BASE)/libcus3a

define ifado_lib
$(1): $(OUT)/$(1).so
$(OUT)/$(1).so: $(call ifado_src,$(1)) $(IFADO_DEPS_$(1):%=$(OUT)/%.so) $(wildcard $(IFADO)/$(1)/*.h $(IFADO_BASE)/$(1)/*.h \
		$(IFADO)/include/*.h $(IFADO_BASE)/include/*.h $(IFADO_INC)/*.h $(IFADO_INC)/isp/*.h $(IFADO_INC)/isp/ifado/*.h)
	@mkdir -p $(OUT)
	$(CC) $(IFADO_CFLAGS) -I$(IFADO)/$(1) -I$(IFADO_BASE)/$(1) -I$(IFADO)/include -I$(IFADO_INC) -I$(IFADO_INC)/isp \
		-I$(IFADO_INC)/isp/ifado -I$(IFADO_BASE)/include -I$(IFADO_KERNEL)/interface/src/$(patsubst libmi_%,%,$(1)) \
		-fmacro-prefix-map=$(IFADO)/$(1)/= -fmacro-prefix-map=$(IFADO_BASE)/$(1)/= $(IFADO_LDFLAGS) \
		-Wl,-soname,$(1).so $(IFADO_CFLAGS_$(1)) -o $$@ $(call ifado_src,$(1)) -L$(OUT) $(IFADO_DEPS_$(1):lib%=-l%) \
		$(IFADO_LIBS_$(1))
.PHONY: $(1)
endef
$(foreach l,$(IFADO_LIBS),$(eval $(call ifado_lib,$(l))))

IFADO_TESTS := $(notdir $(basename $(wildcard $(IFADO)/test/*.c)))
IFADO_TEST_LIBS := $(filter-out libcam_fs_wrapper,$(IFADO_LIBS))

define ifado_test
$(OUT)/$(1): $(IFADO)/test/$(1).c $(IFADO_TEST_LIBS:%=$(OUT)/%.so)
	$(CC) $(IFADO_CFLAGS) -I$(IFADO_INC) -I$(IFADO_INC)/isp -I$(IFADO_INC)/isp/ifado -o $$@ $$< -L$(OUT) \
		$(IFADO_TEST_LIBS:lib%=-l%) -lm -lpthread
endef
$(foreach t,$(IFADO_TESTS),$(eval $(call ifado_test,$(t))))
tests: $(IFADO_TESTS:%=$(OUT)/%)
.PHONY: tests
