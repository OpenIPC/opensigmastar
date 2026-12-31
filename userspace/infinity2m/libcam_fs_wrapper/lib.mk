I2M_LIBS += libcam_fs_wrapper
I2M_SRC_libcam_fs_wrapper := $(CURDIR)/infinity6e/libcam_fs_wrapper/cam_fs_wrapper.c
I2M_CFLAGS_libcam_fs_wrapper := -DCAM_OS_API_2019 -DCAM_OS_API_2020 -DCAM_OS_LINUX_USER \
	-I$(CURDIR)/infinity6e/libcam_os_wrapper
