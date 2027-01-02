I2M_LIBS += libcam_os_wrapper
I2M_SRC_libcam_os_wrapper := $(CURDIR)/infinity6e/libcam_os_wrapper/cam_os_wrapper.c \
	$(CURDIR)/infinity6e/libcam_os_wrapper/cam_os_informal_idr.c
I2M_CFLAGS_libcam_os_wrapper := -DCAM_OS_API_2019 -DCAM_OS_API_2020 -DCAM_OS_LINUX_USER -D'CAM_OS_WRAPPER_VERSION="v1.0.21"' -Wno-sync-nand \
	-I$(CURDIR)/infinity6e/libcam_os_wrapper
I2M_LDLIBS_libcam_os_wrapper := -ldl -lpthread
