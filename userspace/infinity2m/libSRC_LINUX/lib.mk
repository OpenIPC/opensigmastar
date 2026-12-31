# SRC_CHECK_POINTS: IaaSrc_Run refuses more samples than its buffers hold
I2M_LIBS += libSRC_LINUX
I2M_SRC_libSRC_LINUX := $(wildcard $(CURDIR)/infinity6e/libSRC_LINUX/*.c) $(CURDIR)/infinity6e/libaudio_common/audio_ic.c
I2M_CFLAGS_libSRC_LINUX := -O3 -DSRC_CHECK_POINTS -DSRC_VERSION_DATE=0x0513 -DIC_VERSION=0xf0 -DIC_VERSION_SHOW -I$(CURDIR)/infinity6c/libaudio_common
I2M_LDLIBS_libSRC_LINUX := -lm
