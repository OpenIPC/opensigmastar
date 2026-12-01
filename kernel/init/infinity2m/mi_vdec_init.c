/*
 * mi_vdec: the i2m NVR SDK's mi_vdec.ko (2020-03), relinked for this kernel.
 * The code is SigmaStar's, unchanged (kernel/obj/infinity2m/mi_vdec.o, made by
 * scripts/ko2obj.sh); this only calls its entry points. Its exports and
 * module parameters come with it. The licence is the vendor module's own.
 * Its decoder firmware paths and a debug command are rewritten
 * (scripts/restring.py, kernel/obj/infinity2m/restring.txt): it loads
 * /lib/firmware/chagall-{normal,latency}.bin, not /config/vdec_fw/.
 */
#include <linux/module.h>
#include <linux/types.h>

/*
 * The vendor object's call to mi_sys_Read_Uuid() is renamed to this one at
 * build time (kernel/infinity2m.kbuild). _MI_VDEC_CreateDevice is its only
 * caller and uses the UUID for one thing: 4 channels when it is set, 32 when
 * it reads zero. Every SSR621Q has it set, which left a 16-channel NVR chip
 * with 4 decoders; the vendor's own 16-channel NVR mi_vdec.ko has 32 fixed.
 * The caller passes a zeroed u64 and reads it back as the UUID.
 */
int open_mi_vdec_read_uuid(u64 *uuid);
int open_mi_vdec_read_uuid(u64 *uuid)
{
	if (uuid)
		*uuid = 0;
	return 0;
}

extern int _i2m_mi_vdec_init(void);
extern void _i2m_mi_vdec_exit(void);

static int __init mi_vdec_mod_init(void)
{
	return _i2m_mi_vdec_init();
}

static void __exit mi_vdec_mod_exit(void)
{
	_i2m_mi_vdec_exit();
}

module_init(mi_vdec_mod_init);
module_exit(mi_vdec_mod_exit);
MODULE_LICENSE("Proprietary");
