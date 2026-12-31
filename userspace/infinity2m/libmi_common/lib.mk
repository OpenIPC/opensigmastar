I2M_LIBS += libmi_common
I2M_SRC_libmi_common := $(CURDIR)/infinity6e/libmi_common/mi_os_posix.c \
	$(CURDIR)/infinity6e/libcam_os_wrapper/cam_os_wrapper.c \
	$(CURDIR)/infinity6e/libcam_os_wrapper/cam_os_informal_idr.c \
	$(CURDIR)/infinity6e/libcam_fs_wrapper/cam_fs_wrapper.c
I2M_CFLAGS_libmi_common := -DCAM_OS_API_2019 -DCAM_OS_API_2020 -DCAM_OS_LINUX_USER -DNO_MDRV_MSYS -Wno-sync-nand \
	-I$(CURDIR)/infinity6e/libmi_common -I$(CURDIR)/infinity6e/libcam_os_wrapper -I$(CURDIR)/infinity6e/libcam_fs_wrapper
