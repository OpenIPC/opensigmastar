# SIGMASTAR_BUGS: quiet A-law samples are decoded to 0, the loudest u-law samples are encoded as near silence
I2M_LIBS += libg711
I2M_SRC_libg711 := $(wildcard $(CURDIR)/infinity6c/libg711/*.c)
I2M_CFLAGS_libg711 := -DSIGMASTAR_BUGS
