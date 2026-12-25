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
#include <linux/moduleparam.h>
#include <linux/types.h>

/*
 * Every decoder channel created, started, stopped and destroyed, and each of
 * its buffers' allocation and release, prints a [WRN] line whatever
 * debug_level says: they follow a print level of the module's own, which
 * _MI_VDEC_CreateDevice sets to 1 each time an application opens the decoder.
 * On a recorder that decodes single pictures they push everything else out of
 * the system log. 0 leaves them out; the module's errors do not follow it.
 * Read at the application's next start; for one that runs, with 0 for printk:
 *   echo setprint 0 1 > /proc/mi_modules/mi_vdec/mi_vdec0
 */
static unsigned int print_level;
module_param(print_level, uint, 0644);
MODULE_PARM_DESC(print_level, "print each decoder channel's life: 0 no (default), 1 yes");

/* The vendor object's debug settings, made global at build time
 * (kernel/infinity2m.kbuild): u32 [1] is where it prints (0 printk), [2] the
 * print level. */
extern u32 _stVdecDbgInfo[];

/*
 * The vendor object's call to mi_sys_Read_Uuid() is renamed to this one at
 * build time (kernel/infinity2m.kbuild). _MI_VDEC_CreateDevice is its only
 * caller and uses the UUID for one thing: 4 channels when it is set, 32 when
 * it reads zero. Every SSR621Q has it set, which left a 16-channel NVR chip
 * with 4 decoders; the vendor's own 16-channel NVR mi_vdec.ko has 32 fixed.
 * The caller passes a zeroed u64 and reads it back as the UUID. It has just
 * set the print level (above), so that is put right here too.
 */
int open_mi_vdec_read_uuid(u64 *uuid);
int open_mi_vdec_read_uuid(u64 *uuid)
{
	if (uuid)
		*uuid = 0;
	_stVdecDbgInfo[2] = print_level;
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
