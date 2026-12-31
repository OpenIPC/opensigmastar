# infinity2m (SSD201, SSD202D, SSR621Q): the libraries from source.
#
# Each library has a directory infinity2m/<lib>/ with a lib.mk:
#   I2M_LIBS += <lib>
#   I2M_SRC_<lib> := ...     sources, default: infinity2m/<lib>/*.c
#   I2M_CFLAGS_<lib> := ...  more compiler flags
#   I2M_LDLIBS_<lib> := ...  system libraries, such as -lm
#   I2M_NEEDS_<lib> := ...   our libraries it is linked with; most need none, as
#                            the application links the ones they call
I2M := $(CURDIR)/infinity2m
I2M_INC := $(CURDIR)/../include/infinity2m
I2M_OPT ?= -O2

AR := $(CROSS_COMPILE)ar

I2M_CFLAGS := -march=armv7-a+simd -mfpu=neon -mfloat-abi=hard -mthumb $(I2M_OPT) -ffunction-sections -fdata-sections \
	-fPIC -fno-strict-aliasing -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -D_GNU_SOURCE \
	-Wall -Wno-pointer-sign -Wno-unused-variable -Wno-unused-but-set-variable
I2M_INCLUDES := -I$(I2M)/include -I$(I2M_INC)
I2M_LDFLAGS := -shared -static-libgcc -Wl,--exclude-libs,libgcc.a:libgcc_eh.a -Wl,--hash-style=gnu

# $(call i2m_ver,<date and time of the SDK's library>)
i2m_ver = -D'SIGMASTAR_MODULE_VERSION=Sigmastar Module version: project_commit.e39ce17 sdk_commit.e39ce17 build_time.$(1)'

I2M_LIBS :=
include $(sort $(wildcard $(I2M)/*/lib.mk))

I2M_SO := $(I2M_LIBS:%=$(OUT)/%.so)
I2M_A := $(I2M_LIBS:%=$(OUT)/%.a)

all: $(I2M_SO) $(I2M_A)

define i2m_obj
$(OUT)/obj/$(1)/$(basename $(notdir $(2))).o: $(2) $(wildcard $(I2M)/$(1)/lib.mk) $(CURDIR)/infinity2m.mk
	@mkdir -p $$(@D)
	$(CC) -I$(I2M)/$(1) $(I2M_INCLUDES) $(I2M_CFLAGS) -fmacro-prefix-map=$(dir $(2))= -MMD -MP \
		$$(I2M_CFLAGS_$(1)) -c -o $$@ $$<
endef

define i2m_lib
I2M_SRC_$(1) ?= $(wildcard $(I2M)/$(1)/*.c)
I2M_OBJ_$(1) = $$(patsubst %,$(OUT)/obj/$(1)/%.o,$$(basename $$(notdir $$(I2M_SRC_$(1)))))
endef
$(foreach l,$(I2M_LIBS),$(eval $(call i2m_lib,$(l))))
$(foreach l,$(I2M_LIBS),$(foreach s,$(I2M_SRC_$(l)),$(eval $(call i2m_obj,$(l),$(s)))))

define i2m_link
$(1): $(OUT)/$(1).so $(OUT)/$(1).a
$(OUT)/$(1).so: $(I2M_OBJ_$(1)) $(I2M_NEEDS_$(1):%=$(OUT)/%.so)
	$(CC) $(I2M_LDFLAGS) -Wl,-soname,$(1).so -o $$@ $(I2M_OBJ_$(1)) -L$(OUT) $(I2M_NEEDS_$(1):lib%=-l%) $(I2M_LDLIBS_$(1))
$(OUT)/$(1).a: $(I2M_OBJ_$(1))
	rm -f $$@
	$(AR) rcs $$@ $$^
.PHONY: $(1)
endef
$(foreach l,$(I2M_LIBS),$(eval $(call i2m_link,$(l))))

-include $(foreach l,$(I2M_LIBS),$(I2M_OBJ_$(l):.o=.d))
