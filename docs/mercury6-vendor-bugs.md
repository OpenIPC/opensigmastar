# Mercury6: SigmaStar bugs found

Bugs found in SigmaStar's Mercury6 modules and libraries while rebuilding them
from source. Severity 1-3 (crash, hang, memory corruption, wrong data in normal
use, crashes and leaks on error paths) were fixed or reviewed; 4-6 (rare error
paths, debug output, cosmetic, dead code) are listed and still open. Status:

- fixed: fixed in this repository
- skipped: checked and found unreachable, intended, or without effect
- deferred: real, but the fix needs a design decision (reason given)
- open: not fixed (severity 4-6)

Totals, all tables: deferred 8, fixed 433, open 389, skipped 31, not a bug 2

Locations name the file as rebuilt (`mhal/` is `kernel/mercury6/mhal/chip_common/`).

## mi_isp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_isp/mi_isp_impl.c` | `MI_ISP_IMPL_SetIQApiData`/`GetIQApiData` copy_from_user/copy_to_user `u32DataLen` bytes (user-controlled, never checked) into the fixed 0x14000-byte `pvirIQApiData` buffer (also 5085, 5094); effect: kernel heap overflow / over-read from a user ioctl | crash | error path |
| 2 | fixed | `mi_isp/mi_isp_impl.c` | `MI_ISP_IMPL_DestroyChannel` jumps to EXIT on "still bind" / "Please Stop Channel First" but EXIT frees the channel struct and NULLs the slot anyway, leaving the MHal ISP instances and bindings alive; effect: use-after-free of the channel from the ISR/task callbacks after a refused destroy | crash | error path |
| 2 | fixed | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_ResetDevPass` (and `_MI_ISP_IMPL_DebugResetDev` at 3725) pass the array `pstChnRes->pIspCtx` (void*[32]) to `MHalVpeIspInputClose` instead of a context, and the `!= NULL` test on the array is always true; effect: MHal reads `ctx->uIspCh` from the pointer array and closes a garbage camera channel | crash | error path |
| 2 | fixed | `mi_isp/mi_isp_impl.c` | `MI_ISP_IMPL_LoadPortZoomTable` unmaps/frees the zoom table on the map/copy failure paths but leaves `pVirZoomTable` and `phyZoomTableAddr` set; effect: the next LoadPortZoomTable unmaps and frees the same buffer again (double free) | crash | error path |
| 3 | fixed | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_GetInputMode` and `_MI_ISP_IMPL_GetTranPixelToBit` (1317) test `> E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE`, excluding the first Bayer format (8bpp RG); effect: frame-mode input in 8bpp RG Bayer is rejected / given the wrong bit width | wrong data | normal use |
| 3 | fixed | `mi_isp/mi_isp_impl.c` | `MI_ISP_IMPL_CallBackTaskRegister` calls `CamOsSpinInit` on the callback list lock only when the list is already non-empty; effect: re-initialises a spinlock the ISR may be holding while a second callback is registered | crash | normal use |
| 4 | open | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_DumpTaskFile` accepts `strlen(argv[3]) <= 32` and strcpys into the 32-byte `s8DumpFilePath`; effect: one-byte overflow of the NUL terminator | crash | debug proc only |
| 4 | open | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_DebugSet3DNROnOff` reads `argv[1]` and `argv[2]` without checking `argc` (mi_sys only enforces a maximum); effect: uninitialised `pu8Argv[]` entries are dereferenced when the command is given without arguments | crash | debug proc only |
| 4 | open | `mi_isp/mi_isp_impl.c` | `MI_ISP_IMPL_StartPortZoom` dereferences `pstZoomAttr` in its DBG_ENTER before the NULL check; effect: NULL dereference when API logging is enabled and a kernel caller passes NULL | crash | debug proc only |
| 5 | open | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_WriteInTaskFile` uses plane 0's `u32BufSize` (and stride/height) for every plane of a multiplane input; effect: dumped planes have the wrong size | wrong data | debug proc only |
| 5 | open | `mi_isp/mi_isp_impl.c` | `_MI_ISP_IMPL_TransSysInputTaskToCommonBufferInfo` returns the bare value 3 (`E_MI_ERR_ILLEGAL_PARAM`) on failure; effect: non-module error code | wrong data | error path |
| 6 | open | `mi_isp/mi_isp_impl.c` | Wrong log arguments in mi_isp: SetInputPortCrop "crop(%d,%d,%d)" gets four values; "port %d no support" lacks the port (4675, 4743, 4787, 4859); "Subid %d" gets two values (4202, 4218); StopChannel warning (4630) and the port-2 warning (1659) pass extra args; "zoom switch sensor, input bind moduleid %d" has no argument (2520); "get isp irq num fail" prints `devId` before it is assigned (3993); TransPixelFormatToMhal continues after the BayerId failure and logs 2-3 errors (993) | cosmetic | error path |

## mi_ldc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ldc/mi_ldc_eptz.c` | `MI_LDC_EPTZ_GetBin` never checks the `CamOsMemCalloc` result for `pstTmpCfgs`; effect: NULL dereference on allocation failure | crash | error path |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_DequeueInputTask` only logs when the channel is not found and then calls `_MI_LDC_IMPL_DebugPutInputTask(pstChnInfo, FALSE)` with NULL (the RLOCK macro just skips on NULL); effect: NULL dereference of `pstChnInfo->stDebug` when a channel is destroyed with tasks in flight | crash | error path |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_CreateDeviceWrap` memsets the `CamOsMemAlloc` result without a NULL check, and every failure path (sys/MHal register, task cache create) returns the untouched `s32Ret` = MI_SUCCESS; effect: NULL dereference on OOM, and callers believe a failed device was created | crash | error path |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_CheckInputTaskStatus` (and `CheckOutputTaskStatus` at 1969) print "NO ISR for more than 2 seconds!!!, force drop input task" in the no-CMDQ path but still return RUNING; effect: a lost LDC interrupt stalls the channel forever despite the recovery message | hang | error path |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `LDC_ALLOC_AND_COPY` (used for "config_buf" in `_MI_LDC_IMPL_SetChnAttr`, 2545) adds `ext` to `size` before the copy and NUL write, so it copies size+1 bytes from the source and writes the terminator at index size+1 (2445), one byte past the allocation; effect: 1-byte source over-read and 1-byte heap/MMA overflow on every config set | wrong data | normal use |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_SetChnAttr` DISPMAP mode allocates "dispmap_x" into `stDispMapInfo_X` and "dispmap_y" into `stDispMapInfo_Y`, which share one union slot (mi_ldc_impl_datatype.h:96); effect: the X map buffer descriptor is overwritten and leaks, and only the Y map is kept | leak | normal use |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_EnqueueInputTask` drops a frame (no output buffer, channel stopped, output size changed, kick failed) without giving back the view set reference taken in `OnPreProcessInputTask` or the two task info objects; effect: the old view set is never freed and `MI_LDC_SetViewConfig` answers busy from then on | leak, hang | normal use |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_UpdateViewRes` stops the kernel for a bin with view number >= 100, looks only at its low byte and never checks the block count against the bin size | crash | bad configuration |
| 2 | fixed | `mi_ldc/mi_ldc_impl.c` | `Init_Alpha_Map` places its 40 pixel ramp at (width - 40) / 2 without a check; effect: an overlap below 40 pixels writes far outside the map | memory corruption | bad configuration |
| 2 | fixed | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_TryParseEptzWithDebugBin` walks the container by the sizes stored in it before it checks them | out-of-bounds read | bad configuration |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | the channel number is compared with `>` 16; effect: channel 16 of 16 can be created | wrong data | bad argument |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_UpdateViewRes` counts the views over the entries of an update, not over the set; effect: updating one view of a multi-view channel leaks the others when the set is replaced | leak | runtime ePTZ |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c, mi_ldc_eptz.c` | bins are generated without a lock; effect: a configuration call and the DIS path of the work thread share one work buffer | memory corruption | gyro mode |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_UpdateViewRes` puts an update of single views into the empty second view set instead of the running one; effect: the update is not used, or the other views disappear | wrong data | runtime ePTZ |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_UpdateViewRes` with `bWorkRes` frees a view bin that queued frames may still read; effect: one of those frames can be dewarped with a wrong table | wrong data | runtime ePTZ |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | the `setbin` debug command puts its single view into the other view set (`_MI_LDC_IMPL_UpdateViewRes` without `bWorkRes`); effect: the other views of a multi-view channel disappear | wrong data | debug proc only |
| 4 | fixed | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_TryParseEptzWithNormalCfg` treats a config size of 0 as success: `goto failed` with `s32Ret == 0` frees the param and returns `MI_SUCCESS` without setting the view config; effect: the channel is reported configured with no EPTZ parameters | wrong data | error path |
| 5 | fixed | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_TryParseEptzWithNormalCfg` returns directly when the second allocation fails, leaking `pstEptzChnAttr` and skipping the exit print; effect: leak on allocation failure | leak | error path |
| 5 | not a bug (the parser frees the tree itself and never sets the handle) | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_TryParseEptzWithJson` never releases `cjson_handle` on failure; effect: cJSON tree leaks when parsing fails | leak | error path |
| 5 | open | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_LibBinCheck` logs an output x/y mismatch at error level but returns success; effect: a bin for the wrong output region is accepted | wrong data | error path |
| 5 | open | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_Process` tests the ignore-blk mask with `u8ViewId` instead of the block index `index`, and `LDC_IGNORE_MATCH` (1166) builds the bit with an int `1 << (id % 56)`; effect: "ignore blk" skips whole views, and bits 32..55 of either mask never match (UB shift) | wrong data | debug proc only |
| 5 | open | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_DebugGetInputTask` (loopbuf) never sets `stDebug.phyAddr[0]`/`pVirAddr[0]` from the allocated `stBufInfo`, and derives plane 1 from them; effect: the looped input frame points at physical address 0 | wrong data | debug proc only |
| 6 | open | `mi_ldc/mi_ldc_eptz.c` | EPTZ debug dump prints `rotate_min` twice (122) and `map_width_tile` twice (132), and the `r_inside`/`theta` lines (107, 108) lack `\n`; GenViewBin "header : Magic..." (1147) passes 2 args for 5 specifiers; GetBin prints the 64-bit `phyAddr` with `%lx` (1286) | cosmetic | debug proc only |
| 6 | fixed | `mi_ldc/mi_ldc_eptz.c` | `_MI_LDC_EPTZ_ViewIsDiff` tests "both calibration pointers set" with a bitwise AND of the two addresses; effect: two valid pointers whose AND is 0 force a needless EPTZ re-init | cosmetic | normal use |
| 6 | fixed | `mi_ldc/mi_ldc_eptz.c` | `MI_LDC_EPTZ_PutBin` reads `*ppstCfg` before checking `ppstCfg` for NULL; effect: no caller passes NULL | crash | dead code |
| 6 | open | `mi_ldc/mi_ldc_impl.c` | Wrong log arguments in mi_ldc_impl: MemFree prints the 32-bit `pVirAddr` with `%llx` (shifting the following args); UpdateViewRes prints a pointer with `%llx` (602) and `%x` (622); IsrProc "callback func 0x%x" gets 6 args for 7 specifiers (1441); DisGetMatrix "sliceNum:%d" has no argument (973); EnqueueInputTask passes a pointer for `%llx` (1708); LDC_DUMP_VIEW_RES prints the pointer as "ResIndex:%d" (513); ProcDumpTaskFile prints `args[3] + 30` as the path (3223); DestroyChannelWrap prints devId for "chn %d not created" (4040); ProcDebug prints a literal -1 as the match (3564); OutPort proc rows end without a newline (3176) | cosmetic | error path |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `_MI_LDC_IMPL_DestroyDeviceWrap` destroys the hardware handle before the `/proc` file that prints its counters is gone | crash | reading the file while a program stops |

## mi_ldc/eptz

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ldc/eptz/eptz.c` | `eptz_init` in ST_STITCH mode calls `file_stitch_init` with `pstitch_region`, which is NULL when it comes from `mi_eptz_runtime_init`/`eptz_map_init` (only the unused `st_stitch_map_init` sets it); NULL dereference | crash | normal use |
| 2 | fixed | `mi_ldc/eptz/json_parser_api.c` | `MI_LDC_ParseJsonChnParam` writes one `mi_eptz_para` per JSON array element, but its only caller (`_MI_LDC_EPTZ_TryParseEptzWithJson`) allocates one; a config array with 2+ entries overflows the 5.9 KB heap object | crash | normal use |
| 2 | fixed | `mi_ldc/eptz/json_parser_api.c, 313` | `multiview_check_param` never checks `screen_height <= 0` or `out_y < 0`; a negative out_y becomes a huge unsigned output start Y for the view tiles, placing LDC output outside the frame | crash | normal use |
| 2 | fixed | `mi_ldc/eptz/mi_eptz.c` | `mi_eptz_get_buffer_info` in ST_STITCH mode passes the `mi_eptz_para` to `st_stitch_get_buffer_info` as a `st_stitch_region`, so the folder path string is read as `overlap_num` and the loop walks far past the struct; `mi_eptz_runtime_init` lays out the generic buffer anyway | crash | normal use |
| 2 | fixed | `mi_ldc/eptz/mi_st_stitch.c` | `mi_st_stitch_config_parse` passes the config folder path to `sprintf` as the format string; a `%` in the path reads missing varargs (`%s` dereferences garbage) | crash | normal use |
| 5 | fixed | `mi_ldc/eptz/json_parser_api.c, 271, 276` | `MI_LDC_ParseJsonChnParam` returns -1 on bad array size / missing item / bad entry without `cJSON_Delete(pJsonRoot)` | leak | error path |
| 6 | fixed | `mi_ldc/eptz/mask.c, 138` | `mask_stitch_generate_mask` leaks `pmask` when the `pgradient` allocation fails, and `resize_bilinear` leaks `buf`/the other row on allocation failure; only reached via `mi_st_stitch_runtime_map_gen` (never called) | leak | dead code |
| 6 | skipped (sev 6, cosmetic) | `mi_ldc/eptz/mi_eptz.c, 263` | `mi_eptz_config_set` (and `config_parse`) print the "-s expects 2 values - tilt_min, tilt_max" message for the -a/-r options too | cosmetic | error path |
| 6 | fixed | `mi_ldc/eptz/region.c` | `find_horizontal_min_value_from_two_map` second loop tests `region_map_valid(mapx_l, mapx_r, ...)` (right map x as left map y); the float region-overlap functions are never called in mi_ldc.ko | wrong data | dead code |
| 6 | fixed | `mi_ldc/eptz/region.c` | `region_map_find_max_x` / `region_map_find_max_y` check only 3 neighbours on one side (i-1..i-3) against 5 on the other; never called in mi_ldc.ko | wrong data | dead code |
| 6 | fixed | `mi_ldc/eptz/region.c, 383` | `region_overlap_virtical_calculation` tests `!region_map_invalid_all(...)` in the max loops, which is always true there, and returns the smaller of the two maxima for `py_max`; never called in mi_ldc.ko | wrong data | dead code |
| 6 | not a bug (`ldc_bin_concantenate` takes the overlap count and copies the other bins in its second loop) | `mi_ldc/eptz/st_stitch.c` | `st_stitch_map_gen` passes `overlap_num` as the bin count to `ldc_bin_concantenate` although it generated `2*overlap_num+1` bins; only reached via `mi_st_stitch_runtime_map_gen`, which nothing in mi_ldc.ko calls | wrong data | dead code |

## mi_ldc/mve

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mi_ldc/mve/Simd/SimdEnable.h, mi_ldc/mve/Simd/SimdLib.cpp` | The SimdLib.cpp translation unit initialises its copies of `Neon::Enable` and `ALIGNMENT` (SimdEnable.h) from a static constructor (`_GLOBAL__sub_I_SimdReduceGray2x1`) that the kernel never runs (no CONFIG_CONSTRUCTORS), so `Neon::Enable` stays 0: every Simd dispatcher (`SimdReduceGray2x1`, `SimdAlphaBlending` used per frame by mi_ldc blending, ...) takes the C path, `SimdLbpEstimate` always fails, `SimdAlignment` returns 0 | wrong data | normal use |
| 3 | fixed | `mi_ldc/mve/mve_mat_pixel_resize.cpp, 115, 416, 442, 732, 758` | `MVE_ResizeBilinearC1/C2/C3` truncate the source coordinate with `(int)` where ncnn uses `floor()`, so for upscales the first output columns/rows get fx/fy < 0 (weights >2048 and <0); the horizontal sum can overflow `short` and the C tail clamps only at 255 | wrong data | normal use |
| 5 | fixed | `mi_ldc/mve/mve_mat_pixel_resize.cpp, 467, 783` | `MVE_ResizeBilinearC1/C2/C3` return on a failed `fastMalloc` of rows0/rows1 without freeing `buf` and the other row buffer | leak | error path |
| 6 | skipped (sev 6: no assertion reachable from MI_MVE_AlphaBlending/Resize can fail) | `mi_ldc/mve/compat/assert.h` | `assert(expr)` is `while (!(expr))`, so a failing Simd assertion spins forever instead of failing; no assertion reachable from `MI_MVE_AlphaBlending`/`MI_MVE_Resize` can fail (dispatchers check width, alignment asserts are guarded) | hang | dead code |
| 6 | fixed | `mi_ldc/mve/mve_mat_pixel_resize.cpp, 423, 739` | `MVE_ResizeBilinearC1/C2/C3` with a 1-pixel-wide source set `sx = srcw - 2 = -1` and read one pixel before each source row (weight 0); a 1-pixel-high source is fine (the one-row path reads only row 0) | crash | dead code |

## mi_rgn

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_for_each_hash_map_head` walks bucket `CAM_OS_HASH_MIN(i)` for i 0..255 instead of bucket i; with the 0x9e370001 hash only 233 buckets are reached and buckets of keys 0..22 are walked twice, so every hash head of channels 0..22 is queued twice; effect: on MI_RGN DeInit / process exit `_mi_rgn_drv_do_clear_each_hashmap` frees the same head twice (second `mi_rgn_MemFreeCnt` hits MI_SYS_BUG, kfree double free); heads of 23 buckets are never freed | crash | normal use |
| 2 | fixed | `mi_rgn/mi_rgn_impl.c` | `mi_rgn_MemAllocCnt` BUG_ONs on a NULL address and every caller registers its CamOsMemAlloc result before checking it; effect: any kmalloc failure in mi_rgn becomes a kernel BUG instead of an error return | crash | error path |
| 3 | fixed | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_swap_frontbuffer_info` sw-gwin branch clears `astFbMultiDataHead[i].bDoBuf` with the shifted index `i` instead of `j`; effect: the wrong gwin's bDoBuf is cleared and the right one stays set | wrong data | normal use |
| 3 | fixed | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_misys_buf_del` always frees with `mi_sys_PrivateDevChnHeapFree` even for buffers that `_mi_rgn_drv_misys_buf_alloc` took from MMA, and the alloc failure path (695) frees private-heap buffers with `mi_sys_MMA_Free`; effect: MMA fallback buffers leak; the alloc error path frees through the wrong allocator | leak | normal use |
| 3 | fixed | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_adjust_buf_opt` detects the end of the old list with `CAM_OS_LIST_EMPTY(&posN->chPortListDataDesc)` on an entry instead of comparing `posN` against the list head; effect: when the old list is shorter, fields are read from the list head's container (garbage) to decide blit/init | wrong data | normal use |
| 4 | open | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_window_blitosd_front_buffer` logs "Front buf state error" but still calls `_mi_rgn_drv_buf_flip`; effect: front buffer is flipped in an invalid state (API misuse) | wrong data | error path |
| 5 | open | `mi_rgn/mi_rgn_impl.c` | `MI_RGN_IMPL_SetBitMap` returns `s32ErrorCode` (0 from GetHandleListData) for an unsupported pixel format; effect: unsupported bitmap reported as success | wrong data | error path |
| 6 | open | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_adjust_buf_opt` "List count not match cur is %d new is %d" prints the new count twice; `MI_RGN_INIT_CHECK` (kernel/mercury6/mi_rgn/mi_rgn_impl.c:26) passes two extra args to "RGN did not init" | cosmetic | normal use |
| 6 | open | `mi_rgn/mi_rgn_drv.c` | `_mi_rgn_drv_get_chport_list_head` matches ModId/DevId/PortId but not ChnId inside the bucket; effect: two channels in one bucket would share data; with the hash only chn ids >= 233 collide with 0..22 | wrong data | dead code |

## mi_scl

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DequeueOutputTask` prints `"%s atom==0, no enque, drop task\n"` with no argument; same string in `_MI_ISP_IMPL_DequeueOutputTask` (kernel/mercury6/mi_isp/mi_isp_impl.c:2578); effect: printk dereferences a garbage register as a string | crash | error path |
| 3 | fixed | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_OnPreProcessInputTask` computes `u32InputBuffStride % u16strideAlign` before testing the RDMA source; `u16strideAlign` is only set for RDMA sources and stays 0 otherwise; effect: `__aeabi_uidivmod` by zero (kernel "Division by zero" + backtrace) for every non-RDMA input task | wrong data | normal use |
| 3 | fixed | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_EnqueueInputTask` stores the frame-done count into `pOutputTaskDrvPrivData` twice and never into `pInputTaskDrvPrivData`, which `CheckInputTaskStatus` (2735) compares; same in `_MI_ISP_IMPL_EnqueueInputTask` (kernel/mercury6/mi_isp/mi_isp_impl.c:1868, checked at 2284/2348); effect: without CMDQ the input task reports DONE (and the ISP barrier never waits) before the hardware finished, so the input buffer is released while still being read | wrong data | normal use |
| 3 | fixed | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_ParseInPutPortSideBandMsg` writes `MI_SYS_GET_SIDEBAND_MSG_ACK(msg)` (0/1) back into the sideband message instead of setting the ACK bit; effect: the prefer-crop request is wiped and the sender never sees an ACK | wrong data | normal use |
| 3 | deferred (mi_sys has no output-port sideband setter; the ACK must go on the output buffer's u64SidebandMsg (cleared at finish unless acked) and this function has no output task - needs a design decision) | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_ParseOutPutPortSideBandMsg` sets the ACK bit on the local copy `u64SideBandMsg` only; effect: the downstream prefer-align request is never acknowledged | wrong data | normal use |
| 3 | skipped (not a leak: DeInit loops MI_SCL_IMPL_DestroyDevice until refcnt 0 and DestroyDevice(3) disables/stops/destroys channels 32/33) | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_DeInit` tears down channels 0..31 only, while `MI_SCL_CHN_MAX_NUM` is 34 (StretchBuf uses channels 32/33 on dev 3); effect: channel structs, MHal SCL instances and cache objects of channels 32/33 leak on every client exit | leak | normal use |
| 4 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DebugIrqMode` accepts `eSrcSelect == E_MI_SCL_SRC_FROM_MAX` (check is `>`); effect: writes past `stSclIsrAttr[6]` into `u32InitCnt` etc. | crash | debug proc only |
| 4 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DebugSetProtectPort` and `_MI_ISP_IMPL_DebugSetProtectPort` (kernel/mercury6/mi_isp/mi_isp_impl.c:3546) strcpy the proc argument into `sIPClientId[128]` with no length check; the ISP one also reads `pstChnRes[chnId]` before the `chnId >= 32` check (3537) and never bounds `u8PortId`; effect: stack/struct overflow from a long proc argument; out-of-bounds index with chn/port up to 255 | crash | debug proc only |
| 4 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_TransStrideToWidth` divides by `u8BytePerPixel` = 0 for an unsupported pixel format (StretchBuf also only logs the unsupported source pixel at 5913 and continues); effect: kernel "Division by zero" warning, width 0 (callers then reject it) | wrong data | error path |
| 4 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_StretchBufByVdec` ignores the return of `MI_SCL_IMPL_SetOutputPortParam`; effect: the stretch runs with stale output parameters after a rejected config | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_CreateChannel` leaves the allocated channel struct in `pstChnRes[]` when the cache allocation or `MHalVpeCreateSclInstance` fails, and allocates a new struct over a non-NULL one whose `bCreate` is false (5118); effect: channel struct leaks on create failure/retry | leak | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_CreateChannel` returns bare `E_MI_ERR_ILLEGAL_PARAM` (3) when `MHalVpeCreateSclInstance` fails; effect: caller gets a non-module error code | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_SetChnParam` logs "set rot invalid" for an out-of-range `eRot` but returns success; effect: bad rotation accepted silently | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_GetInputPortCrop` only warns for a channel that was never created (and never checks the device's `bCreate`) and returns success with `pstCropInfo` unfilled; effect: caller reads an uninitialised crop | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_RequestEnableIrq` only logs a failed `CamOsIrqRequest`, enables the IRQ in MHal anyway, and `MI_SCL_IMPL_CreateDevice` (4994) ignores its return; effect: device created without its ISR; the later free_irq warns | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_OnBindOutputPort` logs "only realtime connect to venc" and `_MI_ISP_IMPL_OnBindOutputPort` (kernel/mercury6/mi_isp/mi_isp_impl.c:2823) logs bad bind mode/peer, but both continue and record the bind; `_MI_SCL_IMPL_OnBindInputPort` returns success after "not support or created" (3256); effect: invalid binds are accepted | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_OnGetInputPortBindCapability` for an unknown source prints the never-set `u32ExtSupportedBindMode` and returns success without filling it; effect: mi_sys uses an uninitialised capability | wrong data | error path |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DebugClearBuf` validates `pstChnRes[0]` (chnId still 0) before parsing argv and writes `bClearInputBuffer` into channel 0's debug info; effect: clear-input flag lands on channel 0, requested channel is not validated | wrong data | debug proc only |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_ProcSetFpsThreshold` truncates `u16FpsFloatTh` through `(MI_U8)` and `ProcSetPtsThreshold` truncates both pts intervals to `(MI_U8)` (4389, 4390); effect: thresholds above 255 are wrapped | wrong data | debug proc only |
| 5 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_EarlyInitDevParam` "debuglv" reads the level from `Param[0]` (the devId) instead of `Param[1]`; effect: debug level is set to the device number | wrong data | debug proc only |
| 5 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DebugWriteFile` overwrites its `u32Offset` argument with `inode->i_size`; effect: dump files are always appended, the offset argument is ignored | wrong data | debug proc only |
| 6 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_Isr` prints "dev%d scl donecnt %d status %d time %llu" without the devId, so every field is shifted (the %llu takes a misaligned pair) | cosmetic | normal use |
| 6 | open | `mi_scl/mi_scl_impl.c` | Missing/wrong log arguments in mi_scl: "Dev %d, not Create cannot alloc" (435, 461) has no argument; "port %d no support" (5660, 5704, 5788) lacks the port; SetOutputPortParam prints the port as the pixel format (5596); DebugSetProtectPort's two-%d message gets one argument (4279); SetInitAtom passes an extra bCreate (3950); Enqueue prints a literal 0 as Inport and the output task's eRam (2470) and passes an unused arg to "GET wdmatype err" (2544) | cosmetic | error path |
| 6 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_DebugMutexInfo` and `_MI_ISP_IMPL_DebugMutexInfo` (kernel/mercury6/mi_isp/mi_isp_impl.c:3211) print the read-lock entries' function/time from [2]/[3] but the line numbers from [0]/[1] | cosmetic | debug proc only |
| 6 | open | `mi_scl/mi_scl_impl.c` | `MI_SCL_IMPL_SetChnParam` and `GetChnParam` (5354) print "have create" for a channel that does not exist; `_MI_SCL_IMPL_OnDumpDevAttr` (3503) and `_MI_ISP_IMPL_OnDumpDevAttr` (kernel/mercury6/mi_isp/mi_isp_impl.c:2954) print "end dump ... Dev info" as the start banner | cosmetic | error path |
| 6 | open | `mi_scl/mi_scl_impl.c` | `_MI_SCL_IMPL_CheckCropValid` returns `MI_ERR_SCL_ILLEGAL_PARAM` through `MI_BOOL`, truncating it; `RdmaSwCrop` (1195) forwards that value as its MI_S32 result; effect: callers only test truthiness, so no behaviour change | cosmetic | normal use |
| 6 | open | `mi_scl/scl_ioctl.c` | `MI_SCL_IOCTL_Insmod` creates /proc/scl/scl_debug with mode `0x644` (setgid+sticky, ---x---r--) instead of `0644` | cosmetic | normal use |

## mi_sensor

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_sensor/mi_sensor_impl.c` | `_MI_SENSOR_IMPL_TransSnrPadIdToMhal` maps pad ids >=4 to `E_MHAL_SNR_PAD_ID_MAX` (4) and Enable, GetPadInfo, GetFps, SetFps, QueryResCount, GetCurRes, SetRes, SetOrien, GetOrien and SetPlaneMode then index `g_stSnrPadInfo[4]` (size 4) with no range check; GetFps/SetFps also pass the untranslated pad id to MHal; effect: out-of-bounds read/write of the global pad table on a bad pad id from the ioctl | crash | error path |
| 2 | fixed | `mi_sensor/mi_sensor_impl.c` | `MI_SENSOR_IMPL_CustFunction` allocates the user-supplied `u32DataSize` and BUG_ONs on allocation failure; effect: a large size from user space triggers a kernel BUG | crash | error path |
| 5 | open | `mi_sensor/mi_sensor_impl.c` | `MI_SENSOR_IMPL_CustFunction` with an invalid `eDir` only sets the error code and still allocates, copies from user and calls MHal; copy results are only logged; effect: invalid request is executed | wrong data | error path |
| 5 | open | `mi_sensor/mi_sensor_impl.c` | `MI_SENSOR_IMPL_GetCurRes` checks `pstCurRes` but never `pu8CurResIdx`; effect: NULL dereference from an in-kernel caller | crash | error path |
| 5 | open | `mi_sensor/mi_sensor_impl.c` | `_MI_SENSOR_IMPL_ProcOnDumpPlaneAttr` dumps planes 0..2 only while `stPlane[]` has 4; effect: plane 3 never shown | wrong data | debug proc only |
| 6 | open | `mi_sensor/mi_sensor_impl.c` | Wrong log arguments in mi_sensor: GetAnadecSrcType exit "fps %d %d" has one value; GetPlaneMode exit "padid %d, get planemode %d" has one (639); ProcSetMirrorFlip "Set Mirror %d, Flip %d, Fail" has none (910) | cosmetic | error path |

## mi_ai

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_ai/ai_api.c` | `_MI_AI_InitModule` ignores `_MI_AI_InitGlobalData`'s failure and dereferences the NULL `_gastAiDevInfoUsr` | crash | error path |
| 2 | fixed | `mi_ai/ai_api.c` | `MI_AI_GetFrame` divides by the channel counts of GET_CHN_DATA_INFO, which are 0 when it fails, and then returns that error although it keeps the buffer | crash | error path |
| 2 | fixed | `mi_ai/ai_api.c` | `MI_AI_GetPubAttr` has no NULL check on `pstAttr` and `MI_AI_DupChn` indexes the device table before validating `AiDevId` | crash | error path |
| 3 | fixed | `mi_ai/ai_api.c` | `_MI_AI_InitGlobalData` clears sizeof(pointer) bytes of the device table, so its state starts as heap garbage | wrong data | normal use (kernel callers) |
| 3 | fixed | `mi_ai/ai_api.c` | `MI_AI_ClrPubAttr` leaves the cached attributes set | wrong data | normal use (kernel callers) |
| 4 | open | `mi_ai/mi_ai_impl.c` | `_MI_AI_ProcDumpMhalChn` OFF clears the flag without `filp_close` | leak | debug proc only |

## mi_ao

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` copies `u32Len[0]` bytes from the caller into the 64-256 KiB frame buffer without checking the length | memory corruption | ioctl with a bad length |
| 2 | fixed | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` reads the device table before validating `AoDevId` | crash | ioctl with a bad device id |
| 2 | fixed | `mi_ao/ao_api.c` | `_MI_AO_InitModule` ignores `_MI_AO_InitGlobalData`'s failure and dereferences the NULL `_gastAoDevInfoUsr`; `MI_AO_DupChn` does not validate `AoDevId` | crash | error path |
| 2 | fixed | `mi_ao/ao_api.c` | `MI_AO_SendFrame` checks only channel 0 is enabled, so 2-channel mono with channel 1 disabled writes to a NULL buffer; `MI_AO_SetPubAttr` accepts more channels than `astChanInfo[2]` until mi_ao refuses them | crash | error path |
| 2 | fixed | `mi_ao/ao_api.c` | `MI_AO_Disable` frees the output buffer before the device is disabled; if that fails, the next SendFrame writes to NULL | crash | error path |
| 4 | fixed | `mi_ao/mi_ao_impl.c` | `set_ao_mute` compares the channel number, not the second argument, with ON/OFF; `set_ao_src_volume` prints the device id with `%s` | wrong data | debug proc only |

## mi_shadow

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_IMPL_GetPortBuf`, `_MI_SHADOW_EnqueueInputTask` (1587), `_MI_SHADOW_EnqueueAsyncOutputTask` (1804) and `_MI_SHADOW_OnPollingAsyncOutputTaskConfig` (1971) `goto EXIT` before taking `g_miShadowChangeStatusMute`, and EXIT unlocks it unconditionally; effect: unlocks a mutex owned by another thread (or not held), breaking mutual exclusion on the buffer queues | crash | error path |
| 2 | fixed | `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_IMPL_GetPortBuf` idr-failure path passes `&pstBufInfo` to `mi_sys_UnmapBufToMultiUserVirAddr`, overwriting the caller's buffer pointer with the mi_sys buffer, then DONE_STL memsets `pstBufInfo`; effect: zeroes mi_sys's own MI_SYS_BufInfo_t for that buffer | crash | error path |
| 3 | fixed | `mi_shadow/mi_shadow_impl.c` | `GetBufConfSize` returns 0 for frame buffers while `GetBufInfoSize` returns the real size, and `_MI_SHADOW_EnqueueAsyncOutputTask` drops on mismatch; effect: every async frame-type output buffer is dropped as "Unsutiable BufSize" | wrong data | normal use |
| 3 | fixed | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitOnInputTaskAvailable` always returns `MI_SUCCESS`, also on timeout and when the device is not found; effect: callers cannot tell a timeout from an available task | wrong data | normal use |
| 3 | fixed | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitCallBack` waits a fixed 1000 ms and ignores `u32TimeOutMs`; effect: the caller's timeout has no effect | wrong data | normal use |
| 4 | open | `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_OnDumpDevAttr` passes the user-copied `pDumpBuf` as the format string to `OnPrintOut`; effect: a `%s`/`%n` in the dump text read from user space crashes the kernel | crash | debug proc only |
| 4 | open | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitOnInputTaskAvailable` exit DBG_INFO dereferences `pstDevInfo`, which is NULL when the device was not found; effect: NULL dereference when INFO logging is enabled | crash | debug proc only |
| 5 | open | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_RegisterDev` failure path leaks `pDumpBuf`, registers its debug commands with a NULL handle (2090) before checking it, and deinits the queues with `hShadow` 0; effect: leak on registration failure | leak | error path |
| 5 | open | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitCallBack` returns the event code `MI_SHADOW_CALLBACK_EVENT_TIMEOUT` (20) as its status and leaves `*peCallbackEvent` unset on timeout; effect: caller sees a non-MI error code and a stale event | wrong data | error path |
| 5 | open | `mi_shadow/mi_shadow_impl.c` | `_MI_SHADOW_BufQueue_Reset` counts only UNCONFIG buffers, so any PREPARED/DONE/USING buffer turned DONE makes it return failure; effect: reset reports failure after a normal reset | wrong data | error path |
| 2 | fixed | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_SetChannelStatus` and `_MI_SHADOW_IMPL_GetPortBuf` use the channel number from the application without comparing it with the number of channels | memory corruption | bad argument |

## mi_sys

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mi_sys/mi_sys_inferenceGraph.c` | _MI_SYS_Deliate_InferenceTree_Select_One_SelfBarrierPass inner loop `for (j = 0; j < i; i++)` increments i instead of j | hang | normal use |
| 2 | fixed | `mi_sys/linux.c` | `MI_COMMON_UnloadDebugFile` takes `s_commoninfo_proc_mutex_lock` but on the not-found path ups `s_commonraw_proc_mutex_lock`, leaving commoninfo locked for good (the next Setup/Unload hangs) and over-releasing the raw semaphore | hang | error path |
| 2 | fixed | `mi_sys/mi_sys_buf_mgr.c` | `_mi_sys_try_unmap_usr_map` with force-unmap poisons and frees a record inside `CAM_OS_HASH_FOR_EACH_POSSIBLE`, then follows its poisoned next pointer (1307); this runs from `mi_sys_mma_allocator_free_allocation` whenever a freed buffer is still user-mapped | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_InputPortDirectBufRefRelFunc reads pstDirectBufInfo->bBlock and ->pstDevPass after the refcount decrement (races the free); the output-port version reads them first | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_ChnDupBufHandle mmap-failure path poisons the source handle pstHandleData instead of the duplicate pstDupHandleData that is freed | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_GetChnOutputPortDepth rejects only when both output pointers are NULL (line 4548) then writes through both unconditionally | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_DisableUserPicture dereferences pstHandleData->pstUserPictureWorkThreadInfo before its NULL check at ~5047 | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_GetBindbyDest calls _MI_SYS_IMPL_GetInputportPeer(pstInputPort) (which BUG_ONs !pstInputPort) before the NULL check of pstInputPort at 4501 | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_GetChnPortFrameRate writes `*pu32InPortFrameRate=0` (4096) and `*pu32OutPortFrameRate=0` (4115) without the NULL checks used on the success paths | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_BindChnPort (3752) and BindChnPort2 (3793) error print reads pstInputPort->bEnableUserPicture when pstInputPort may be NULL | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_UnBindChnPort source-only (!pstDstChnPort) error print reads fields of pstDstChnPort, which is NULL on that path | crash | error path |
| 2 | skipped (only caller passes "LX_MEM" and /proc/cmdline is fixed for the boot, so n is the same every call and the buffer always fits) | `mi_sys/mi_sys_impl.c` | parese_Cmdline allocates static pCmd_Section once (3301) then reuses it; a later call with a longer value strncpy's n-1 bytes past the original allocation | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_BindChannelPort calls BUG() directly when the output port is started and the mask is not frame-base mode | crash | error path |
| 2 | skipped (only caller passes CONTAINER_OF of a non-NULL bufinfo, pstBufRef is never NULL) | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_InputPortRewindBuf dereferences pstBufRef->pCBData before any NULL check of pstBufRef | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_MmapBufToMultiUserVirAddr frees a CamOsMemCacheAlloc handle with CamOsMemRelease on both error paths (994, 1006) | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_IsUnmapVmallocAddr DBG_ERR "In %s, ..." passes no argument for the %s | crash | error path |
| 2 | skipped (eBindType is only ever set to REALTIME/HW_RING/FRAME_BASE/HW_AUTOSYNC (BindChannelPort BUGs otherwise), SW_LOW_LATENCY never reaches the default case) | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_FilterBindTypePossibilityMask_NoLock default switch case hits MI_SYS_BUG_ON(1510,1) for an existing SW_LOW_LATENCY-bound input port | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_KickOff_InputTask sets `pstDevPass->pstLastBarrierOutputTaskInfo = &pstOutputTask->stOutputTaskInfo` after DropAndRelease freed pstOutputTask and set it NULL, yielding bogus pointer 0x30 | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl_2.inc` | input worker thread writes `pstBufRef->uTimeStamp.s64FireTimeStampInNS` after releasing input_workingqueue_semlock at line 4120, racing with buf dequeue/free | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_TryProcessAsyncOutputTask does not reset pstAsyncOutputTask to NULL after enqueuing it RUNNING, so a later loop iteration reprocesses the already-queued task | crash | normal use |
| 2 | skipped (async thread is only created when u32InputPortNum && OnPollingAsyncOutputTaskConfig (_MI_SYS_CreateDevPassThread), so the BUG cannot fire) | `mi_sys/mi_sys_impl_2.inc` | async output worker thread calls MI_SYS_BUG() when a pass has u32InputPortNum == 0 | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_NotifyWakeupISREvent pass bound uses `>` (allows PassId==u32DevPassNum) and the chn BUG_ON at 4719 uses `&&` so it never fires, both leading to out-of-bounds astDevPass/astDevChn indexing | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_InsertDirectBufinfo cleanup loop `for (; u32InputPortId >= 0; u32InputPortId--)` on an unsigned counter never terminates and indexes below the array | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_inferenceGraph.c` | _MI_SYS_Deliate_..._SelfBarrierPass HW_AUTOSYNC case lacks `break`, falls through into HW_RING case adding HW_RING_SCORE_BASE and hitting the HW_RING BUG_ON | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_internal_ring_pool_utility.c` | `mi_sys_ringpool_ReleaseTailRecord` takes `pstRingPoolInfo->spinlock_of_recordlist` while `pstRingPoolInfo` is still NULL (it is looked up afterwards), then unlocks the real lock; the function is exported but has no in-tree caller | crash | dead code |
| 2 | fixed | `mi_sys/mi_sys_log_impl.c mi_sys/mi_sys_log_impl.c` | `MI_SYS_LOG_IMPL_PrintLog` passes the already formatted `log_str` as the format string to `MI_COMMON_Print` and `MI_SYS_LOG_IMPL_PrintLogToBuf` | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_mma_heap_impl.c` | `mi_sys_mma_allocator_vmap_kern`, when `kern_vmap_ptr[0]` is already set, returns the address of the `kern_vmap_ptr` array even for a single-frame buffer (the first call returned `kern_vmap_ptr[0]`); `vunmap_kern` is a no-op, so any second vmap of the same allocation, or a retry after a mid-loop failure, hands out a pointer into the allocation struct | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_mma_heap_impl.c` | In `mi_sys_mma_allocator_alloc`, when an IMI-heap alloc fails and `mi_sys_merge_sram_chunk` returns `u64Private == 0`, the code falls through to the offset check with an uninitialized or stale `offsetInHeap` and can hand out SRAM it never allocated | crash | error path |
| 2 | deferred (holding g_mmaListSemlock across the named-heap alloc would span the imi SRAM move wait (10 s on other workers that allocate from the same list) and can deadlock; a real fix needs an allocator ref or u64Private passed through the alloc op (signature change)) | `mi_sys/mi_sys_mma_heap_impl.c mi_sys/mi_sys_mma_heap_impl.c` | `mi_sys_alloc_from_mma_allocators` releases `g_mmaListSemlock` and then uses the allocator it found, and writes the shared `stdAllocator.u64Private` outside any lock, which races with heap destroy and with concurrent allocations | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `mi_sys_SetMiuProtect` with flag 0 uses `range` after a list search that found nothing (for example a block marked BUSY by `mi_sys_SetAccessFromVpaOnly`), so it unprotects garbage bounds, list_del's the list head container, frees it and decrements `krange_num` | crash | error path |
| 2 | fixed | `mi_sys/mi_sys_mma_miu_protect_impl.c mi_sys/mi_sys_mma_miu_protect_impl.c` | `addKRange` merge-with-next-only branch unprotects and re-protects `rPrev` instead of `rNext`; `rPrev` is NULL when the heap being returned lies below the first kernel range, and otherwise the hardware range of `rNext` is never extended | crash | normal use |
| 2 | fixed | `mi_sys/mi_sys_mma_miu_protect_impl.c mi_sys/mi_sys_mma_miu_protect_impl.c mi_sys/mi_sys_mma_miu_protect_impl.c mi_sys/mi_sys_mma_miu_protect_impl.c mi_sys/mi_sys_mma_miu_protect_impl.c` | `cpu_bus_addr_to_MiuOffset` sets `miu = 0xFF` for addresses below `ARM_MIU0_BUS_BASE`, but `mi_sys_SetAccessFromVpaOnly`, `mi_sys_setMiuProtectMMa`, `deleteKRange` and `addKRange` index `glob_miu_kranges[3]` with it unchecked | crash | error path |
| 2 | fixed | `mi_sys/mi_syscfg_mmap.c` | `MI_SYSCFG_SetMmap` runs `sscanf "%s"` into `char name[32]` with no width, on a raw-proc buffer that `commonraw_proc_write` never NUL-terminates | crash | error path |
| 2 | fixed | `mi_sys/mi_syscfg_mmap.c` | `MI_SYSCFG_ExitCmdqMmapInfo` -> `MI_SYSCFG_CmdqFreeBuffer` hits `BUG_ON(VirAddr == 0)` when `cmdQBufSize == 0`, because nothing was allocated | crash | error path |
| 2 | fixed | `mi_sys/mi_syscfg_mmap.c mi_sys/mi_syscfg_config.c` | `MI_SYSCFG_SetupMmapLoader` `strcpy`s the `default_config_path` module parameter into `strPath[50]`/`argv1`/`argv2` and then `strcat`s suffixes; `MI_SYSCFG_SetupIniLoader` does the same with `strncpy(...,49)` + `strcat`, so a long path overflows these stack buffers | crash | error path |
| 2 | fixed | `mi_sys/mi_syscfg_mmap.c mi_sys/mi_syscfg_mmap.c` | `u32MmapItemsNum` written through memory_info is never bounded by `MI_SYSCFG_MMAP_ITEM_MAX` (24), so `MI_SYSCFG_SetMmap`/`ShowMmap`/`ReleaseMmap`/`GetMmapInfo` index `g_stMmapInfo[24]` out of bounds | crash | error path |
| 2 | fixed | `mi_sys/sys_ioctl.c mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_PrivateDevChnHeapAlloc` runs `strchr` on the user's `pu8BufName[32]` without guaranteeing a NUL, and when there is no '#' it passes the user-supplied `pu8MmaName` pointer on to the kernel as a kernel string | crash | error path |
| 2 | fixed | `mi_sys/sys_ioctl.c mi_sys/sys_ioctl.c mi_sys/sys_ioctl.c mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_ConfigPrivateMMAHeap` passes the user-supplied heap name to `snprintf` as the format string | crash | error path |
| 3 | fixed | `mi_sys/mi_sys_buf_mgr.c` | `_mi_sys_clear_padding` leaves `dstSurf.eColorFmt` uninitialised for pixel formats outside the switch (bayer etc., the default case of `_mi_clear_framebuf_pading_area`) and hands it to GFX QuickFill | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_buf_mgr.c mi_sys/mi_sys_buf_mgr.c` | `_mi_sys_clear_padding` right-padding GFX path sets `dstSurf.u32Height` to `YEnd - height` while the rect spans the full frame height, so the fill rect falls outside the surface and the right padding is not cleared; its log prints the bottom-padding values | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_cmdq.c` | MI_SYS_IMPL_GetCMDQ allocates with CamOsMemAlloc (no zeroing) and never initialises u16CmdqResetCount or bDelayReset | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_directbufwrapper_heap.c` | `_MI_SYS_DirectBufWrapper_Heap_Alloc` allocates only when `mi_sys_mma_allocation` is already non-NULL (inverted test); create never initialises that field (plain `CamOsMemAlloc`); the size is fixed at 4096. With garbage in the field, every alloc leaks a 4 KB private-heap block and overwrites the pointer; with NULL it returns `Miu2Cpu(0)` | leak | normal use |
| 3 | fixed | `mi_sys/mi_sys_frc_impl.c` | MI_SYS_IMPL_RcAcceptBufAlloc bForeAlloc path computes `(u32TimeDiffMs - u32TimeTargetMs) % u32TimeTargetMs` which underflows when diff < target | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_hw_timer.c` | MI_SYS_IMPL_DisableTimer does `SETREG16(...,0x0002)` (sets bit 1) instead of clearing the enable bit written by EnableTimer (0x0101) | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_SetChnMMAConf aborts the whole search with NOT_SUPPORT for the first MMU-enabled device even if it is not the requested eModId/u32DevId | wrong data | normal use |
| 3 | skipped (usrLockedBufCnt is decremented by _MI_SYS_IMPL_OutputUsrBufOnBufRefRelFunc when the handle's bufref is released (dup handles share that callback)) | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_ChnOutputPortPutBuf never decrements pstOutputPort->usrLockedBufCnt, which DupBufHandle/GetBuf increment | leak | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_ChnInputPortPutBuf drop path calls _MI_SYS_IMPL_UnMmapUserVirAddr unconditionally even when MI_SYS_MAP_VA was not set | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_ChnInputPortSetUserPicture memcpy's only 12 bytes of "user_picture" into threadName[16], leaving it un-terminated | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap builds nameBuf from uninitialised modulePrefixName (5159/5161) before _MI_SYS_IMPL_ModuleIdToPrefixName fills it at 5162 | wrong data | normal use |
| 3 | skipped (all five mi_sys_BindChnPort_t fields are assigned right after the short memset, nothing is left uninitialised) | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_BindChannelPort and the unbind path memset mi_sys_BindChnPort_t (20 bytes) with sizeof(MI_SYS_ChnPort_t) (16 bytes) at 1614/1615 and 1908/1909, leaving one field uninitialised | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | _MI_SYS_CreateDevPassThread calls strcpy with overlapping source and destination (module_prefix_name, module_prefix_name + 3) | wrong data | normal use |
| 3 | skipped (only called from device unregister (DeInitChnPass of every channel), where draining the whole pass task lists on the first port is what is wanted) | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_DeInitInputPort finishes and frees every task in the device-pass input_working_tasklist and lazy-rewind list (1346-1358) without filtering by this input port | wrong data | normal use |
| 3 | fixed for mi_sys_user_getbuf_info_list; the private-heap lists are still walked without their mutex | `mi_sys/mi_sys_impl.c` | DeInitInputPort (1377), DeInitOutputPort (1436), FreeUsrProcessBufById (4738) and FreeUsrProcessBufByModule (5574/5590) walk mi_sys_user_getbuf_info_list and the private-heap lists without their mutex | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl.c` | parse_miuprotect_file calls CamOsMemRelease(pMiuProtect) (3371/3375) after strsep advanced/NULLed the pointer, so it frees the wrong pointer and leaks the buffer | leak | normal use |
| 3 | skipped (no RejectCmdq callback (isp, scl, venc, ldc) uses the handle argument) | `mi_sys/mi_sys_impl.h` | _MI_SYS_IMPL_RejectCmdq passes pstDevPass as the driver-handle argument of the RejectCmdq callback | wrong data | normal use |
| 3 | skipped (the outer test only bounds the iteration count to the number of enabled channels; the channel is picked by the inner loop, so behaviour is correct) | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_TryProcessAsyncOutputTask outer loop tests `astDevChn[u32CurLoopCnt].bChnEnable` (loop counter) instead of the picked channel u32TargetChn | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | u32InferPulseIndex update (3677 and 4123) jumps to 0xFFFFFFFF (a reserved -1 sentinel) when +2 would wrap to 0 | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_DoDirectBufTask allocates pstDirectBufInfo with CamOsMemAlloc (no zeroing); eInputTaskStatus/eOutputTaskStatus stay uninitialised when the port count is non-zero | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_PreAllocSramBuf never reads its bAllowPreemptionSram parameter; it always stores FALSE at line 723 | wrong data | normal use |
| 3 | skipped (without a dropped device the function BUGs at 8089 right after the wait whichever device is waited on; changing the wait target changes nothing) | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_PreAllocSramBuf passes the stale loop variable pstModDev (last list entry) to MI_SYS_CheckSramFlagDone when no preemptible device was found | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_CheckDevHasJobs returns inside the first loop iteration, so it only ever inspects pass 0 | wrong data | normal use |
| 3 | skipped (intended: the peer records the requester so its next PreAllocSramBuf grows to the requester's size (_MI_SYS_GetShareDevSramsize)) | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_SyncShareSram sets peer `pstModDev->stDevSramInfo.pstShareSramDev = pCurModDev` (590/615) before the size check, leaving it set when the peer SRAM is too small | wrong data | normal use |
| 3 | skipped (ChnPass u32OutputPortNum is copied from DevPass (InitChnPass), the two counts are always equal) | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_DropAndReleaseOutputTask loops over pstDevPass->u32OutputPortNum while FinishAndReleaseOutputTask (911) uses pstChnPass->u32OutputPortNum | wrong data | error path |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_EnableChannel (1681) and DisableChannel (1734) `continue` on a 0xFFFF inner output port, skipping that pass's inner input-port enable/disable | wrong data | normal use |
| 3 | skipped (stFrameDataInfo is never read after the memset in this function) | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_GetOutputPortBuf memsets stFrameDataInfo to 0 on the pool-reconfigure path after it was filled by mi_sys_buf_mgr_get_size | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_inferenceGraph.c` | _MI_SYS_Determine_InferenceRootPassWorker uses `pstModDev->astDevPass` (pass 0) for every i at lines 2239 and 2471 instead of `astDevPass[i]` | wrong data | normal use |
| 3 | skipped (intended: the root search deliberately appends HW_RING-input passes (RejectCmdq / force-self-thread case in RootPassWorker); returning FALSE would leave them without a role and hit the role-determined BUG) | `mi_sys/mi_sys_inferenceGraph.c` | _MI_SYS_IMPL_CapableOfBeRootDev always returns TRUE; the HW_RING check only prints | wrong data | normal use |
| 3 | deferred (passing strMMAHeapName switches PrivateDevChnHeapAlloc to the SYS-module named lookup and skips venc's per-dev private pool; whether a chn MMA heap should override the private pool is a design choice, and it moves venc stream buffers on systems that set one) | `mi_sys/mi_sys_internal_ring_pool_utility.c` | `mi_sys_create_ringpool` ignores `strMMAHeapName` and passes NULL to `mi_sys_PrivateDevChnHeapAlloc`, so venc's stream ring pool ignores the configured MMA heap | wrong data | normal use |
| 3 | fixed | `mi_sys/mi_sys_internal_ring_pool_utility.c` | `mi_sys_ringpool_GetHeadRecordUnrelease` ignores `bReadFlag`, and its timeout wait calls `GetHeadRecord(..., FALSE, FALSE)`, which skips records already read, unlike the first non-waiting attempt; exported with no in-tree caller | wrong data | dead code |
| 3 | skipped (only unreferenced SRAM chunks are moved (BUG_ON 809), i.e. RAW MmaAlloc_ByDev buffers (BUG_ON 8549); frame/multiplane buffers are never moved) | `mi_sys/mi_sys_mma_heap_impl.c` | When `mi_sys_mma_allocator_alloc` moves an SRAM buffer it updates only `stBufInfo.stRawData.phyAddr`, so a moved frame/multiplane buffer keeps its old `phyAddr[]`, and the RAW-offset write clobbers an unrelated frame field | wrong data | normal use |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_Common_WriteProc` calls `_MI_SYS_IMPL_ParseStringsEnd` with argc 0 for an empty or whitespace-only write (e.g. `echo > /proc/mi_modules/...`), which hits `BUG_ON(!argc)` | crash | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_ParseStringsStart` never bounds the token count, so a write with more than 20 tokens overflows `pu8Argv[20]` on the stack of `_MI_SYS_IMPL_Common_WriteProc` | crash | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | `dump_Queue_buf_worker` destroys its own workqueue (`CamOsWorkQueueDestroy`) from inside the work item it is running, which waits on itself | hang | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c` | `dump_Queue_buf_worker` sets `bNeedLockBindIn` for a BindInput dump but clears `bNeedLockInject` afterwards, so bind-in duplication stays on and `stDumpBindInBufQueue` grows with every frame | leak | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c mi_sys/drv_proc_ext_k.c` | `mi_dump_buffer_delay_worker_write` casts the user-supplied `delay_worker_id` to a `queue_dump_buf_cmd_info` pointer and writes `force_stop` through it (arbitrary kernel write); the copied buffer is also never NUL-terminated | crash | debug proc only |
| 4 | open | `mi_sys/drv_proc_ext_k.c mi_sys/drv_proc_ext_k.c` | The `dump_buffer` command queues `dump_Queue_buf_worker` with `pData = NULL`, and the worker gets its context with `container_of(work, ...)`, i.e. a pointer just below NULL | crash | debug proc only |
| 4 | fixed | `mi_sys/drv_proc_ext_k.c mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_Allocator_WriteProc` never NUL-terminates `szBuf` (the token scans read stack garbage), and `dir_size` is capped only by the 249-byte input, so the allocator exec_cmd `sprintf` of the file name after `dir_name[256]` overflows the heap allocation; `dir_name` itself is not terminated | crash | debug proc only |
| 4 | fixed | `mi_sys/linux.c` | `_MI_SYS_IMPL_CommonInfo_WriteProc` never NUL-terminates `szBuf`; input without a trailing newline (`echo -n`) makes the strspn/strcspn loop scan and write `'\0'` past the 250-byte stack buffer | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_FreeLxMem_write copy_from_user copies `size` bytes into the proc-data buffer instead of the clamped `len` | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_SetModuleDevWorkThreadPriority iterates for_each_process_thread without rcu_read_lock and passes a task_struct* to CamOsThreadChangePriority (5147) | crash | debug proc only |
| 4 | fixed | `mi_sys/mi_sys_log_impl.c` | `MI_SYS_LOG_IMPL_ProcWrite` copies up to 128 bytes into `m[128]` with no terminator, so `StripString(m, d)` runs past `m` and overruns `d` ; any user can write this file (`/proc/mi_modules/mi_log_info`, mode 0666) | crash | debug proc only |
| 4 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `mi_sys_ResumeMiuProtect` unlocks and returns 0 on the first protect failure, skipping the remaining ranges and MIUs and reporting success | wrong data | error path |
| 4 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `miu_protect_write` never NUL-terminates `dir_name_buf` before `strsep`/`strcmp`/`strtoul`, and it returns the clamped size instead of `count` | crash | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_Common_WriteProc` jumps to SAVE_CMD_FAULT when the command handler fails and returns without `ParseStringsEnd`, leaking every argv string | leak | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_OnModResetCounter` ignores a `str2val` failure and uses the uninitialized `s32PassId` | wrong data | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | `MI_SYS_IMPL_DumpOutputportCommonInfo` prints the peer's `u32DevId` in the `bind_module_id` column instead of its `eModuleId` | wrong data | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | `MI_SYS_BufQueueStatus_IMPL_ProcRead` breaks out of the output-port loop when `u32PortId < u32DevPassNum - 1`, so multi-pass modules show only port 0 of each pass | wrong data | debug proc only |
| 5 | open | `mi_sys/drv_proc_ext_k.c` | `MI_SYS_IMPL_DumpChnCommonInfo` counts each pass's enabled input ports up to the device-wide `u32DevInputPortNum` rather than the pass's own count, reading output-port memory or past the allocation | wrong data | debug proc only |
| 5 | open | `mi_sys/linux.c` | `commonraw_proc_read` passes the read callback's result to `copy_to_user` unchecked (a negative value becomes a huge size; a value above `size` over-reads `tmp_buf`) and never advances `*ppos`, so `cat` repeats the same content forever | wrong data | debug proc only |
| 5 | open | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_CheckExitReady never resets miDevNum between its 100 polls (declared at 3712, incremented at 3722), so the "only SYS left" exit can never trigger with >1 device | hang | unload only |
| 5 | open | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_CopyBufinfoFromUsr warns on an oversized RAW u32ContentSize then returns MI_SUCCESS | leak | error path |
| 5 | open | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap returns the unchanged MI_SUCCESS (ret) when mi_sys_mma_allocator_create fails | leak | error path |
| 5 | open | `mi_sys/mi_sys_impl_2.inc` | _MI_SYS_IMPL_GetDircetOutputPortBuf leaks pBufAllocation when mi_sys_create_bufref fails | leak | error path |
| 5 | open | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_DoDirectBufTask only frees pstDirectBufInfo and decrements atomDoDirectCnt for the blocking case; non-blocking early-error exits leak both | leak | error path |
| 5 | open | `mi_sys/mi_sys_log_impl.c` | `MI_SYS_LOG_IMPL_PrintLogToBuf` passes the untruncated vsnprintf length to `WriteBuf`, so a message over 255 chars copies stack bytes past the 256-byte `logStr` into the udisk log | wrong data | debug proc only |
| 5 | open | `mi_sys/mi_sys_log_impl.c mi_sys/mi_sys_log_impl.c` | `_MI_RingBuffer_WriteBuf`: in the rewound case that would overrun the reader it moves `u32ReadAddr` forward and returns NOBUF without writing (message dropped, unread data discarded); in the non-rewound wrap case it copies the second chunk to offset 0 without checking `u32ReadAddr`, overwriting unread log data | wrong data | debug proc only |
| 5 | open | `mi_sys/mi_sys_mma_heap_impl.c` | `mi_sys_mma_allocator_create` frees the allocator when `mi_sys_init_chunk` fails but not `pstMmaMmuInfo`, and leaves `g_mmuMmaEnable` set with the MMU enabled | leak | error path |
| 5 | open | `mi_sys/mi_sys_mma_heap_impl.c` | `mi_sys_mma_allocator_on_release` frees the allocator without freeing `pstMmaMmuInfo` or resetting the MMU state | leak | unload only |
| 5 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | `mi_sys_setMiuProtectMMa` lets `miuBlockIndex == -1` (range not found with flag 0, or no idle block) past the `> 31` check into `mi_sys_SetMiuProtect` as 255, which returns a raw -4 instead of an MI error code | wrong data | error path |
| 5 | open | `mi_sys/mi_syscfg_mmap.c` | `MI_SYSCFG_SetMemory` ignores the `kstrtou32` results, so a malformed field takes the previous field's value | wrong data | error path |
| 6 | open | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_CommonClearCmd` tests `procIntfParam->addDevfun` but calls `clearDevCmdfun`; harmless today because the only registered table sets both | cosmetic | dead code |
| 6 | open | `mi_sys/drv_proc_ext_k.c mi_sys/drv_proc_ext_k.c` | Both `MI_SYS_BufQueueStatus_IMPL_ProcRead` headers pass one more string than the format has `%s`, so the last column title is dropped and the columns are misaligned | cosmetic | debug proc only |
| 6 | open | `mi_sys/mi_sys_hw_timer.c` | _MI_SYS_IMPL_InitHwTimer "resource start address" error prints stale g_pstHwTimerInfo->base instead of pResource->start | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_ChnInputPortPutBuf writes bufinfo.u32SequenceNumber twice (4860, 4861); same dead double-store in the user-picture worker at 4940/4941 | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_impl.c` | MI_SYS_IMPL_SetChnMMAConf "ModuleId:%d ChnId:%d" messages (4416, 4438) have no trailing newline | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_impl.c` | release-port error messages print "%ul" (literal l after the number) at lines 2357 and 2371 | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_impl.c` | mi_sys_outputtaskinfo_cachep is created with the input cache name "mi_sys_internal_inputtaskinfo_cachep" | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_impl.c` | log typos kept: _MI_SYS_IMPL_DupBufrefIntoInjectQueue "into_BindIn_queue no mem!" (2562/2598), UserGetInputPortBuf "is diabled" (3206), "Faild in[%d]n" missing backslash in mi_sys_impl_2.inc:3656 | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_MmaHeapInit prints 64-bit reserved_start with %p after casting to (unsigned long), truncating on 32-bit | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_impl.c` | _MI_SYS_IMPL_MmapToUserVirAddr "failed to map va for pid %d" passes no argument for the %d | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_impl.c` | DeInitInputPort (1393), DeInitOutputPort (1448) and FreeUsrProcessBufById (4742/4746) error prints pass the whole stChnPort struct by value to a %d | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_impl_2.inc` | debug prints with wrong/missing args: line 12432 (4089) has 6 conversions and 5 args, 12725/12736 (4313/4319) omit the "total pending task%d" arg, 12370 (4038) prints eModuleId where text says dev%d | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_FreeMmaHeap prints mma_config[i].size and __va(reserved_start) at 5019 after zeroing both at 5016/5017 | cosmetic | debug proc only |
| 6 | open | `mi_sys/mi_sys_impl_2.inc` | MI_SYS_IMPL_GetOutputPortSidebandMsg warning at 1594 prints u64SidebandMsg which was just set to 0 at 1581 | cosmetic | normal use |
| 6 | open | `mi_sys/mi_sys_inferenceGraph.c` | _MI_SYS_DEBUG_GetChnPassFillColor computes `g` but never uses it and prints `b` for both the green and blue components | cosmetic | debug proc only |
| 6 | open | `mi_sys/mi_sys_internal_ring_pool_utility.c` | `_MI_SYS_IMPL_DumpRecordInfo` prints the 64-bit `bEndOfStream` with `%u` | cosmetic | error path |
| 6 | open | `mi_sys/mi_sys_log_impl.c` | `g_debugLevelName` has "KMSG" and "API" swapped relative to `MI_DBG_LEVEL_e` (API=3, KMSG=4), so the log proc shows wrong level names | cosmetic | debug proc only |
| 6 | open | `mi_sys/mi_sys_log_impl.c mi_sys/mi_sys_log_impl.c` | `MI_SYS_LOG_IMPL_ProcWrite`: "help" prints usage and then falls through into parsing, which logs "string is unkown!"; two paths return the raw `count` instead of the clamped `len` | cosmetic | debug proc only |
| 6 | open | `mi_sys/mi_sys_mma_miu_protect_impl.c` | The `mi_sys_SetMiuProtect` log format has no `%d` for block_id, so `flag:` prints the block id | cosmetic | normal use |
| 6 | open | `mi_sys/mi_syscfg_config.c` | `MI_SYSCFG_SetupIniLoader` loops `argc < 4` and prints `argv[3]`, which is NULL (printed as "(null)") | cosmetic | normal use |
| 6 | open | `mi_sys/mi_syscfg_mmap.c` | The `MI_SYSCFG_SetupMmapLoader` log labels the value "default_config_path" but prints the path with "/config_tool" already appended | cosmetic | normal use |
| 2 | fixed | `mi_sys/drv_proc_ext.c`, `mi_sys/mi_sys_impl.c` | `_MI_SYS_IMPL_Proc_RemoveDev` removes the file of a device under the lock that a command written to it needs, and `MI_SYS_IMPL_UnRegisterDev` adds the lock of the device list: both wait for ever, and so does every later open and close of a device | hang | writing to the file while a program stops |
| 3 | fixed | `mi_sys/drv_proc_ext_k.c` | `_MI_SYS_IMPL_Common_RegProc` sets the device after the file was made: a read in that moment uses the freed device that had the place before | crash | reading the file while a program starts |
| 4 | fixed | `mi_sys/drv_proc_ext.c` | with two buffer dumps on one device only the first is told to stop when the device closes: the close waits for ever | hang | debug proc only |
| 4 | fixed | `mi_sys/mi_sys_buf_mgr.c` | clearing the padding of a frame uses the mapping without a check | crash | error path |

## mi_venc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_GetAvailableCustomMap` calls `CamOsTsemUp(&semLock)` in the wait branch on every loop iteration but never takes the lock again, so the next pass (and the success branches) release a semaphore that is not held | crash | normal use |
| 2 | fixed | `mi_venc/mi_venc_impl.c` | `_MI_VENC_AllocSmoothWindowInfo` memsets `pau32SmoothWindowValue` without checking the `CamOsMemAlloc` result | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl.c` | `_MI_VENC_DequeueInputTask` on HW reset failure sleeps 500 ms and `goto drop`, which re-runs `mi_sys_RingPool_CancelUnFinishedTailRecord` on the already cancelled record; that fails and hits `MI_VENC_BUG_ON(7194)` | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl.c` | `_MI_VENC_ValidateResolution` checks only the width against the channel max (`u32W > u32MaxW`), so a height larger than `u32MaxPicHeight` is accepted while buffers are sized from the max resolution | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl.c` | `_MI_VENC_IsFrameLost` divides by the module parameter `frm_lost_win` before the `frm_lost_win == 0` guard a few lines later | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_DequeueInputTask` jumps to `drop` while `pstTaskInfo` is still NULL when the channel is stopped and then does `CamOsTimerModify(&pstTaskInfo->monitor_timer)`/cancel on `pstTaskInfo->handle`; `_MI_VENC_CheckInputTaskStatus` takes `CAM_OS_LIST_FIRST_ENTRY` without checking the list is non-empty and writes `eBufState` through it on the stopped path | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_FindChnIdByInOutAddr` logs "output addr is zero" but then falls through to the not-found dump and `MI_VENC_BUG(4608)` from the ISR | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_CreateChn` memsets `pstTaskInfoPool` straight after `CamOsMemAlloc` without a NULL check | crash | error path |
| 2 | fixed | `mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_StartRecvPicEx` clears `bAllocBuffer` before the later checks; when a later step fails the `fail:` path frees the ring pool and channel memory but leaves `bAllocBuffer` FALSE, so the next start skips allocation and streams on freed/zeroed buffers | crash | error path |
| 2 | fixed | `mi_venc/venc_ioctl.c mi_venc/venc_ioctl.c mi_venc/venc_ioctl.c` | The RingPool ioctls (`GetRingPoolInfo`, `GetHeadRecord`, `ReleaseHeadRecord`) cast the user-supplied `hHandle` straight to a kernel `MI_SYS_RINGPOOL_HANDLE` and dereference it (mi_sys only BUG_ONs on a bad magic) | crash | error path |
| 3 | fixed | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_ConvertRc` H264VBR and H265VBR cases never copy `u32StatTime` into the MHAL RC struct, so VBR always runs with StatTime 0 (CBR/AVBR copy it) | wrong data | normal use |
| 3 | fixed | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_OnPreProcessInputTask` treats an input frame as same-resolution when either the aligned width or the aligned height matches (`\|\|`), so a height-only (or width-only) change is never applied | wrong data | normal use |
| 4 | open | `mi_venc/file_access.c` | `_MI_VENC_MapMemToFile` adds the `vfs_write` return to `readSize` in a `while (readSize < u32Size)` loop, so a negative error (e.g. ENOSPC) loops forever | hang | debug proc only |
| 4 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_ConfigInstance` skips setting resolution and RC when `_MI_VENC_ConvertRc`/`_MI_VENC_GetRcIdx` fail but carries on to SetProfile and returns success | wrong data | error path |
| 4 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_SetRefParam` on any failure destroys the channel via `MI_VENC_IMPL_DestroyChn` and returns that result (normally success), so the caller continues configuring a destroyed channel and the user sees success | wrong data | error path |
| 4 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_HandleIsr` and `_VENC_Codec_IsrHandle` write through the buf-full record from `CamOsMemAlloc` without a NULL check (only when `dump_out` is active) | crash | debug proc only |
| 4 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | Many venc debug-proc handlers (`ProcDumpInBig`, `ProcDbgSupFrm`/`DbgFrmLost`/`DbgGetStream`, `ProcSetSrchWin`, `ProcEnableRunSh`, `ProcEnableRecover`, `ProcForceReset`, `DebugSedInfo`, `DebugSramInfo`) read `argv[1..3]` without checking `argc`; mi_sys passes an uninitialised `pu8Argv[20]`, so too few arguments dereference stack garbage. `DebugSramInfo` also falls through to parsing after printing help | crash | debug proc only |
| 4 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_StartRecvPicEx` only warns when `mi_sys_EnableInputPort`/`EnableChannel` fail, then sets `bStart = TRUE` and returns that error code | wrong data | error path |
| 4 | open | `mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_SetRoiCfg` alignment check joins the four rect members with `&&`, so an ROI is rejected only when all four are misaligned | wrong data | error path |
| 4 | open | `mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_StartRecvPicEx` ring-mode errors (input source not set, ring height 0, coherence check) `goto fail` with `s32Ret` still `MI_SUCCESS`, so the call reports success while the channel is not started | wrong data | error path |
| 5 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcDumpDram` input-yuv dump sets `phyAddr = 0, u32BufSize = 0` and maps/dumps/unmaps that, so the dump is always empty and `mi_sys_UnVmap` is called on the failed map | wrong data | debug proc only |
| 5 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_FreeCustMap` returns on the first `mi_sys_PrivateDevChnHeapFree` error after already unmapping `pVirAddr`, leaving stale `pVirAddr`/`phyAddr` and the second map unfreed | leak | error path |
| 5 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_AllocBuf` returns `MI_ERR_VENC_NOTREADY` for every failure, including allocation failures | wrong data | error path |
| 5 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_SetChnConfig` treats a `_MI_VENC_SetVui` failure as non-fatal but leaves its error in `s32Ret` (returned when the channel is not started) and never clears `bSetVui`, so VUI is re-applied on every later config | wrong data | error path |
| 5 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_OnDumpDevAttr` fills `bUsed[]` only when show_all is set (so `show_all 0` prints no rows), and indexes the 3-entry `astMHalDevConfig[i]` with the device id (8 for JPEG) when computing the MbRate percentage | wrong data | debug proc only |
| 5 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcDropOut`/`ProcDropIn` leave `s32ChnId` uninitialised when `ProcDbgfsInt` returns without setting it (`-g`/`get` or a non-number), then range-check and apply the drop flag to whatever channel the garbage selects | wrong data | debug proc only |
| 5 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcFlowStat` passes `pstProcDbgGetStream` instead of `pstProcFlowStat` to both `ProcDbgfsInt` calls and copies `u32EnableFlowStat` into the channel even when the second call returned without setting it | wrong data | debug proc only |
| 5 | open | `mi_venc/mi_venc_impl_2.inc` | `_MI_VENC_StopMiDevice` overwrites `s32Ret` for every channel and returns only the last call's result, and clears `bStart` even after the retries ran out with channels still busy | wrong data | error path |
| 5 | open | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_ApplyCustomMap` only logs an invalid `phyAddr` and returns `MI_SUCCESS` | wrong data | error path |
| 5 | open | `mi_venc/venc_ioctl.c mi_venc/venc_ioctl.c mi_venc/venc_ioctl.c` | The stub ioctls `RingPool_GetFreeSpace`, `RingPool_AppendTailRecord` and `RingPool_UnFinishTailRecord` return raw `E_MI_ERR_FAILED` (31) instead of an `MI_ERR_VENC_*` code | wrong data | error path |
| 6 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_UpdateRecordMinAllocSize` leaves `u32BlockHeight = 0` for unknown codec types and divides by it; channel types are validated at create | crash | dead code |
| 6 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_OnUnBindOutputPort` DBG_ENTER format has 15 `%u` but only 10 arguments | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_SetChnConfig` "failed to config instance err:0x%x" passes no argument for `err:0x%x` | cosmetic | error path |
| 6 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_OnDumpChannelAttr` prints a literal 0 in the "State" column | cosmetic | debug proc only |
| 6 | open | `mi_venc/mi_venc_impl.c` | `_MI_VENC_OnPreProcessInputTask` sram-info message labels `phyInputYUVBuf1` (luma) as "Chrome buffer" and `Buf2` as "Luma Buffer" | cosmetic | debug proc only |
| 6 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_SetRcParam`: the MJPEG SetParam failure prints "get param err", and the unsupported-mode warning passes an extra `u32DevId` so the RC mode prints the device id | cosmetic | error path |
| 6 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_ProcSetSrchWin` "chn%u set H26x Inter Pred err:0x%x" passes only `s32Ret` (no channel) and lacks a trailing newline | cosmetic | debug proc only |
| 6 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `_MI_VENC_OnPreProcessInputTask` debug prints pass `bWaitVCodecReset` twice; the second was meant to be `bWaitVCodecPreReset` | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | Ungated `printk(KERN_DEBUG ...)` calls in the custom-map release path and the hang-recover path bypass the venc debug level | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c` | `ProcDumpIn`/`ProcDumpOut`/`ProcDumpInBig`/`ProcDumpDram`/`ProcDumpCustMap` print the uninitialised `s32ChnId` in their sscanf-failure message | cosmetic | debug proc only |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MHAL_VENC_GetParam` checks `pstDrv->SetParam` but then calls `pstDrv->GetParam`; all three drivers set both, so it cannot fault today | crash | dead code |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MHAL_VENC_CreateDevice` dereferences `pstDevRes->apstDrv[eDevType]` without the NULL check the sibling wrappers have; the only caller sets it first | crash | dead code |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `_MI_VENC_CreateMhalDevice` returns silently when setting `E_MHAL_VENC_ISR_CB` fails (the reset-callback failure next to it logs and goes to EXIT) | cosmetic | error path |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `_MI_VENC_CreateDevice`/`_MI_VENC_DestroyDevice` print "Create mhal dev%u" / "Unable to ... mhal dev%u" with the device type (`eDev`) instead of the device id | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_InitDev` guards with `_eCurrChipIdx > E_MI_SYS_CHIP_IDX_P3`, but `_stDevArray` has only `E_MI_SYS_CHIP_IDX_P3` entries; unreachable because Init never selects P3 and leaves MAX on unknown chips | crash | dead code |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_StopRecvPic` jumps back to `check_again` (inside the `pstDevRes && hMiDev` block) even when there is no device, which would call `mi_sys_GetChnBufInfo` on NULL; a started channel always has a device | crash | dead code |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_CreateChn` DBG_DEBUG(11417) prints `pstChnRes->u32ChnId` before it is assigned (always 0) | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_SetCrop` DBG_ENTER format "chn%u bEnable stRect:(%u %u %u %u)" has 5 conversions for 6 arguments, so every rect value is shifted | cosmetic | normal use |
| 6 | open | `mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_SetRoiCfg` pre-I6E branch swaps the absolute/relative QP messages and the ranges they print; not reached on M6 | cosmetic | dead code |
| 6 | open | `mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl.c mi_venc/mi_venc_impl_2.inc mi_venc/mi_venc_impl.c` | Misspelt/ill-formed log strings: "destroy chu%u", "higer", "dismatched", "mi_sys_RingPool_CannelUnFinishedTailRecord" (5 sites), "chn% u32Index" in SetRoiCfg ENTER/EXIT, and `_MI_VENC_AppendSmoothWindowValue` trace without `\n` | cosmetic | normal use |
| 2 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_SetMaxStreamCnt` accepts counts below 2, which only the library refuses; with 0 the first start of the channel ends in BUG() | crash | bad argument |
| 3 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_DestroyChn` waits for pictures the application still holds, gives up after a second and leaves the channel; the next recording on it gets no pictures | no pictures | channel destroyed with a picture held |
| 3 | fixed | `mi_venc/mi_venc_impl_2.inc` | `MI_VENC_IMPL_StopRecvPic` disables the ports before it returns busy; `MI_VENC_IMPL_StartRecvPicEx` then only finds the channel started and returns success with the ports off | no pictures | start after a stop with a picture held |
| 4 | fixed | `mi_venc/mi_venc_impl.c` | `_MI_VENC_DequeueInputTask` adds the time of pictures that were dropped or cut off by the time limit to the smoothed encoding time, and the limit is twice that value | a stalled encoder is noticed later each time | source below 8 fps, error path |

## mi_vif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_Insmod` memsets `g_u32DevNeedUsePipeId` to 0xff at module init, after insmod parameters were applied (the initializer at 216 only covers entry 0); effect: the `g_u32DevNeedUsePipeId` insmod parameter is silently ignored | wrong data | normal use |
| 3 | fixed | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_EnableDev` sets `eCallBackEvenType` to FIFO_FULL inside the stitch loop and never resets it; effect: the second stitched device registers `FrameStartCallback` on the FIFO-full event and gets no frame-start callback | wrong data | normal use |
| 3 | fixed | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_CreateDevGroup` gives every stitched sub-group the pipe id `g_u32DevNeedUsePipeId[GroupId * 4]` of the main group; effect: sub-devices request the main device's pipe | wrong data | normal use |
| 3 | fixed | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_SetDevAttr` stitched branch stores the main `DevId` as each sub-device's `u8DevId` (used for the group lookup in ISR/Enqueue/DumpFrame) and does not ALIGN_DOWN the input width to 2 as it does X/Y/height (3329); effect: sub-devices resolve to the main device's group and an odd width reaches MHal | wrong data | normal use |
| 3 | fixed | `mi_vif/mi_vif_impl.c` | `_MI_VIF_IMPL_EnqueueOutputTask` multiplane branch reads the buffer height from `stFrameData.u16Height` (union alias of plane 0) while width/stride/address come from `stSubPlanes[u8BufferId]`; effect: wrong content height for planes other than 0 | wrong data | normal use |
| 4 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_IMPL_ProcEnVifPort` checks `argc < 3` but reads `argv[3]`, `ProcCfgVifPort` checks `argc < 9` but reads `argv[9]` (2617), `ProcFroceFifoFullCallBack` checks `argc < 2` but reads `argv[2]` (2758); `SetDevInitAtom`, `SetVifTimer` and `EraseBuffer` (2463, 2487, 2521) read argv with no argc check; effect: uninitialised `pu8Argv[]` entries dereferenced | crash | debug proc only |
| 4 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_IMPL_SetVifTimer` and `_MI_VIF_IMPL_EraseBuffer` (2527) index `stGroupRes[group].stDevRes[u32VifDev]` with the full device id instead of `u32VifDevIdInGroup`; effect: for dev >= 4 writes past the group's device array | crash | debug proc only |
| 4 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_IMPL_ProcDumpFrame` strcpys the proc argument into `s8DumpPath[128]` with no length check and no dev/port range check; effect: overflow of the port debug info from a long path | crash | debug proc only |
| 5 | open | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_EnableDev` returns bare `E_MI_ERR_FAILED` (31), as do CheckGroupAttr/DisableDev (3574) and OnPollingAsync bare `E_MI_ERR_CHN_NO_CONTENT` (2082); effect: non-module error codes | wrong data | error path |
| 5 | open | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_Query` returns success (s32Ret 0) when the device or port is disabled, leaving `pstStat` unfilled; effect: caller reads uninitialised stats | wrong data | error path |
| 5 | open | `mi_vif/mi_vif_impl.c` | `MI_VIF_IMPL_DestroyDevGroup` returns only the result of the last `mi_sys_UnRegisterDev` call; effect: an earlier unregister failure is masked | wrong data | error path |
| 5 | open | `mi_vif/mi_vif_impl.c` | `_MI_VIF_IMPL_DumpFrame` dumps plane 0's address and size `u8SubPlaneNum` times, and in HDR mode halves `u16Height` again on every loop pass (744); effect: wrong dump content and file names | wrong data | debug proc only |
| 6 | open | `mi_vif/mi_vif_impl.c` | Wrong log arguments in mi_vif: Query "pipe%d port %d" has no arguments; ProcFroceFifoFullCallBack usage line "devid %d, cnt %d" has none (2753); Enqueue prints the never-assigned local `u8DevId` (1252, 1373); OnHelp documents `ptsth [devid portid ptsmax ptsmin]` but the code takes min then max (2401) | cosmetic | error path |

## mhal/aio

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/aio/drv/src/linux/drv_audio_api_linux.c` | `DrvAudApiDtsInit` tests `of_clk_get()` against NULL instead of `IS_ERR`, so a missing clock passes an `ERR_PTR` to `CamClkPrepareEnable` and `clk_put` | crash | error path |
| 2 | fixed | `mhal/aio/hal/mercury6/src/hal_audio.c` | `HalAudDigMicSetGain` stores into `_gnDmicGain[ch]` before validating `ch` (S8, array of 4), so a bad channel writes out of bounds | crash | error path |
| 3 | fixed | `mhal/aio/drv/src/common/drv_audio.c, mhal/aio/drv/src/common/drv_audio.c, mhal/aio/drv/src/common/drv_audio.c` | `_AudDmaRdCopyI32`, `_AudDmaRdCopyN32` and `_AudDmaWrCopyN32` are empty stubs returning 0, so 32-bit interleaved playback and 32-bit non-interleaved playback/capture move no data although `MHAL_AUDIO_ConfigPcmOut` accepts 32-bit | wrong data | normal use |
| 3 | fixed | `mhal/aio/drv/src/linux/drv_audio_api_linux.c` | `DrvAudApiDtsInit` never calls `of_node_put` on the node from `of_find_compatible_node` | leak | normal use |
| 3 | fixed | `mhal/aio/hal/mercury6/src/hal_audio.c` | `HalAudDmaSineGen` writes value 1 under mask 0x1000 for WRITER1/WRITER2 (also 0xEC), so the writer-path select bit is never set and the test tone goes to the reader path | wrong data | normal use |
| 3 | fixed | `mhal/aio/hal/mercury6/src/hal_audio.c` | `HalAudDmaSetRate` WRITER2 branch programs the DEC1 gain offset (as WRITER1 does) instead of DEC2, so DEC2 is never compensated and WRITER2 rate changes clobber WRITER1's DEC1 offset | wrong data | normal use |
| 3 | fixed | `mhal/aio/hal/mercury6/src/hal_audio.c` | `HalAudDpgaSetGainFading` only prints for ADC/AEC1/DEC1/DEC2 but still writes with `nBank` uninitialised and `nAddr` 0, clobbering an arbitrary audio register; it also continues after rejecting `nFading > 7` | wrong data | normal use |
| 3 | skipped (sense of BANK3 0x04 bit 1 is unknown (no register map); the enable path already writes 0 and works, a wrong guess would change it) | `mhal/aio/hal/mercury6/src/hal_audio.c` | `HalAudDigMicEnable` ignores `bEn` and always writes 0, so enable and disable do the same thing | wrong data | normal use |
| 4 | open | `mhal/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_GetPcmOutStartPts` copies the uninitialised `u64TempPts` to the caller when `DrvAudGetStartPts` fails | wrong data | error path |
| 4 | open | `mhal/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_ConfigI2sIn` falls through the `eMode` switch's `default: break` and programs I2S with `tI2sCfg.eMode`/`eMsMode` uninitialised (ConfigI2sOut rejects the same input) | wrong data | error path |
| 5 | open | `mhal/aio/drv/src/common/drv_audio.c` | `DrvAudOpenDma` returns FALSE on IRQ-request failure or an unknown sample rate but keeps `pPrivateData` allocated (and the IRQ registered), so a retry leaks and double-registers | leak | error path |
| 5 | open | `mhal/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_ConfigPcmOut` returns +3 for an unsupported bit width where every other error returns -1, so `< 0` checks treat it as success | wrong data | error path |
| 6 | open | `mhal/aio/drv/src/linux/drv_audio_api_linux.c, mhal/aio/hal/mercury6/src/hal_audio.c, mhal/aio/hal/mercury6/src/hal_audio.c, mhal/aio/drv/src/linux/audio_proc.c` | Log text in aio: a failed padmux property read prints "Failed to gpio_request"; `HalAudDmaSetPhyAddr` prints `nBufSize` as "eDmaChannel"; `HalAudDpgaSetGainFading` prints `eDpga` as "nFading"; the proc write handlers use `printk` with no level and a bare ": " prefix | cosmetic | error path |

## mhal/cmdq_service

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/cmdq_service/drv/src/mhal_cmdq.c, mhal/cmdq_service/drv/src/mhal_cmdq.c` | `MHAL_CMDQ_GetSysCmdqService` dereferences `pCmdqPriv` after `MDrvCmdqInit` returned NULL, and the BufferDirectMode variant returns a service whose `pCtx` is NULL | crash | error path |
| 3 | skipped (field layout of CMDQ_Poll_Ratio_Wait_Time is not known from the tree or any reference source; changing it alters every CMDQ poll's timing on the working path without a way to verify) | `mhal/cmdq_service/hal/mercury6/src/hal_cmdq.c` | `HAL_CMDQ_Set_Ratio` ORs the raw ratio into the same bits `HAL_CMDQ_Set_Timer` uses (`MDrvCMDQSetTimerRatio(.., 0xFF, 0xF)`), so the poll ratio is never programmed as a separate field | wrong data | normal use |
| 4 | open | `mhal/cmdq_service/drv/src/drv_cmdq.c` | `MDrvCmdqPrintfCrashCommand` indexes `_MDrvCmdqCMDStr[5]` with an unchecked 0..15 command nibble and prints it with `%s` | wrong data | error path |
| 4 | open | `mhal/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqStatProcWrite` uses the user-supplied engine index without a bounds check, then calls `DrvCmdqStatClear` with the out-of-bounds entry's id | crash | debug proc only |
| 5 | open | `mhal/cmdq_service/drv/src/drv_cmdq.c` | `MDrvCmdqInit` returns NULL on the IRQ-number failure without `_MdrvDeInitCmdqPrivData`, so the slot stays `bUsed` (later inits fail with "have allocated") and its mutex is never destroyed | leak | error path |
| 5 | open | `mhal/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqStatProcShow` never resets `nCmdCntAccumulate` between engines, so later engines are wrongly reported as "Buffer has been overwritten" | wrong data | debug proc only |
| 5 | open | `mhal/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqProcInit` error path starts by removing the entry that just failed to be created and never removes `dbglvl` or the `cmdq` directory | leak | error path |
| 6 | open | `mhal/cmdq_service/hal/mercury6/src/hal_cmdq.c, mhal/cmdq_service/drv/src/linux/cmdq_proc.c, mhal/cmdq_service/drv/src/drv_cmdq.c` | Log text in cmdq: `HAL_CMDQ_Print_All`/`CmdqDumpHalRegProcShow` print `CMDQ_dummy` twice; the engdump "miu" column prints `nCmdqRiuBase`; " cmdq write >= cmdq end(0x%08x-0x%08x)" has no arguments | cosmetic | debug proc only |
| 6 | open | `mhal/cmdq_service/hal/mercury6/src/hal_cmdq.c, mhal/cmdq_service/hal/mercury6/src/hal_cmdq.c, mhal/cmdq_service/hal/mercury6/src/hal_cmdq.c` | `HAL_CMDQ_Skip_Commands` third test `skipbits & 0x3` is unreachable so bit 2 sets 0x88 (no callers); `HAL_CMDQ_Clear_TiggerBusIrq` reads `CMDQ_Trig_Mode` instead of the clear register (callers pass 0xFFFF so the low half is right anyway); `HAL_CMDQ_Set_Offset_Pointer` writes the end pointer (no callers) | cosmetic | dead code |

## mhal/csi

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `mhal/csi/hal/mercury6/src/hal_csi.c` | `HalCsiAna4Lane_SkipHsInHSRXMode` ignores its `csi_rx_clk_skip_ns`/`csi_rx_data_skip_ns` arguments and always writes 0x13, so the per-sensor skip values passed through `SetCSI_clk_data_skip` -> `Drv_CSISetClkDataSkip` never reach the 4-lane PHYs (the 2-lane variant uses the arguments) | wrong data | normal use |
| 5 | open | `mhal/csi/drv/src/linux/drv_csi_module.c` | `mstar_csi_init`: when driver registration fails it allocates a chrdev region (leaked) and returns 0 (success); on success it never allocates `dev_no`, so `csi_probe` creates the sysfs device with devt 0 | leak | error path |
| 6 | open | `mhal/csi/drv/src/linux/drv_csi_module.c` | `csi_create_bin_file` overwrites the first `CamDeviceCreateFile` result, so only the second create's error is returned (callers ignore it) | cosmetic | error path |
| 6 | open | `mhal/csi/hal/mercury6/src/hal_csi.c` | `HalCsiAna4Lane_UlpsSetting` always uses `g_ptDPHYAna4Lane[0]` and ignores `id`; no caller | wrong data | dead code |

## mhal/disp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/disp/hal/mercury6/src/hal_disp_clk.c` | `HalDispClkSetMergeOdClk` dereferences `pvClkGpCtrl[HAL_DISP_DEVICE_ID_1]` without a NULL check; it is NULL until device 1 is created, yet MOP merge (more than two video layers bound to a device) calls it | crash | normal use |
| 2 | fixed | `mhal/disp/drv/disp/src/drv_disp_ctx.c` | `DrvDispCtxInit` sets `gbDispCtxInit = TRUE` even when a container allocation failed, so later calls return TRUE with NULL containers that are then dereferenced | crash | error path |
| 2 | fixed | `mhal/disp/drv/disp/src/drv_disp_ctx.c` | `_DrvDispCtxInitHalHwContain` memsets `pstHalHwContain` even when its allocation returned NULL | crash | error path |
| 2 | fixed | `mhal/disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqEnable` DMA branch prints `gstDispIrqCfg[pstDevContain->u32DevId]` while `pstDevContain` is still NULL, and both branches ignore a failed GET_ID ioctl (unbound DMA) and index `gstDispIrqCfg[]` with an uninitialised `u8Idx` | crash | error path |
| 2 | fixed | `mhal/disp/hal/mercury6/src/disp_hpq/hal_disp_hpq_if.c` | `MDrv_PQ_InitSourceTypeTable` passes size 48 for the 6-byte stack buffer `u8SourceInfoBuf`, so a PQ bin whose source-info table has more than 6 registers overflows the stack | crash | error path |
| 2 | fixed | `mhal/disp/hal/mercury6/src/hal_disp_if.c, mhal/disp/hal/mercury6/src/hal_disp_if.c` | `_HalDispIfGetInfoRegFlip` and `_HalDispIfGetInfoRegWaitDone` print `pstCmdqCtx->s32CmdqId` in the branch where `pstCmdqCtx` is NULL | crash | error path |
| 3 | fixed | `mhal/disp/hal/mercury6/src/disp_hpq/drv_disp_hpq_bin.c` | `MDrv_PQBin_DumpTable` C_SRAM3 case compares against `u16SRAM3Table` but stores into `u16CSRAM3Table`, so the C_SRAM3 table is reloaded or skipped based on the wrong cache | wrong data | normal use |
| 4 | open | `mhal/disp/drv/disp/src/linux/drv_disp_os.c` | `DrvDispOsParsingTxt` (reached from the `pq` sysfs store with a file name) copies each line with `strlen` into the 1024-byte stack buffer `LinePattern` without a bound | crash | debug proc only |
| 5 | open | `mhal/disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqGetIsrNum` returns 1 (success) with IRQ 0 when the DMA GET_ID ioctl fails | wrong data | error path |
| 5 | open | `mhal/disp/drv/disp/src/linux/disp_module.c` | `_DrvDispModuleInit` ignores the `alloc_chrdev_region` result and only does `cdev_init`/`cdev_add` when the class already existed | leak | error path |
| 5 | open | `mhal/disp/hal/mercury6/src/hal_disp_if.c, mhal/disp/hal/mercury6/src/hal_disp_if.c, mhal/disp/hal/mercury6/src/hal_disp_if.c` | `_HalDispIfGetInfoDeviceInit`, `_HalDispIfGetInfoDeviceDeInit` and `_HalDispIfGetInfoDmaInit` leave `enRet` OK after the "UnSupport Cmdq Id"/"Get Cmdq Id Fail" errors, so the Set step still runs | wrong data | error path |
| 5 | open | `mhal/disp/hal/mercury6/src/hal_disp_mop_if.c` | The MOP input-port GetInfo checks use `u32PortId > E_HAL_DISP_MOPG_ID_NUM` (also at the other four `> E_HAL_DISP_MOPG_ID_NUM` checks), so port 16 passes the query and the Set step silently does nothing | wrong data | error path |
| 5 | open | `mhal/disp/hal/mercury6/src/hal_disp_utility.c` | `_HalDispUtilityReadBankCpyToBuffer` debug dump reads `pu8RegBuf[idx*4+1]` for idx up to 0x7F, past its 256-byte bank slot (and past the buffer for the last bank) | wrong data | debug proc only |
| 6 | open | `mhal/disp/drv/disp/src/drv_disp_ctx.c` | `_DrvDispCtxDeInitDmaContain` clears `bInputPortUsed[i]` instead of `bDmaUsed[i]`; no visible effect because `DrvDispCtxInit` memsets the table | cosmetic | error path |
| 6 | open | `mhal/disp/drv/disp/src/drv_disp_if.c, mhal/disp/drv/disp/src/drv_disp_if.c` | `_DrvDispIfSetClkOn`/`_DrvDispIfSetClkOff` print `"%s %s, Allocate Memory Fail"` with the line number in the second `%s` (kernel 4.9 prints "(null)" for values below PAGE_SIZE, so no oops) | cosmetic | error path |
| 6 | open | `mhal/disp/drv/disp/src/linux/drv_disp_os.c` | `DrvDispOsGetFileSize` ignores a failed `kern_path` and calls `vfs_getattr` on an uninitialised path; its only caller opened the file first | crash | dead code |
| 6 | open | `mhal/disp/hal/mercury6/src/disp_hpq/drv_disp_hpq_bin.c` | `MDrv_PQTextBin_Parsing` header test (`x != a \|\| x != b`) is always true, so it always prints "PQ Parsing Fail" and returns FALSE; the function has no callers | cosmetic | dead code |
| 6 | open | `mhal/disp/hal/mercury6/src/disp_hpq/hal_disp_hpq_main.c, mhal/disp/hal/mercury6/src/disp_hpq/hal_disp_hpq_main.c` | `Hal_PQ_set_sram_icc_crd_table` error messages omit `__FUNCTION__`/`__LINE__`, so `%s` gets the small enum value (prints "(null)" on 4.9, no oops) | cosmetic | error path |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_if.c, mhal/disp/hal/mercury6/src/hal_disp_if.c, mhal/disp/hal/mercury6/src/hal_disp_if.c` | Log text in hal_disp_if: `_HalDispIfGetInfoPqSet` passes one argument for two conversions and has no `\n`; the gamma check is `!= 33` but says "not 32"; `_HalDispIfGetInfoRegAccess` prints the cmdq id as the access mode | cosmetic | error path |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_mop.c` | `_HalDispMopgGwinRegBkMap` returns MOP0's BK01 bank for an invalid gwin id on MOP1 (only reachable with an id the callers already reject) | wrong data | dead code |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_picture_if.c, mhal/disp/hal/mercury6/src/hal_disp_mop_if.c, mhal/disp/hal/mercury6/src/hal_disp_mop_if.c, mhal/disp/drv/disp/src/drv_disp_if.c, mhal/disp/drv/disp/src/drv_disp_if.c, mhal/disp/drv/midisp/src/mhal_disp.c, mhal/disp/drv/midisp/src/mhal_disp.c` | Log text: typos "out of rage", "VidoeLayer", "Desstory", stray space after `\n`; the MOPS rotate path says "MOPG"; `MHAL_DISP_DeviceSetPqConfig` etc. say "Device DisplayInfo Fail" and `MHAL_DISP_InputPortSetCropAttr` says "InputPort Rotate Fail" (copy-paste) | cosmetic | error path |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_utility.c` | `_HalDispUtilityTransTypeToBank` has no `break` after the LPLL case and returns the HDMITX_ATOP bank; only the shadow-copy helpers use it and nothing reads that shadow slot | cosmetic | normal use |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_utility.c` | `HalDispUtilityInit` rejects only `u32CtxId > 3` for a 3-entry array and carries on after the error; current callers only pass 0..2 | crash | dead code |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_utility.c` | `HalDispUtilityW2BYTEMSKDirectCmdqWrite` RIU path prints the command address (0xFFFF02) as "DelayCmd [%d]" instead of the delay time | cosmetic | debug proc only |
| 6 | open | `mhal/disp/hal/mercury6/src/hal_disp_utility.c, mhal/disp/hal/mercury6/src/hal_disp_utility.c, mhal/disp/hal/mercury6/src/hal_disp_utility.c` | `HalDispUtilityAddWaitCmd`, `HalDispUtilityAddDelayCmd` and `HalDispUtilityW2BYTEMSKDirectCmdqWrite` dereference `pstCmdqCtx` before/despite their NULL check; callers never pass NULL | crash | dead code |

## mhal/divp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/divp/drv/src/v02/mhal_divp.c` | `MHAL_DIVP_DestroyInstance` reads `pDivpInst->u8ChannelId` after `CamOsMemRelease(pDivpInst)` (use after free) | crash | normal use |
| 3 | fixed | `mhal/divp/drv/src/v02/linux/drv_divp_os.c, mhal/divp/drv/src/v02/linux/drv_divp_os.c` | `DRV_DIVP_OS_GetIrqNum` and `DRV_DIVP_OS_ClkOff` always return FALSE, so `MHAL_DIVP_GetIrqNum` always fails although the IRQ number was written | wrong data | normal use |
| 5 | open | `mhal/divp/drv/src/v02/mhal_divp.c` | `MHAL_DIVP_ProcessDramData` returns 0xFF on failure instead of `MHAL_FAILURE` (-1) | wrong data | error path |
| 6 | open | `mhal/divp/drv/src/v02/linux/drv_divp_os.c, mhal/divp/drv/src/v02/mhal_divp.c, mhal/divp/hal/mercury6/src/hal_divp.c` | Log text in divp: the "Virtual IRQ" print lacks `__FUNCTION__` so `%s` gets the IRQ number; "Dev Id <%s>" passes an int (both print "(null)" on 4.9); the "too small with Rotate" message prints the maximum as the minimum | cosmetic | error path |
| 6 | open | `mhal/divp/drv/src/v02/linux/drv_divp_proc.c` | `/proc/divp/*` entries are created 0444 although they have write handlers (only root, via CAP_DAC_OVERRIDE, can write them) | cosmetic | debug proc only |

## mhal/earlyinit

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/earlyinit/drv/src/linux/earlyinit_module.c` | `ss_sensor_earlyinit_probe` uses the `kzalloc` result without a NULL check and ignores `misc_register`'s return | crash | error path |
| 4 | open | `mhal/earlyinit/drv/src/linux/earlyinit_module.c, mhal/earlyinit/drv/src/common/earlyinit_ut.c` | `sensor_earlyinit_fwrite` vmallocs the user buffer without a NULL check or NUL terminator and `sscanf("%s")`s it into the 32-byte stack `cmd`; `DrvEarlyInitUt` repeats the unbounded `%s` (also with "%s %u %u %u") | crash | debug proc only |
| 6 | open | `mhal/earlyinit/drv/src/common/earlyinit_ut.c` | `DrvEarlyInitUt` prints a microsecond difference (`_timeGetTime` returns us) labelled "ms" | cosmetic | debug proc only |

## mhal/ge

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c` | `MApi_GFX_TextOut_U02` var-width path dereferences `pGlyInfo` although `pfmt->pGlyphDispInfo` may be NULL (it is tested just above), and reads `pGlyInfo + 1` past the last glyph | crash | error path |
| 2 | fixed | `mhal/ge/drv/src/drv/drvGE.c` | `GE_TrapezoidOverlap` divides by `u16DeltaY`, which is 0 when Y0 == Y1; `MDrv_GE_BitBltEX_Trape` only rejects that for X-trapezoids | crash | error path |
| 2 | fixed | `mhal/ge/drv/src/linux/drv_ge_os.c` | `DrvDeOsSetClk` prints when `of_clk_get` fails but keeps using the `ERR_PTR` (`__CamClkGetHw`, set parent/rate, prepare/enable, `clk_put`) | crash | error path |
| 3 | fixed | `mhal/ge/drv/src/api/apiGFX.c, mhal/ge/drv/src/api/apiGFX.c` | `MApi_GFX_RectFrame` draws its top and left edges to `x + width` / `y + height`, one pixel past the rectangle | wrong data | normal use |
| 3 | fixed | `mhal/ge/drv/src/api/mapiGFX.c` | `Ioctl_GFX_GetInfo(E_GFX_GET_TAGID)` replaces the caller's pointer with a pointer to a local, so `MApi_GFX_GetTAGID` never writes `*tagID` | wrong data | normal use |
| 3 | fixed | `mhal/ge/drv/src/api/mapiGFX.c` | `MApi_GFX_EnableAlphaBlending_U02` maps `pABLInfo.eBldCoef`, which already holds a GE_BlendOp, through `MApi_GFX_MapBLDCOEF` again, so coefficients >= 4 select the wrong blend op | wrong data | normal use |
| 3 | fixed | `mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c` | `Ioctl_GFX_TLB` FLUSH_TABLE and TAG cases never set `u32Ret`, so `MApi_GFX_SetTLBFlushTable`/`MApi_GFX_SetTLBTag` report failure after succeeding, while the unknown-command default returns success | wrong data | normal use |
| 3 | fixed | `mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c` | `GFX_ConvertRGB2DBFmt` and `GFX_ConvertRGB2PCFmt` RGBA5551 case put the green channel in the low (blue) byte, so RGBA5551 colours and keys are wrong | wrong data | normal use |
| 3 | fixed | `mhal/ge/drv/src/drv/drvGE.c` | `MDrv_GE_SetDstColorKey` writes `ck_low & 0xFFFF` to both low-half registers and `ck_high >> 16` to both high-half registers, so the destination key range is wrong (the source-key version is correct) | wrong data | normal use |
| 3 | fixed | `mhal/ge/hal/mercury6/halGE.c` | `_GE_Reg_Backup` lists 0x59 twice and omits 0x5a/0x5b, so those GE registers are not restored after resume | wrong data | normal use |
| 4 | open | `mhal/ge/drv/src/api/mapiGFX.c` | `MApi_GFX_BitBlt_U02` passes the uninitialised `gecaleInfo` when the caller gives a ScaleInfo with zero deltas | wrong data | error path |
| 4 | open | `mhal/ge/drv/src/api/mapiGFX.c` | `MApi_GFX_SetDC_CSC_FMT_U02` keeps the previous field's mapped value when a mapping fails and still returns success | wrong data | error path |
| 4 | open | `mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c` | `MApi_GFX_TextOut_U02` enables the source colour key and then returns early on a bad font or NULL string without disabling it, leaving it on for later blits | wrong data | error path |
| 5 | open | `mhal/ge/drv/src/api/apiGFX.c, mhal/ge/drv/src/api/apiGFX.c` | `APIGFX_CHECK_NULL` returns `GFX_INIT_FAIL` for a NULL argument, and the ARGB1555/ScallingCoeff wrappers (`MApi_GFX_SetAlpha_ARGB1555` etc.) print on ioctl failure but still return `GFX_SUCCESS` | wrong data | error path |
| 5 | open | `mhal/ge/drv/src/api/mapiGFX.c` | `Ioctl_GFX_Font` ignores the results of `MApi_GFX_TextOut_U02`/`MApi_GFX_CharacterOut_U02` and always returns success | wrong data | error path |
| 6 | open | `mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c, mhal/ge/drv/src/api/mapiGFX.c` | Wrong GFX return codes that only produce false "fail" logs: `Ioctl_GFX_MISC` SET/GET_SCALLCOEFF never set success; `E_MISC_EXIT` returns raw `GFX_SUCCESS` (1) so `MApi_GE_Exit` prints fail; `Ioctl_GFX_PowerState` returns `GFX_SUCCESS` (1) where `MApi_GFX_SetPowerState` (no callers) expects 0 | cosmetic | normal use |

## mhal/hdmitx

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/hdmitx/drv/hdmitx/src/api/hdmitx/apiHDMITx.c` | `MApi_HDMITx_SetHDMITxMode_U2` default case returns without `HDMITX_RETURN()`/`_HDMITX_SEMAPHORE_RETURN`, leaving `_tHDMITX_Mutex` and the semaphore held. | hang | error path |
| 3 | fixed | `mhal/hdmitx/drv/hdmitx/src/drv/hdmitx/drvHDMITx.c` | HDCP14 FSM A0/AuthFail chooses encryption/blue-screen/plain output from `hdmitx_unHDCPRx_Control` instead of `hdmitx_HDCPRxFail_Control`, so the configured auth-fail policy is ignored. | wrong data | normal use |
| 3 | fixed | `mhal/hdmitx/drv/hdmitx/src/drv/hdmitx/drvHDMITx.c` | HDCP14 FSM A4/CheckRi: on Ri failure it moves to A0/AuthFail but posts no `E_HdcpTX_EVENT_RUN`, so the AuthFail handling (blank/disable) does not run until some unrelated event arrives. | wrong data | normal use |
| 3 | fixed | `mhal/hdmitx/drv/hdmitx/src/drv/hdmitx/drvHDMITx.c` | `MDrv_HDMITx_RxBypass_Mode` resets `hdmitx_fsm_prestate` to PENDING instead of `hdmitx_fsm_state` (the sibling path at :3403 resets both). | wrong data | normal use |
| 3 | skipped (no caller anywhere in the tree; using _u32Aksv2RoInterval (init 150) would change the normal-path R0 wait from 100 ms) | `mhal/hdmitx/drv/hdmitx/src/drv/hdmitx/drvHDMITx.c` | `MDrv_HDCPTx_SetAksv2R0Interval` (exported as `MApi_HDMITx_SetAksv2R0Interval`) stores `_u32Aksv2RoInterval`, which nothing reads; the R0 wait is hard-coded. | wrong data | normal use |
| 3 | fixed | `mhal/hdmitx/drv/hdmitx/src/drv/hdmitx/drvHDMITx.c, ` | EDID VSDB parser: `u8_Hdmi3DLen -= 2` / `-= 4` underflows a u8 when the 3D length is small, so the following loop reads up to ~255 bytes past the VSDB and sets bogus 3D flags. | wrong data | normal use |
| 3 | fixed | `mhal/hdmitx/hal/mercury6/hdmitx/halHDMITx.c` | VS InfoFrame setup writes the 3D-structure / 4k2k VIC byte to 0xAE and then overwrites 0xAE with the checksum; the HDMI_Video_Format write to 0xAC uses mask 0xE0 with value 1/2, which writes 0. | wrong data | normal use |
| 4 | open | `mhal/hdmitx/drv/hdmitx/src/linux/hdmitx_module.c` | `_DrvHdmixUpdateSWDdcGpio`: when the `i2c_scl_gpio` DT property is missing it prints "No i2c_sda_gpio" and zeroes `u32I2cSda` instead of `u32I2cScl`. | wrong data | error path |
| 4 | open | `mhal/hdmitx/drv/hdmitx/src/linux/hdmitx_sysfs.c` | `_HdmitxDbgmgStore` passes the address of an uninitialised stack `DrvHdmitxCtxConfig_t` to `MhalHdmitxSetDebugLevel`, which runs HAL query callbacks on it. | crash | debug proc only |
| 5 | open | `mhal/hdmitx/drv/hdmitx/src/linux/drv_hdmitx_os.c` | `DrvHdmitxOsGetMmioBase` computes `bRet = FALSE` for an unknown type but always returns TRUE, leaving the caller's base/size unset. | wrong data | error path |
| 6 | open | `mhal/hdmitx/drv/hdmitx/src/linux/drv_hdmitx_os.c, , , ` | `DrvHdmitxOsGpioRequestOutput`/`Input`: "gpio_request(%d)" and "gpio_direction_input (%d)" are printed with no argument for `%d`, and the output path says "gpio_direction_input". | cosmetic | error path |
| 6 | open | `mhal/hdmitx/hal/mercury6/hdcp/halHDCP.c` | `MHal_HDCP_HDCP14TxProcessR0` starts `u8Cnt` at 0 so `u8Cnt--` never polls and the function always returns TRUE; it has no callers and the reg accessors are stubs. | cosmetic | dead code |
| 6 | open | `mhal/hdmitx/hal/mercury6/hdmitx/halHDMITx.c` | `MHal_HDMITx_SetAudioFrequency` writes N[19:16] as `(N & 0xF0000) >> 8` under mask 0xF0, which always writes 0; no effect today because every table N is below 0x10000. | cosmetic | normal use |
| 6 | open | `mhal/hdmitx/hal/mercury6/hdmitx/halHDMITx.c, ; mhal/hdmitx/hal/mercury6/hdmitx/halHDMIUtilTx.c` | Log text: SPD overflow says "VS packet over size"; `SetAnalogDrvCur` debug print passes PdRterm first and Tap1Ch1 in the Tap2Ch1 slot; `i2cBurstWriteBytes` prints "i2cBurstReadBytes()::No ACK". | cosmetic | normal use |

## mhal/isp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/isp/drv/src/common/drv_isp_work_pool.c` | `IspDriverThreadWqInit` prints `[%s]` with no argument on `tWorks` allocation failure, and `IspDriverThreadWqProc` (125) passes the int `bShouldStop` to `%s` when the thread exits. | crash | error path |
| 2 | fixed | `mhal/isp/hal/mercury6/src/hal_isp.c` | `HalIsp_Init` returns 0 even when `CamOsMemAlloc` fails, and `DrvIsp_Open` (drv_isp.c:736) ignores the result, leaving `hal` NULL for every later register access. | crash | error path |
| 3 | fixed | `mhal/isp/hal/mercury6/src/hal_isp.c` | `HalIsp_ExtWdmaSetBaseAddr` sets the V-plane base to `nExtWdmaMiuAddr[0] + nC_Size` (Y base plus chroma size), overlapping the Y plane instead of following U. | wrong data | normal use |
| 3 | skipped (the M6 register map has no separate NE WDMA base: NE output is enabled by reg_ne_wdma_en in the same rot block and goes through the motion WDMA base, so there is no "own NE register" to move it to; a real conflict needs HW docs/test) | `mhal/isp/hal/mercury6/src/hal_isp.c` | `ISP_NE_SetStatsBuf` programs the noise-estimate stats address into the rotation motion WDMA base registers (`ROT_REG_MOT_BASE_ADR_0/_0_1`), the same ones `ISP_MotionSetBaseAddr` uses, so NE stats and 3DNR rotation motion data overwrite each other's base. | wrong data | normal use |
| 3 | fixed | `mhal/isp/hal/mercury6/src/isp_interrupt_handler.c` | `HalIspMaskIntAll` (and the unused `HalIspDisableInt`, line 118) writes 0x00FF to the 11-bit `reg_c_irq_mask3`, leaving group-3 interrupts 8-10 unmasked. | wrong data | normal use |
| 4 | open | `mhal/isp/hal/mercury6/src/hal_isp.c` | `ISP_AF_SetROIMode` logs an error for `vertical_block_number == 0` but does not return, then writes `0 - 1` clamped to 15 into `AF_BLK_NUM_V_M1`. | wrong data | error path |
| 5 | open | `mhal/isp/hal/mercury6/src/hal_isp.c` | `HalIsp_ShowInfo` computes "Histo0 addr" from `reg_histo_statis_base_1` twice instead of `reg_histo_statis_base + (reg_histo_statis_base_1 << 16)`. | wrong data | debug proc only |
| 6 | open | `mhal/isp/drv/src/common/drv_isp.c` | `DrvIsp_InOutModeConfig` (560) and `DrvIsp_3A_StatisticConfig` (963, also reads `ptIspInOutAttr` at 966) read `isp->hal` before the `isp == NULL` check; `handle` is always `&g_IspHandle` today. | crash | dead code |
| 6 | open | `mhal/isp/drv/src/common/drv_isp_work_pool.c` | `IspDriverThreadWqInit` allocates `tWorks` as `sizeof(IspDriverThreadWqPool_t) * 256` (the pool struct) instead of `sizeof(IspDriverThreadWork_t) * 256`, wasting about 27 KB (same size used in the memsets at 145 and 186). | leak | normal use |
| 6 | open | `mhal/isp/hal/mercury6/src/hal_isp.c` | Typo "over VIF chanel number" in an error message. | cosmetic | error path |
| 6 | open | `mhal/isp/hal/mercury6/src/isp_interrupt_handler.c` | `HalIspClearIntAll` copies each `reg_c_irq_clrN` into `reg_c_irq_maskN` instead of setting the clear bits; the function has no callers. | wrong data | dead code |

## mhal/ispalgo

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c` | `IQ_API20_SET_NR3D` memcpy's the 16-byte `u8MdThdByY`/`u8MdGainByY` arrays into the 12-byte rows `ne0.cal_motion_th[i]`/`cal_motion_gain[i]`, so each row spills into the next and row 15 of `cal_motion_th` writes 4 bytes past the array into `ne1`. | wrong data | normal use |
| 2 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c (also , checks at /)` | `pIQ_Cali_LSC_Apply`/`pIQ_Cali_ALSC_Apply` only set `ret=-1` when `u8CctNum > 3` and keep going, writing `flag[idx]` (MS_U8 flag[3]) for idx up to 255. | crash | error path |
| 2 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_shadow.c` | `IspRegSetHDR` divides 0x4000 by `u16SensorExpRatio >> 10`, which is 0 for any HDR_EX `u16SensorExpRatio` below 1024 that the API accepts. | crash | error path |
| 2 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_shadow.c (also )` | `IspRegSetSpikeNR` divides by `blend_in0`, by each `in(k)-in(k-1)` and by `600-in4` with no checks, so equal or zero breakpoints from tuning or the API divide by zero (600 is also hard-coded). | crash | error path |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_DoDeBanding` recomputes AG for a short shutter as `STIn*AG*DG/STOut` with no `>>10` (and `u4TGIn = AG*DG` can overflow 32 bits), so AG comes out ~1024x too large and is clamped to max gain. | wrong data | normal use |
| 3 | skipped (the kernel copy only stores UserSetting.strHW* and nothing in mhal reads them (the libispalgo copy applies them via CUS3A); -1 reports truthfully that the setting has no effect, returning 0 would claim success) | `mhal/ispalgo/drv/src/camalgo/drv_cam_autofocus.c (also , , , , , , , )` | All the kernel `pAF_SetHW*` setters store the value and then `return -1`, so `MI_ISP_AF_SetHW*` (via AF_API_CALL) reports failure on success. | wrong data | normal use |
| 3 | skipped (row is right that X mode 15 sums to 102, but the correct breakpoints are unknown (no 9-ones split can reach 52 with power-of-two deltas); copying mode 14 would make mode 15 a duplicate of mode 14 — a guess, not a fix) | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c` | In `IQ_API20_SET_ALSC`, delta mode 15 of the X LUT (`idx < 9` -> 1) makes the row sum to 102 instead of 104 like every other mode (Y mode 15 matches mode 14). | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c` | `pIQ_Cali_LSC_Apply` always copies 32 entries per channel from `u2Tbl`, which was allocated with `u32TableSize` entries, reading past the heap buffer when the table is smaller. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c` | `pIQ_Cali_SDC_Apply` always reads 256 `SDC_CALI_INFO_V4` entries from the caller's calibration buffer, even when `u2TableSize` is smaller, and programs the garbage into the SDC table. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_api.c (also )` | `IQ_API20_SET_WDRCurveFull` scales every ISO's curve from `iq.IQ_WDRLOC[0]` instead of `iq.IQ_WDRLOC[i]`. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_regset.c` | `IQ_CCM_SaturctionCalc` writes `CMNew2[i] = CMinF` inside the matrix loop, so later rows use coefficients that have already been modified. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_regset.c` | `IQ_Patch_YEE` scales `iq_api20.IQ_YEE[i]` SCALE_P/SCALE_N in place (and only element [i] of table i), so the temperature sharpness ratio compounds on every patch run. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_regset.c` | `IQ_Patch_NR3D` reads and writes `DBG_IQ_NR3D_SW_K1` as u8 while the field is u16 (the AE-acc code uses IQ_U16), so values above 255 are corrupted. | wrong data | normal use |
| 3 | skipped (not reachable twice: every IspRegSetALSC call with EN=1 comes from IQ_SET_PARA_CCT (or the mload test path) right after iq_sub.IQ_ALSC is rebuilt (interpolated or copied) from iq/iq_api20; the EN=0 disable path does not flip) | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_shadow.c (flip at )` | `IspRegSetALSC` mirrors/flips the `iq_sub.IQ_ALSC` gain tables in place whenever orientation is not M0F0R0, so a repeated register set without rebuilding `iq_sub` flips them back. | wrong data | normal use |
| 4 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_Debug_FixISO` calls `pIQ_GetIsoInd(handle, NULL)`, which writes through NULL as soon as the DEBUG_ISOFIX property is set. | crash | debug proc only |
| 5 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_Debug_FixISO`'s release path calls `IQ_SetIsoInd(handle, 11)`, which forces ISO index 11 again instead of clearing ForceISO. | wrong data | debug proc only |
| 5 | open | `mhal/ispalgo/drv/src/camalgo/isp_3a_if.c (also , , , , , , )` | In ApiSet/ApiGet, the not-supported IQ IDs (FPN, SYS_MCNR_MEMORY, NR3D_P1, WDR_FC_CURVE) print an error but return 0. | wrong data | error path |
| 5 | open | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_regset.c` | The `IQ_IP_Special_ALL` ALSC test pattern marks the top/bottom border with `uALSCTblH` where it needs `uALSCTblW` (`i < W \|\| i >= W*(H-1)`). | wrong data | debug proc only |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_ApiReset` prints 'ApiReset !! %d:' with no trailing newline. | cosmetic | normal use |
| 6 | open | `mhal/ispalgo/hal/mercury6/src/camalgo/iq_regset.c` | `IQ_Set_cfgdata` has no callers, and its 2-D u16/u32 cases step `dst` 2x/4x too far (typed pointer times byte stride). | crash | dead code |

## mhal/ispalgo + libispalgo

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also , ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also , )` | `pAE_SetPlainExpTbl`/`pAE_SetPlainShortExpTbl` test `p == NULL && p->u2NumPoints != 0`, dereferencing NULL and letting an empty table through; `AE_ConversionExpoTbl`'s NULL message also reads `pPlainTbl->u2NumPoints`. | crash | error path |
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also drv_cam_autowhitebalance.c, drv_cam_autofocus.c, drv_cam_iq.c, isp_3a_if.c/3045/3102/3133/3163); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also drv_cam_autowhitebalance.c, drv_cam_autofocus.c, isp_3a_if.c/1060/1117/1148/1178)` | `AeInit`, `AwbInit`, `AfInit`, `IqInit` (345 KB handle) and the AWB attr/query wrappers in isp_3a_if.c use the `CamOsMemCalloc` result without a NULL check. | crash | error path |
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `pAE_SetNthWin` clamps `NumX`/`NumY` to >=1 but the StepX/StepY loops divide by the unclamped `win.u2NumX`/`win.u2NumY`, so an AE window with 0 blocks divides by zero. | crash | error path |
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autofocus.c (check at ); userspace/mercury6/libispalgo/drv_cam_autofocus.c (check at )` | `AF_Acc_CheckUnstable` divides by `u8WinNumX*u8WinNumY`, and `pAF_SetAccWeight` accepts 0 for either. | crash | error path |
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autofocus.c (check at ); userspace/mercury6/libispalgo/drv_cam_autofocus.c (check at )` | `AF_CalcAccRatio` divides by `MaxMotorDist`, which is 0 when min and max motor positions are equal, which `pAF_SetMotor` allows. | crash | error path |
| 2 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c (also ); userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c (also )` | `pAWB_MultiLS_TargetRatioCalc` divides by `PeakSecondCount` (0 when `u2CountThd` is 0 or the MS_U16 truncation of the count gives 0) and by `MaxRgainDiff`/`MaxBgainDiff` (0 when the LightStart and LightEnd CT-curve gains are equal). | crash | error path |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also )` | `pAE_SetNthWin` rounds the X steps with `win.u2NumY >> 1`, and uses the X centre offset unscaled and without a lower clamp, while Y is scaled by `AvgBlkY/90` and clamped at 0. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also )` | On the non-HDRMode-2 path, `AE_CalApexSVforHDRShort` computes `i4SVDiff` from the unclipped `strManualShortExp.i4DSVxBASE` but outputs DSV from `strNextLongExpo`. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also )` | `pAE_StrategyEX_GetCntPcntx10` divides by the fixed constant 33909 instead of the real histogram total, and sums the counts in MS_U16. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also , ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | In the `pAE_CalApexAuto2` 'toward lower' branch, the SSV/DSV steps use `i4SSVResL`/`i4DSVResL` instead of the U residuals (and the debug shutter test uses `u4ShutterResL`). | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `pAE_FindClosestAV` mode 2 initialises `DiffMin` with `Points[0].i4AVxBASE` (an AV value, not a difference), so a closer point can be ignored and index 0 returned. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `AE_CalApexTVforHDRShort` takes `NumPoints` from `pAE_GetExpTblMaxIdx` (the long table) and indexes the short table with it. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | When SSV hits its min/max while total SV is still in range, `AE_CalApexTVforHDRShort` clamps SSV but does not move the remainder into DSV, so the requested exposure is not met. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | With RGBIR enabled, `pAE_CalLumY` computes the `u2HistYTop` histogram with `u4TotalPixelCnt` still set to the IR histogram's total. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | For dark tone, `pAE_GetStrategyBTDT` stores `u4AvgYx40` into `strDarkTone.u4CurYx10`, so the reported value is 4x too large. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `DoAe` clears `u4DebandFPS` (and `bOneShot`) every frame right after the auto-flicker block sets them, so `AeOutputParameter->DebandFPS` is always 0, `pAE_CalLumY` never sees `bOneShot`, and the 'FPS - (Current,Deband)' line prints every frame. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `AE_InitBV` stores APEX values (`GAIN2SVXBASE`/`USEC2TVXBASE`) into the plain fields `u4PrevSensorGain`/`u4PrevSensorUSec`. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `AE_ProcessAPI` copies DN-detection `bEnable` and `s4D2N_BvThd` from the user parameters but not `u4N2D_VsbLtScoreThd`, so a user-set threshold is ignored. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c (also , ); userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c (also , )` | `pAWB_MixDaylightGain` and `pAWB_GetPreferenceGain` read the second light's weight (and the userspace copy blends it) but then set `weight = first_weight`, so the second light never contributes. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c; userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c` | `pAWB_GetLightGain_Normal` rounds the third light's sums with `u4Count>>1`; every other light uses `u4RegionCount>>1`. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c; userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c` | In the `pAWB_GetStatisticsExt` HDR pass, the long-exposure stats are added to `sTotalCount` a second time without `u4Count++`, and `pAWB_GetLightAreaHighPrecisionCount` sums long-exposure values for pixels classified on the short exposure. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c; userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c` | `pAWB_GetCTStatistics` starts each row at `y*128`, ignoring `u2SubSampleY`, so with subsampling it returns only the top rows of the frame. | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/iq_utility.c; userspace/mercury6/libispalgo/iq_utility.c` | `InterpU64` computes `u4MaxY - u4MinY` in unsigned 64-bit, so when Y falls over the interval the dividend wraps and the result is garbage (e.g. AE table interpolation where FNum/gain decrease). | wrong data | normal use |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/isp_3a_if.c (also , ); userspace/mercury6/libispalgo/isp_3a_if.c (also , )` | `DrvAlgo_IF_AE_GetManualExpo`, `GetManualExpoShort` and `GetExposureLimit` pass `(MS_U16 *)&u32Field`, so only the low half of the MI_U32 is written and the upper half keeps the caller's bytes (only QueryExposureInfo clears it first). | wrong data | normal use |
| 5 | open | `mhal/ispalgo/drv/src/camalgo/isp_3a_if.c; userspace/mercury6/libispalgo/isp_3a_if.c` | When the AF handle is NULL, `AF_API_CALL` memsets the caller's buffer and returns 6, including in ApiSet where the buffer is input. | wrong data | error path |
| 5 | open | `mhal/ispalgo/drv/src/camalgo/isp_3a_if.c; userspace/mercury6/libispalgo/isp_3a_if.c` | `DrvAlgo_IF_AWB_SetAttr` counts errors only from `pAWB_SetMwbAttr` (via `ErrocCount -=`), and `AWB_GetAttr` returns only the result of `pAWB_GetWpWeight`, so other setter or getter failures are lost. | wrong data | error path |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c (also , , , ); userspace/mercury6/libispalgo/drv_cam_autoexposure.c (also , , )` | AE log messages show wrong values: `pAE_DoDeBanding` 'Banding limited' prints the limited gains as the input, `AE_CalApexTVforHDRShort` prints `strManualLongExp.i4TVxBASE`, `pAE_SetPlainShortExpTbl` 'DG Max' prints the long-exposure HW max, `pAE_GetExpMode` prints `eExpMode` but returns the user mode, and `pAE_SetMinGains` labels the min gains 'Max'. | cosmetic | debug proc only |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c; userspace/mercury6/libispalgo/drv_cam_autoexposure.c` | `pAE_CalApexSV2` calls CamOsPrintf on every call with no debug-level gate, so SV-priority AE prints a line every frame. | cosmetic | normal use |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_autofocus.c (also ); userspace/mercury6/libispalgo/drv_cam_autofocus.c (also )` | `AF_StepSpeedCtrl`, `AF_FSM_Wobbling` and `AF_FSM_Check_AFaccState` are never called, and they hide bugs: `AF_Calc4ptSlope` passes a signed `LsCoeff` as MS_U32 to `AF_LIB_BigRatio`, the wobbling moves write `u16CurPos` instead of `u16TarPos`, and `AF_Step1Check` jumps `Speed1Cnt` to 49. | wrong data | dead code |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c (also , , ); userspace/mercury6/libispalgo/drv_cam_autowhitebalance.c (also , , )` | AWB log text is wrong: `pAWB_SetPreferBRatio`/`GetPreferBRatio` print 'Prefer R Ratio Error', `pAWB_ShowDebugLog` has 'TBg = %hu,05' with no newline, and `pAWB_GetWeight` prints a line on every clamp. | cosmetic | normal use |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/iq_utility.c; userspace/mercury6/libispalgo/iq_utility.c` | `Int2TwoComp` has no callers, and returns 0 for non-negative input when range < 1024. | wrong data | dead code |
| 6 | open | `mhal/ispalgo/drv/src/camalgo/isp_3a_if.c (also , , ); userspace/mercury6/libispalgo/isp_3a_if.c (also , )` | ApiGet's structure-mismatch and not-support messages say 'ISP API SET', and the AWB calibration messages say 'calibratoin'. | cosmetic | error path |

## mhal/ispmid

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/ispmid/src/common/libcamera.c` | `CameraIsp_CheckOpenAttrParamValid` rejects only `nSerialCh > 32`, so channel 32 passes and `MhalCameraOpen` reads and stores `g_tIspMidHandler.pChData[32]` (array has 32 entries) at lines 8628/8653. | crash | error path |
| 2 | fixed | `mhal/ispmid/src/common/libcamera.c` | `CameraSetAeParam` (6148-6150), `CameraGetAfCurStatus` (6476) and `CameraSetAfParam` (6501) dereference `pChData->nSensorID` (and take `&pChData->tAe`) before the `!pChData` check, so an unopened channel oopses instead of returning -1. | crash | error path |
| 2 | fixed | `mhal/ispmid/src/common/libcamera.c` | `CameraIsp_CaptureRawImage` (7379), `CameraIsp_CaptureHdrPipeRawImage` (7312) and `CameraIspCheckExtDmaRequestFromTool` (6960) index `pChData[ch]` with no range check at all, and `CameraIsp_EnableChannel3A` (6519), `CameraIsp_GetStatusCus3A` (6588), `CameraIsp_SensorI2cRead/Write` (6616/6634) and `CameraISP_ImageStoreEnable` (6984) index it before their `>= 32` check. | crash | error path |
| 2 | fixed | `mhal/ispmid/src/common/libcamera.c` | `CameraIspAlgo_LoadIQFile` prints `*(int *)pIqBuf` in its error message even when `CamOsMemCalloc` returned NULL. | crash | error path |
| 2 | fixed | `mhal/ispmid/src/linux/libcamera_module.c` | `mstar_ispmid_probe` ignores failures of `kzalloc` (dereferenced at 1269-1275), `misc_register`, `alloc_chrdev_region` and `CamDeviceCreate` (result dereferenced at 1287-1288) and always returns 0. | crash | error path |
| 3 | fixed | `mhal/ispmid/src/common/libcamera.c` | `FrameDoneProcFrameMode` declares `u32Do3aEnable` once outside the per-frame `while` loop, so after one frame sets it every later frame popped in the same call runs `CameraIspAlgo_IQProcFrame` even when its sensor FID did not change. | wrong data | normal use |
| 3 | fixed | `mhal/ispmid/src/common/libcamera.c` | `Camera3DNR_AllocateBuffer` allocates the rotation motion buffer as `nReqSize * 2` but clears only `nReqSize`, so the second (ping-pong) half starts with stale DRAM content. | wrong data | normal use |
| 4 | open | `mhal/ispmid/src/common/libcamera.c` | `CameraDebugGetMloadHandle` dereferences `g_tIspMidHandler.pChData[0]` without a NULL check; the `isp_mload_read` fwrite command oopses when channel 0 is not open. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `ispmid_fwrite` does not check the `vmalloc(size)` result, does not NUL-terminate the copied buffer, and `sscanf("%s")` into the 32-byte stack `cmd` (also at every later `sscanf(k_buf, "%s ...", cmd, ...)`) is unbounded. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `ispmid_isproot_store` `strcpy`s the sysfs buffer (up to PAGE_SIZE) into the 128-byte `g_IspRoot`, and the fwrite `isproot` command (311) does `sscanf("%s %s", cmd, g_IspRoot)` unbounded. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | fwrite `ae_gain` indexes `g_tIspMidHandler.pChData[param[0]]` with an unchecked user value and no NULL check. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | fwrite `fill_buf` leaves `stFileName[32]` uninitialised when no name is given (so `stFileName[0] == 0` tests garbage and an unterminated name is opened) and `%s` into it is unbounded. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | fwrite `auto_ut_file_close` calls `CamFsClose(fIsp_UT_Report_File)` even when no report file is open (NULL). | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `CameraAllocDmaBuffer` is declared with a stale 7-argument prototype (no `nDevId`), so fwrite `isp_raw`/`isp_dma`/`isp_dma_crop` (692, 720, 740) shift every argument: name pointer becomes ptMemAlloc, the size becomes a stack address, `pMiuAddr` is NULL and `bCache` is garbage. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` calls `BUG()` on every `copy_from_user` failure (987, 999, 1034, 1058, 1084, 1141, 1155), so a bad user pointer panics the kernel. | crash | debug proc only |
| 4 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` `IOCTL_ISPMID_CMDQ_CTL` case 2 dereferences `pVpeMhalCmdQ` without checking it, which is NULL until case 1 succeeds; cases 0/1 also dereference `pChData[nCurSerialCh]` unchecked. | crash | debug proc only |
| 5 | open | `mhal/ispmid/src/common/libcamera.c` | `CameraIspAlgo_WDR_ReleaseBuffer` passes `tIspWdrBuf.nPhysAddr` to `CameraFreeDmaBuffer`, which frees by MIU address; when `ptMemAlloc` is NULL (debug/ioctl open path) phys != MIU and the free hits the wrong address. | leak | debug proc only |
| 5 | open | `mhal/ispmid/src/common/libcamera.c` | `CameraTimeDiff` computes the wrapped difference from `ptEnd->nTimeDiffCur - 1` instead of the current time, so min/max/avg timing stats are garbage after a counter wrap. | wrong data | debug proc only |
| 5 | open | `mhal/ispmid/src/common/libcamera.c` | `CameraIspCmdqBuffer_IndexMode_Init` returns 0 when the index-mode DMA table allocation fails (and leaks the buffer if alloc succeeded but one pointer is 0). | wrong data | error path |
| 5 | open | `mhal/ispmid/src/linux/libcamera_module.c` | fwrite `frame_buf` forces `g_tIspFpgaOpenAttr.eMode = eRealTimeModeHDR` and restores the old mode only on success, so a failed allocation leaves the debug open attributes in HDR mode. | wrong data | debug proc only |
| 5 | open | `mhal/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` RAW_FETCH leaves `_tCtrl.eYuvOrder` uninitialised and RAW_STORE (1076) leaves `_tCtrl.eIspDataPrecision` uninitialised before passing the stack struct on. | wrong data | debug proc only |
| 6 | open | `mhal/ispmid/src/common/libcamera.c` | `CameraIsp_GetStatusCus3A` writes `pEn->bAE/bAWB/bAF = 0` in the else branches even when `pEn` is NULL; all current callers pass a stack struct. | crash | dead code |
| 6 | open | `mhal/ispmid/src/common/libcamera.c` | Log text in libcamera.c: `CameraCmdqPollWait` prints "CmdQ CameraCmdqRegW error"; `CameraRawFetch` (4955) prints `0x%x` with no argument; `CameraDebugShowInfo` (8308) header says Put/Get but prints Get then Put; `ISPMID_DBG(KERN_ERR ...)` (2870, 2963, 3084, 8634, 8644) embeds a KERN_ERR prefix in a DBG-level message; `IndexMode_Init` prints "Fail = 0" when only a pointer is NULL. | cosmetic | normal use |
| 6 | open | `mhal/ispmid/src/common/libcamera_io.c` | `MS_CAM_IspApiSet/Get` `DeBugLevel_AE/AWB/AF` cases (895, 911, 1050, 1218, 1276, 1423) test `&pChData->tAe/tAwb/tAf == NULL`, which is never true; the AF "NULL" branch would then write through the pointer and continue. | cosmetic | dead code |
| 6 | open | `mhal/ispmid/src/common/libcamera_io.c` | Wrong log text in libcamera_io.c: Get `DeBugLevel_AWB` (1278) warns "AeInfo_t", AF cases warn "AeInfo_t"; Set AF_WINDOW (986) reports `sizeof(MS_CAM_AF_FILTER_ATTR)` and Get AF_WINDOW (1341) `sizeof(MS_CAM_AF_WIN)` as expected size; Get resolution/AF_YPARAM/out-image-count (1404, 1434, 1452) print "SET AF_MDOE"; Set paths print "GET ..." (823, 876, 885). | cosmetic | error path |
| 6 | open | `mhal/ispmid/src/common/mhal_vpe_isp.c` | `MHalVpeIspAssignMetadataBuffer` tests `!pstMetaBuffer->MetaVal`, but `MetaVal` is a flexible array member so the check is always false. | cosmetic | dead code |
| 6 | open | `mhal/ispmid/src/linux/libcamera_module.c` | fwrite FPGA check prints the u64 `nFrameCount` with `%d` (820, 822). | cosmetic | debug proc only |

## mhal/ispmid, libmi_isp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/ispmid/src/common/isp_api_iq.c; userspace/mercury6/libmi_isp/isp_api_iq.c` | `MI_ISP_ALGO_API_CmdLoadBinFile` prints an error and loops forever when a packet's magic key does not match (the packet pointer never advances), and `datalen -= CmdLen + 8` underflows on a too-long packet so the loop walks past the buffer. | hang | error path |
| 2 | fixed | `mhal/ispmid/src/common/isp_api_iq.c; userspace/mercury6/libmi_isp/isp_api_iq.c` | `MI_ISP_API_EXCUTE_CMD` fills `pParamArray[6]` for every `u16ParamNum` taken from the bin file with no bound, overflowing the stack array when the count exceeds 6. | crash | error path |
| 5 | open | `mhal/ispmid/src/common/isp_api_iq.c; userspace/mercury6/libmi_isp/isp_api_iq.c` | `MI_ISP_IQ_SetDayNightDetection` and `MI_ISP_IQ_QueryDayNightInfo` (968 / 603) combine the AE and AWB results with `&`, so -1 from one side and 0 from the other returns success. | wrong data | error path |

## mhal/ispscl

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/ispscl/hal/mercury6/src/hal_ispscl.c` | `HalIspScl_IspSclSetInOutSize` prints two warnings ("Last 4 pixels..." at 440 and "must be even number" at 446) with `[%s]` and no argument, at ISPSCL_LOG_ERR, which is enabled by default; a crop that touches the right/bottom edge or has an odd size makes printk read a garbage pointer | crash | normal use |
| 2 | fixed | `mhal/ispscl/drv/src/common/drv_ispscl.c` | `DrvIspScl_Yuv2B_Enable` (130) and `DrvIspScl_Yuv2B_SetRunningMode` (176) index `tIspSclDrvCfg[16]` with an unchecked `eIspSclDmaId`, and an out-of-range config is then programmed into the hardware | wrong data | error path |
| 2 | fixed | `mhal/ispscl/drv/src/linux/drv_ispscl_module.c` | `IspSclSysGetRegBase` does not check the `ioremap` result; on failure it returns 0 and every register access through the base faults (and it retries the remap on every call) | crash | error path |
| 4 | open | `mhal/ispscl/drv/src/linux/drv_ispscl_module.c` | `ispscl_fwrite` does not check `vmalloc(size)`, runs `sscanf("%s ...")` on a non-NUL-terminated buffer with an unbounded `%s` into `cmd[32]` (stack overflow), and returns 0 when `copy_from_user` fails | crash | debug proc only |
| 5 | open | `mhal/ispscl/drv/src/linux/drv_ispscl_module.c` | `ispscl_probe` ignores `misc_register` failure, carries on with devt 0 after `alloc_chrdev_region` fails, ignores the first `CamDeviceCreateFile` result, and returns -ENOENT (not -ENOMEM) when `kzalloc` fails | wrong data | error path |
| 6 | open | `mhal/ispscl/drv/src/common/ispscl_log.c` | `IspSclLogPrintTimeStamp` adds the `CamOsSnprintf` return value (the would-be length) to the index, so once the 512-byte buffer is full the index passes the end and the size argument wraps (overflow); `IspSclLogPrintTimeRec` also reprints from offset 251. Neither has a caller | crash | dead code |
| 6 | open | `mhal/ispscl/hal/mercury6/src/hal_ispscl_interrupt.c` | `HalIspScl_MaskInt2..6` all OR in `u4IspSclIntDefDisable[0]` instead of their own index (lines 230-262); no caller | wrong data | dead code |

## mhal/jpd

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/jpd/drv/linux/mdrv_jpd_proc.c` | `JpdProcInit` dereferences the `CamOsMemCalloc` result without a NULL check. | crash | error path |
| 2 | fixed | `mhal/jpd/drv/src/mdrv_jpd.c` | `MHAL_JPD_DestroyInstance` reads `pCtx->pDev` before `MHAL_JPD_CHECK_POINTER(pCtx)`. | crash | error path |
| 2 | fixed | `mhal/jpd/drv/src/mdrv_jpd_ctx.c` | `JPD_AllocCtx`: when calloc fails (or `pDev` is NULL) it still does `memset(pCtx, ...)` and `pCtx->CtxRelease = ...` on NULL. | crash | error path |
| 2 | fixed | `mhal/jpd/hal/common/src/jpeg_parse.c` | `JPEG_Init_ParseAddr` unlocks `pCtx->m_Mutex` when both input sizes are 0; its caller `MApi_JPD_DefaultConfig` holds the mutex and unlocks it again (double unlock). | crash | error path |
| 3 | fixed | `mhal/jpd/drv/src/mdrv_jpd.c` | `MHAL_JPD_DestroyDevice` always frees `g_tJpd_Interbuf[0]` whatever the device id (and never checks `hDev`), so device 1's buffer leaks and buffer 0 can be freed twice. | leak | normal use |
| 3 | fixed | `mhal/jpd/hal/common/src/apiJPD.c` | `MApi_JPD_WriteReg`: local `NJPD_BufCfg structBuf` is not initialised and `bIMIMode` is only set in IMI-ring mode, so `MDrv_NJPD_InitBuf` tests stack garbage to pick the table physical address. | wrong data | normal use |
| 3 | fixed | `mhal/jpd/hal/common/src/jpeg_parse.c` | `JPEG_skip_bytes` picks the buffer to advance after decrementing the remaining count and advances it by the full `count`, so a skip that crosses from input buffer 1 into buffer 2 leaves both pointers wrong. | wrong data | normal use |
| 5 | open | `mhal/jpd/drv/src/mdrv_jpd.c` | `MHAL_JPD_CreateDevice` returns `E_MHAL_ERR_INVALID_DEVID` without freeing `pJpdDev` when `JPD_OS_GetResourceBank` fails. | leak | error path |
| 5 | open | `mhal/jpd/drv/src/mdrv_jpd.c` | `MHAL_JPD_StartDecodeOneFrame` prints "JPD already initialized." when JPD is NOT initialised and returns 0 (success) without decoding. | wrong data | error path |
| 5 | open | `mhal/jpd/drv/src/vdi.c` | `Allocate_MMA_free` reports an invalid physical address (-1, e.g. already freed) and then calls `FreeMma` with it anyway. | wrong data | error path |
| 5 | open | `mhal/jpd/hal/common/src/jpeg_parse.c` | `JPEG_Get_ScaleInfo` divides `ROI_width` by `u8DownScaleRatio` (enum 1/2/3) instead of `u8ScaleDownFactor` (2/4/8) for `u16AlignedImgPitch`/`Width`; those fields are only shown in /proc/jpd. | wrong data | debug proc only |
| 5 | open | `mhal/jpd/hal/common/src/jpeg_parse.c, , ` | Wrong JPEG error codes: `JPEG_locate_soi_marker` records `E_JPEG_NO_ERROR` when no SOI is found; `JPEG_init_progressive` overwrites a decode-scan/restart error with `E_JPEG_BAD_SOS_SPECTRAL`; `JPEG_locate_sos_marker` overwrites an earlier marker error with UNEXPECTED_MARKER. | wrong data | error path |
| 6 | open | `mhal/jpd/drv/src/mdrv_jpd.c` | `MHAL_JPD_SetParam(E_JPD_PARAM_MMA_CB)` logs "callback function success" when the old callbacks are already set, before the new ones are validated. | cosmetic | normal use |
| 6 | open | `mhal/jpd/hal/common/src/MapiJPD.c, ` | `MDrv_NJPD_WriteSymidx` debug messages for AC chroma/chroma2 print `u8AcLumaHuffVal[i]` (and the "ac luma else" one prints DC chroma). | cosmetic | debug proc only |
| 6 | open | `mhal/jpd/hal/common/src/jpeg_parse.c, ` | `JPEG_Init_ParseAddr` thumbnail path copies to `pu8In_buf_offset1 + u32In_buf_left_bytes` (past the data), and `MApi_JPD_Value_Init` returns its raw 0-on-success; unreachable because `u8DecodeType` is never set to THUMBNAIL. | crash | dead code |

## mhal/jpe

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/vcodec/drv/jpe/common/linux/drv_jpe_proc.c` | `JpeProcInit` checks the `MEM_CALLOC` result for the memset but then dereferences `ptNewEntry` unconditionally. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeOneFrame` CMDQ wait uses `uint32 i` with `while (i--)` and `if (i <= 0)`: after 101 failed polls `i` is 0xFFFFFFFF so the timeout is missed and commands are written into a full CMDQ (and a success on the last try is reported as failure). | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c, , , , ` | `MHAL_JPE_EncodeOneFrame`/`EncodeFrameDone`/`EncodeCancel` read `pJpeCtx->pJpeDev` before (or without) a NULL check, `EncodeFrameDone` writes `utilization_calc_end` through it on the NULL path, and `CheckInstanceStatus` never checks `hInst`. | crash | error path |
| 2 | fixed | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_ios.c` | `_IsrFunc`: the "isr out for cmdq" early exit jumps to `ISR_RETURN`, which calls `CamOsSpinUnlockIrqRestore(&tQueueSpinLock)` that was never locked (corrupts the lock and IRQ flags on SMP). | hang | error path |
| 2 | fixed | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_ios.c, ` | `_AddOutBuff`: when no queue entry matches, the list iterator ends on the container of the list head (never NULL), so the buffer address/size are written into the `JpeIos` struct; the NULL-`pJpeIos` error print also reads `pJpeIos->uBaseAddr`. | crash | error path |
| 2 | fixed | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_marker.c` | `drv_jpegenc_marker_baseline_add_com` uses the `drv_jpegenc_marker_alloc` result without a NULL check (NULL when the header buffer is full). | crash | error path |
| 2 | fixed | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_ops.c, , , ` | `JpeOpsAcquire` failure path dereferences `pJpeOps` when the main allocation failed, and its "allc ... fial" messages have `%s` with no argument. | crash | error path |
| 3 | fixed | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c` | `_JpeSpecForceDisable` computes W*H*fps in signed 32-bit, which overflows for large crops, so the spec limit can be bypassed. | wrong data | normal use |
| 3 | fixed | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_ops.c, ` | `_JpeSetInBuf` YUYV: the HANDSHAKE/RING case falls through into IMI, which zeroes the current Y address and ring start/height; EMI halves `uPitchWidth` a second time after the common halving. | wrong data | normal use |
| 4 | open | `mhal/vcodec/drv/jpe/common/linux/drv_jpe_sys.c` | `jpe_clock_get` dereferences `venc_attr->dev`/`pJpeDev` and calls `__CamClkGetHw(clock)` before its NULL checks. | crash | debug proc only |
| 4 | open | `mhal/vcodec/drv/jpe/common/linux/drv_jpe_sys.c, , ` | `jpe_rc_attr_set` indexes `pJpeCtx[ctx]` with an unchecked user value, returns with `pCtx->m_mutex` held when the RC mode is not CBR, and returns 0 on a format error. | hang | debug proc only |
| 4 | open | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c, ` | `MHAL_JPE_EncodeOneFrame` only prints when the input pitch or ring start/height is not 16-aligned and then programs the HW with it. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/jpe/common/linux/drv_jpe_module.c, , ` | `jpe_probe` jumps to `ERROR_2` when `CamDeviceCreate` fails, there is no ios, or there is no MEM resource, with `err` still 0 from `cdev_add`, so it returns success. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/jpe/common/linux/drv_jpe_proc.c` | `JpeProcShowCtxInfo` never resets the per-context encoding/done counters between contexts, so later contexts show accumulated values. | wrong data | debug proc only |
| 5 | open | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeAddOutBuff` returns `E_MHAL_ERR_NULL_PTR` when the HAL rejects the buffer. | wrong data | error path |
| 6 | open | `mhal/vcodec/drv/jpe/sstar_v2/drv_jpe_dev.c` | `JpeDevLockAndFire` calls `pJpeOpsCB->jpe_job` before the `!pJpeOpsCB` check (ops are always set for a live context). | crash | dead code |
| 6 | open | `mhal/vcodec/drv/jpe/sstar_v2/mhal_jpe.c; mhal/vcodec/drv/jpe/common/linux/drv_jpe_clk.c` | `%x` used for the u64 `phyInputYUVBuf1`, `%p` used for `resource_size_t` `res.start`/`res.end`. | cosmetic | error path |
| 6 | open | `mhal/vcodec/hal/m6/jpe/sstar_v2/src/hal_jpe_marker.c, ` | Jpeg header len out of range has an extra argument and no newline; "no enough outbuf" passes `__func__` into the first `%d`. | cosmetic | error path |

## mhal/ldc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/ldc/drv/src/drv_ldc.c` | `DRV_LDC_DevIsrFunc` indexes `pstDev->pstInsts[2]` with the 16-bit `LDC_REG_CUR_INST_ID` register value without a bound check. | crash | error path |
| 2 | fixed | `mhal/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_Init_KernelModule` only logs when `msys_get_sysfs_class()` returns an `IS_ERR` pointer and then still passes it to `CamDeviceCreate`. | crash | error path |
| 3 | fixed | `mhal/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_Init_ClockSetting` "Use Preset Idx" path assigns the clock index `m_s32PreSetLdcClkIdx` to `u32DefClkRate` and passes it to `DRV_LDC_DevClkSetByRate`, which then fails with "Can't find clock index" and leaves the clock unset. | wrong data | normal use |
| 4 | fixed | `mhal/ldc/drv/src/linux/drv_ldc_sysfs.c, mhal/ldc/drv/src/linux/drv_ldc_sysfs.c` | `check_inst_table_info_show` and `check_inst_statistic_show` index `pstInsts[2]` with the user-set `m_u32LdcDebugInst` without a bound and dereference the result without a NULL check. | crash | debug proc only |
| 4 | fixed | `mhal/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_GetDevConfig` indexes `pstInsts[]` with the unchecked HW instance id and, for types 2-7, dereferences `pstInst` without a NULL check; mi_ldc's device dump calls it with types 2-7 even when that slot has no instance. | crash | debug proc only |
| 4 | fixed | `mhal/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_DestroyDevice` frees the device but leaves `m_pvLdcDevHandle` pointing at it, and the `inst_table_info`/`inst_statistic` sysfs show functions dereference it after MI_LDC destroys the device (no mhal unload needed). | crash | debug proc only |
| 4 | open | `mhal/ldc/hal/mercury6/src/hal_ldc.c` | `HAL_LDC_SetClockRate` only rewrites the select bits for a non-zero rate and never clears the gate bit 0, so after `echo 0 > clk` (`HAL_LDC_SetClockOnOff(0)`) a later `echo <rate> > clk` leaves the LDC clock gated. | hang | debug proc only |
| 5 | fixed | `mhal/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_DeInit_KernelModule` destroys the device but never clears `m_stLdcDevice.devicenode`, so after MI_LDC destroys and recreates the LDC device the `devicenode == NULL` check fails and the ldc device and its debug sysfs nodes are never recreated. | wrong data | debug proc only |
| 5 | open | `mhal/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_SetFrmAttr`, `MHAL_LDC_SetBlkAttr`, `MHAL_LDC_SetWDmaAttr` and `MHAL_LDC_Trigger` log "...Fail" but set `eError = 0` and return success (lines 337, 388, 464, 587). | wrong data | error path |
| 5 | fixed | `mhal/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_CreateInstance` frees the instance with `CamOsMemRelease` when `DRV_LDC_DevRegister` fails (e.g. a third instance) without destroying the mutex `DRV_LDC_InstAcquire` initialised. | leak | error path |
| 5 | open | `mhal/ldc/hal/mercury6/src/hal_ldc.c` | `HAL_LDC_DumpSram` sets `sram_access_en` in reg 0x40 (and the cached `m_stLdcReg`) and never clears it after the dump. | wrong data | debug proc only |
| 6 | open | `mhal/ldc/drv/src/drv_ldc.c, mhal/ldc/drv/src/drv_ldc.c` | `_DRV_LDC_InstRelease` and `_DRV_LDC_InstAddUser` print "NULL Pointer" and then dereference the NULL instance anyway; the `release`/`adduser` callbacks are never invoked anywhere. | crash | dead code |

## mhal/mipitx

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/mipitx/drv/src/drv_mipitx_csi_ctx.c` | `DrvMipiTxCsiCtxInit` sets its init flag before allocating and never clears it; on a failed `pstHwCtx` allocation `pstHalCtx` is freed but left dangling, and later calls report success | crash | error path |
| 2 | fixed | `mhal/mipitx/hal/mercury6/src/hal_mipitx_csi.c, mhal/mipitx/hal/mercury6/src/hal_mipitx_csi.c` | `_HalMipiTxCsiSetOutputCfg` and `HalMipiTxCsiHwSetProcess` leave `u8Pixel` 0 for RGB565/YUV420/YUV420_LEGACY/GENERIC_8BIT and divide by it | crash | error path |
| 3 | fixed | `mhal/mipitx/drv/src/drv_mipitx_csi.c` | `_DrvMipiTxCsiIfTransParamToMhal` translates eCh0..eCh3 but never copies `eCh4`, so the getter returns a stale lane-4 swap | wrong data | normal use |
| 3 | fixed | `mhal/mipitx/hal/mercury6/src/hal_mipitx_csi.c` | `_HalMipiTxCsiSetOutputCfg` writes CSI data type 0x2C (RAW12) for RAW14; RAW14 is 0x2D | wrong data | normal use |
| 3 | skipped (bHsMlSwap[] is never written by any path (no MHAL parameter feeds it; the ctx is memset 0), so writing it would still write 0; no observable effect) | `mhal/mipitx/hal/mercury6/src/hal_mipitx_csi.c` | `HalMipiTxCsiSetLaneSwap` ignores `bHsMlSwap[]` and always clears the ML-swap bit of every lane | wrong data | normal use |
| 5 | open | `mhal/mipitx/drv/src/linux/drv_mipitx_csi_module.c` | `_DrvMipiTxCsiModuleInit` ignores the `alloc_chrdev_region` result, only adds the cdev when the class already existed, and the probe checks `msys_get_sysfs_class()` with `IS_ERR` only (it returns NULL on failure) | leak | error path |
| 6 | open | `mhal/mipitx/drv/src/linux/drv_mipitx_csi_sysfs.c, mhal/mipitx/hal/mercury6/src/hal_mipitx_csi.c, mhal/mipitx/drv/src/drv_mipitx_csi_ctx.c` | Log text: the `dbgmg` help lists MHAL=0x8/IRQ=0x10 (code uses CTX=0x8, MHAL=0x10, IRQ=0x20); `HalMipiTxCsiSetClk` always prints "Clk %d: %d" with no level; `DrvMipiTxCsiCtxAllocate` says "CtxConfig is Empty" when the context is in use | cosmetic | normal use |
| 6 | open | `mhal/mipitx/hal/mercury6/src/hal_mipitx_csi_irq.c` | `HalMipiTxCsiIrqGetMask` returns `mask & ~irq` instead of `mask & irq`, so the ISR's masked-IRQ filter never drops TX_DONE (harmless while TX_DONE is the only source) | cosmetic | normal use |

## mhal/mload

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/mload/drv/src/common/drv_mload.c` | `DrvIsp_MLoadChangeCmdQ`, `DrvIsp/DrvScl_MLoadTableShadSet`, `DrvIsp_MLoadTableSet`, `DrvIsp_MLoadApply` and `DrvScl_MLoadApply` dereference `handle` (lock or `mload_mem_cfg` read) before their `handle == NULL` check (lines 279, 301, 326, 351, 393, 421); `_DrvIsp_MLoadNewCfg/FreeCfg` (45, 138) do the same but their wrappers check NULL first | crash | error path |
| 2 | fixed | `mhal/mload/drv/src/common/drv_mload.c` | `_DrvIsp_MLoadFreeCfg` checks only `iIndex < MLOAD_MAX_CFG_QUEUE`, so a negative index from the exported `IspMLoadFreeFrame` reads `ptMload_mem_cfg[-n]` and writes through it (in-tree callers guard `>= 0`) | crash | error path |
| 3 | skipped (explicit vendor 'k > ALSC_V' test with ALSC_H as start id looks deliberate (HW workaround?); can't confirm ALSC H/V should load via MLOAD without vendor/HW; changing it alters ALSC on the normal path) | `mhal/mload/hal/mercury6/src/hal_mload.c` | `ISP_MLoadApply` skips SRAM ids 0 and 1 (`k > M6_MLOAD_ID_ALSC_V`), so ALSC H/V tables set via TableSet/ShadSet are never loaded and their dirty flags never clear | wrong data | normal use |
| 4 | open | `mhal/mload/drv/src/linux/mload_module.c` | `mload_release` (the /dev/mload close handler, not module exit) frees `g_ptSysfsMloadBuff` without setting it to NULL; the next write memcpys into freed memory, the `sram` sysfs read reads it, and a second close double-frees it | crash | debug proc only |
| 4 | open | `mhal/mload/drv/src/linux/mload_module.c` | `mload_fwrite` does not check `vmalloc(size)`, runs `sscanf("%s ...")` on a non-NUL-terminated buffer with an unbounded `%s` into `cmd[64]` (stack overflow), and returns 0 when `copy_from_user` fails | crash | debug proc only |
| 4 | open | `mhal/mload/drv/src/linux/mload_module.c` | The `mload_ut_auto` command only logs when either `CamFsOpen` fails, then still uses both files and calls `CamFsClose` on the NULL handle(s) | crash | debug proc only |
| 5 | open | `mhal/mload/drv/src/common/drv_mload.c` | `_DrvIsp_MLoadNewCfg` frees a recycled entry whose buffer is NULL but never decrements `iMloadAllocatedCounter`, so the used/allocated statistics drift | wrong data | error path |

## mhal/neon

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | skipped (the only caller (vcodec drv_venc_wrapper.c:1105, a non-NEON compilation unit) already wraps the call in kernel_neon_begin()/kernel_neon_end(), the layout Documentation/arm/kernel_mode_neon.txt recommends; adding it inside the NEON unit would be unsafe (compiler may use NEON regs outside the bracket)) | `mhal/neon/drv/venc_neon/venc_drv_neon.c` | `MHAL_NEON_VENC_ACCMAP` executes NEON instructions in kernel context without `kernel_neon_begin()`/`kernel_neon_end()`, corrupting the interrupted user task's VFP/NEON state (or trapping if VFP is off) | crash | normal use |

## mhal/panel

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxInit` sets `gbPnlCtxInit` before allocating and leaves it set when an allocation fails, so later calls report success and `DrvPnlCtxAllocate` memsets the NULL/freed `pstHalCtx`/`pstHwCtx`/`pstHalUnfdCtx` | crash | error path |
| 2 | fixed | `mhal/panel/drv/pnl/src/drv_pnl_ctx.c, mhal/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxGet` and `DrvPnlCtxAllocate` read `*pCtx` when `pAllocCfg` is NULL without having initialised it, so they can return success with the caller's garbage pointer | crash | error path |
| 3 | fixed | `mhal/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransUnifiedParamToMhal` overwrites `u8PolCh0..4` with `enCh[]` and never fills `u8SwapCh0..4`, so the unified-param getter returns wrong polarity and no lane swap | wrong data | normal use |
| 3 | fixed | `mhal/panel/drv/pnl/src/drv_pnl_if.c, mhal/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransDrvCurrentConfigToHal` copies HAL->MHAL and `...ToMhal` copies MHAL->HAL, so `DrvPnlIfSetDrvCurrentConfig` zeroes the caller's `u16Val` and sends 0 to the HAL | wrong data | normal use |
| 3 | fixed | `mhal/panel/drv/pnl/src/drv_pnl_if.c, mhal/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransParamToMhal` has no BT1120 entry in its link-type chain (BT1120 is reported back as TTL) and never copies `eCh4` | wrong data | normal use |
| 3 | fixed | `mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlSetFrameColorEn` resolves the per-context register into `u32Reg` but then writes the hard-coded `REG_DISP_TOP_OP2_0_1C_L`, so context 1 never gets its frame colour enabled | wrong data | normal use |
| 3 | fixed | `mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlSetTgenExtHsEn` passes `REG_DISP_TOP_OP2_1_10_L` for both contexts, so context 0 programs the context-1 register | wrong data | normal use |
| 3 | fixed | `mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlSetRGBPadMux` tests `else if (E_HAL_PNL_OUTPUT_565BIT_MODE)` (a non-zero constant), so every non-8-bit format sets the 565 pad-mux bit | wrong data | normal use |
| 3 | fixed | `mhal/panel/hal/mercury6/src/hal_pnl.c, mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlSetRgbSwap` and `HalPnlSetRgbMlSwap` pass `REG_DISP_TOP_OP2_0_7E_L` for both contexts, so context 1 programs context 0's swap register | wrong data | normal use |
| 3 | deferred (parenthesising NS_TO_CYCLE alone still gives garbage: ui/cycle_time are in ps while the constants are ns, so HsZero/ClkZero (and HsPrpr/HsTrail/ClkHsPost) need a reworked formula verified on a DSI panel; only reached when the panel config leaves these timings 0) | `mhal/panel/hal/mercury6/src/hal_pnl.c, mhal/panel/hal/mercury6/src/hal_pnl.c, mhal/panel/hal/mercury6/src/hal_pnl.c` | `NS_TO_CYCLE` does not parenthesise `n`, so the default MIPI DSI HsZero and ClkZero timings compute `a - prpr*cycle*1000` instead of `(a - prpr*cycle)*1000` (`HalPnlSetMipiDsiPhyTimConfig` auto path) | wrong data | normal use |
| 5 | open | `mhal/panel/drv/pnl/src/linux/pnl_module.c` | `_DrvPnlModuleInit` ignores the `alloc_chrdev_region` result and only does `cdev_init`/`cdev_add` when the class already existed, otherwise it creates a device node with no cdev behind it | leak | error path |
| 6 | open | `mhal/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxFree` clears `pstHalUnfdCtx` with `sizeof(DrvPnlCtxHwContain_t)` instead of `sizeof(DrvPnlUnifiedParamConfig_t)`; harmless because Allocate clears it fully | cosmetic | normal use |
| 6 | open | `mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlSetTtlPadCotnrol` writes `(u32Drv>16)` instead of `(u32Drv>>16)`; both callers pass 0, so it has no effect today | cosmetic | dead code |
| 6 | open | `mhal/panel/hal/mercury6/src/hal_pnl.c` | `HalPnlGetMipiDsiShortPacket` busy-waits twice on DSI_CMD_DONE with no timeout; the function has no callers | hang | dead code |
| 6 | open | `mhal/panel/hal/mercury6/src/hal_pnl_if.c` | With `HAL_PNL_CLK_NUM` 0 the zero-length `bEn[0]`/`u32Rate[0]` in `HalPnlClkConfig_t` alias `u32Num`, so `_HalPnlIfSetClkSetConfig`/`_HalPnlIfGetInfoClkGetConfig` read and write the count field; every caller sits under `if(HAL_PNL_CLK_NUM)` | wrong data | dead code |

## mhal/rgn

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/rgn/hal/mercury6/src/hal_rgn_common.c, mhal/rgn/hal/mercury6/src/hal_rgn_common.c` | `HalRgnWrite2Byte` and `HalRgnWrite2ByteMsk` only log "Cnt overflow" when the 32-entry CMDQ buffer fills and keep appending past the end of the `CamOsMemAlloc(8*32)` buffer until `HalRgnUpdateReg` flushes. | crash | normal use |
| 2 | fixed | `mhal/rgn/hal/mercury6/src/hal_cover.c, mhal/rgn/drv/src/drv_cover.c` | The cover window id (`eLayer` from `MHAL_RGN_CoverSetWindow/SetColor/Enable/Disable`) is never range-checked in mhal_rgn/drv_cover (which index `tCoverWinsSet[eWinId]`), and `HalCoverSetWindowSize/SetColor/SetEnableWin` only reject `== E_HAL_COVER_BWIN_ID_NUM`. | crash | error path |
| 3 | fixed | `mhal/rgn/drv/src/drv_gop.c` | `DrvGopInitCscConfig` keeps per-GOP init bits for 10 GOPs in a `static unsigned char`, so `1 << 8`/`1 << 9` are lost and the CSC config of GOP 8 and 9 is reset to OFF on every GOP (re)init. | wrong data | normal use |
| 3 | fixed | `mhal/rgn/hal/mercury6/src/hal_gop.c` | `HalGopSetAlphaPointVal` returns `&u8ConstantAlpahValue` for `E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0`, so a gwin's ARGB1555 alpha0 shadow aliases its constant-alpha shadow and `DrvGopSetAlphaBlending` compares and overwrites the wrong value. | wrong data | normal use |
| 4 | open | `mhal/rgn/drv/src/linux/rgn_proc.c` | `_RgnPorcGopCsc` ignores `kstrtol` failures, so an invalid id leaves `GopId` uninitialised and it goes to `MHAL_RGN_GopSetCscConfig`, whose `_MHAL_RGN_GopTransId` indexes `geGopIdFromOsd[eGopId]` without a bound. | crash | debug proc only |
| 4 | open | `mhal/rgn/drv/src/linux/rgn_proc.c, mhal/rgn/drv/src/linux/rgn_proc.c` | `rgn_gop_store` copies `count` bytes into an unterminated `CamOsMemAlloc(count)` buffer and `_RgnProcParsingCommand` runs `strsep`/`strlen` past it, then writes `argv[argc-1][len-1]` which is one byte before the token when the last token is empty. | crash | debug proc only |
| 5 | open | `mhal/rgn/drv/src/drv_gop.c, mhal/rgn/drv/src/drv_osd.c` | `DrvGopUpdateBufferXoffset` returns TRUE when `_DrvGopTransGwinId` rejects the gwin id, and `DrvOsdSetEnable` returns TRUE for an invalid OSD id. | wrong data | error path |
| 5 | open | `mhal/rgn/drv/src/linux/rgn_proc.c` | `RgnSysfsInit` failure path removes `"dbglvl"` but the entry is created as `"dbglv"`, and never removes the `mrgn` directory on failure. | leak | error path |
| 5 | open | `mhal/rgn/drv/src/linux/rgn_proc.c` | `rgn_dbglv_store` never NUL-terminates `buf[16]` before `CamOsStrtol`, so trailing stack bytes can be parsed into `gbrgndbglv`. | wrong data | debug proc only |
| 5 | open | `mhal/rgn/drv/src/linux/rgn_proc.c` | `RgnDebugCoverShow` labels cover entries with `PARSING_RGN_PORT(i)` (OSD port names) while `_tCoverLocSettings` is indexed by HAL cover id, so e.g. cover 5/6 print as "LDC"/"Port4". | wrong data | debug proc only |
| 5 | open | `mhal/rgn/drv/src/mhal_rgn.c` | `MHAL_RGN_SetGopBindOsd` returns `0xFF` on failure while the rest of the MHAL_RGN API returns -1. | wrong data | error path |
| 6 | open | `mhal/rgn/hal/mercury6/src/hal_gop.c` | `HalGopCheckIdSupport` uses `eGopId > E_HAL_GOP_ID_MAX`, accepting `E_HAL_GOP_ID_MAX` itself as valid (would index `_tGopLocSettings[10]`); current MHAL callers already reject UNBIND (=10) so it is latent. | crash | dead code |
| 6 | open | `mhal/rgn/hal/mercury6/src/hal_gop.c` | Format/name strings in hal_gop.c are misspelt: "YV7Y8", "TGBA5551", "RGBA444" (lines 43-46) and "UNKNOWIN" (line 609). | cosmetic | normal use |

## mhal/sensorif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorAeNotify` writes `pSensor->snr_pad_group` before the `if (pSensor && ...)` NULL check | crash | error path |
| 2 | fixed | `mhal/sensorif/drv/src/linux/sensorif_module.c` | `mstar_sensorif_probe` memsets the `CamOsMemAlloc` result without a NULL check, ignores `misc_register` failure, and calls `CamDeviceCreateFile(pdata->sysfs_dev, ...)` with NULL when `alloc_chrdev_region` fails; always returns 0 | crash | error path |
| 4 | open | `mhal/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_SetAnadecSrcAttr` on an invalid format writes `MHAL_SNR_ANADEC_FORMAT_NUM` into the caller's input `psrcAttr->eFormat` and leaves the local at 0 (NTSC), so the driver is still called with NTSC; its three warnings also print the zeroed local instead of the input value | wrong data | error path |
| 4 | open | `mhal/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorSetSkipFrame` sets `u8SkipEn = 1` before `DrvVif_SNRPad2GroupID` and returns -1 on failure without clearing it, so every later skip request on that pad fails with "still skip frame" | wrong data | error path |
| 4 | open | `mhal/sensorif/drv/src/linux/sensorif_module.c` | `sensorif_fwrite` does not check `vmalloc(size)`, and runs `sscanf(k_buf, "%s", cmd)` and `DrvSensorIfUt(k_buf)` on a non-NUL-terminated buffer with an unbounded `%s` into `cmd[32]` (stack overflow) | crash | debug proc only |
| 5 | open | `mhal/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_GetEarlyInitSnrInfo` sets `bEarlyInit = (DrvSensorIsEarlyInitEnabled() != -1)`, but that stub returns only 0/1, so it always reports early-init enabled (line 115 uses `? 1 : 0` correctly) | wrong data | debug proc only |
| 5 | open | `mhal/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorGetID` reads `gDrvSensorCtx[nSNRPadID].nPlaneMode` in its declaration, before the `nSNRPadID >= 4` range check (out-of-bounds read of a static array) | wrong data | error path |
| 6 | open | `mhal/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_GetFPS_x1000` returns the same value as `MHal_SNR_GetFPS` (no x1000 scaling); no in-tree caller | wrong data | dead code |
| 6 | open | `mhal/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorGetAnadecSrcAttr` format warning prints the not-yet-set output `psrcAttr->eFormat` instead of `stBt656SrcType.eFormat` | cosmetic | error path |

## mhal/vcodec

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/vcodec/drv/common/drv_codec_module.c` | `codec_irq_handler`: on "No codec inst exist" it returns NULL before the `W5_VPU_VINT_REASON_CLR`/`VINT_CLEAR` writes, so the interrupt stays asserted (IRQ storm). | hang | error path |
| 2 | fixed | `mhal/vcodec/drv/common/linux/drv_venc_module.c` | `venc_dev_init` dereferences `venc_dev->clk_enabled` even though it NULL-checks `venc_dev` above (NULL after a failed probe that still returned 0). | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/linux/ramlog_host.c, ` | `RamlogHandler` logs the allocation failure but still `memcpy`s into the NULL `ramlog_mm`. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/misc/mhal_venc_debug.c` | `WriteRegVCE` loops forever (printing) while the VCORE ready register reads 0xFFFFFFFF; reached from the HW-timeout debug dump. | hang | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/vdi/vdi.c, , ` | `codec3_wait_bus_busy`, `codec3_wait_vcpu_bus_busy` and `codec3_wait_interrupt` ignore their `timeout` argument and spin forever if the hardware never reports ready. | hang | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuEncParaChange` returns `RETCODE_VPU_RESPONSE_TIMEOUT` without `UnlockCore`, so the next VPU call deadlocks. | hang | error path |
| 3 | skipped (SKIP_* values (0x11/0x13/0x14) are mode codes, not flags; OR-ing would make invalid modes; Chips&Media reference assigns too; SVAC bits irrelevant on M6) | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuDecode` assigns `modeOption = SKIP_TEMPORAL_LAYER`, overwriting thumbnail/skip-frame/SVAC layer bits set above. | wrong data | normal use |
| 4 | open | `mhal/vcodec/drv/common/linux/drv_venc_sys.c, ` | `venc_sys_clock_get`: the `continue` skips `clk_max -= 16000000`, so the sysfs read spins forever holding `tGetBitsSem` if the rounded rate is <=1 or a disabled source; it also reads `venc_dev->clocks` before the NULL check. | hang | debug proc only |
| 4 | open | `mhal/vcodec/drv/common/linux/drv_venc_sys.c, ` | sysfs store handlers use unbounded `sscanf("%s")` into stack buffers (`ven_log_filter_set` str[32], `venc_param_set` type[128]). | crash | debug proc only |
| 4 | open | `mhal/vcodec/drv/common/linux/drv_venc_sys.c, , ` | `venc_param_set` indexes `p_mctx[param1]` with the user's channel id unchecked; the AVC "mblv" branch compares `cuLevelRCEnable` but writes `mbLevelRcEnable`. | crash | debug proc only |
| 4 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c` | `CheckEncCustomGopParamValid`: the second loop checks `picParam[ei]` (stale index from the first loop) instead of `picParam[i]`, so invalid custom GOP entries pass. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/common/linux/drv_venc_module.c, ` | `venc_probe` jumps to `_dev_fail` after `CamDeviceCreate` or `request_irq` fails with `err` still 0, so the probe reports success. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/common/linux/drv_venc_sys.c` | `venc_sys_clock_set` clamps every clock type (2nd PU, AXI) to the HW `clk_max`. | wrong data | debug proc only |
| 5 | open | `mhal/vcodec/drv/common/linux/drv_venc_sys.c; mhal/vcodec/drv/jpe/common/linux/drv_jpe_sys.c` | `_sys_mutex` and `jpe_sys_mutex` are locked in `*_sys_init/deinit` but never `CamOsMutexInit`ed (works only while uncontended). | hang | normal use |
| 5 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuDecGetResult`: the fallback `frameCycle` is not multiplied by `cyclePerTick` (and the tick registers are read twice). | wrong data | debug proc only |
| 6 | open | `mhal/vcodec/drv/common/drv_codec_module.c` | `codec_irq_handler` INT_WAVE5_ENC_LOW_LATENCY path dereferences `pEncCtx` without the NULL check the other paths have (NULL only if a decoder instance raised it). | crash | dead code |
| 6 | fixed | `mhal/vcodec/drv/common/drv_codec_module.c, ` | inst[%d] going wrong INT_BSBUF_FULL at status:%x is printed without the status argument (encoder and decoder paths). | cosmetic | error path |
| 6 | open | `mhal/vcodec/drv/common/linux/drv_venc_module.c` | `venc_probe` stores every IORESOURCE_MEM entry into `reg_banks.base[6]` with no bound on `idx` (only a DT with more than 6 reg entries can overflow it). | crash | error path |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vcodec/drv_codec40_common.c` | `codec_load_firmware` goes on to the version comparison after "file size err", printing a misleading version-mismatch message (it still returns -1). | cosmetic | error path |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/product.c` | `ProductCheckEncOpenParam` returns `RETCODE_UNKNOW_COMMAND` for an invalid custom GOP without the error print the other checks have. | cosmetic | error path |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapifunc.c` | `CheckDecOpenInfo` tests `coreIdx > MAX_NUM_VPU_CORE`, accepting `coreIdx == 1` (callers always pass 0). | crash | dead code |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapifunc.c, ` | `ConfigSecAXIWave`: the bitstream stage reuses a stale `size` for codec modes it does not list (e.g. AVC on 512/515/525) and the VP9 line-buffer stage drops CnM's `lumaSize *= 2`; neither product/codec combination is used on M6 (521, AVC/HEVC). | wrong data | dead code |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/wave/wave5.c, , , , ; mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | Log text: register-FB debug print ignores `svcBLbaseIdx`; `Wave5VpuReset` dual-core timeout path returns without the "VpuReset Error" message; typos "osslessCoding", "srcFoermat", "muti slice". | cosmetic | error path |
| 6 | open | `mhal/vcodec/hal/common/hal_math.c` | `fExp` warns about a zero result for negative exponents and then divides by it anyway; `fExp`/`fPow64` have no callers in the tree. | crash | dead code |

## mhal/vdec

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/vdec/mhal_vdec.c` | `MHAL_VDEC_DestroyDevice` returns `E_MHAL_ERR_NOT_SUPPORT` with `g_codec_dev_mutex` held when `VPU_DeInit` fails. | hang | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/vdec/mhal_vdec.c, ` | `MHAL_VDEC_CreateInstance` calloc failure jumps to `ERROR`, which unlocks `g_codec_dev_mutex` that was never locked. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/vdec/mhal_vdec.c, , , , , ` | MHAL_VDEC entry points read the context before (or inside) their NULL checks: `StreamOff` reads `state`, `CompletSeqInit` reads `pHandle->coreIdx`, the NULL-path messages of `SeqInit`/`SeqDeinit`/`SeqChange` read `u8CtxId`, and `DecodeOneFrame`'s debug print reads `pHandle`. | crash | error path |
| 3 | fixed | `mhal/vcodec/drv/sstar_v2/vdec/mhal_vdec.c` | `MHAL_VDEC_DecodeFrameDone` increments `stDecStatics[4].total_frame` on a 4-entry array, writing into the following `stFWDecPfStat` field every frame. | wrong data | normal use |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vdec/mhal_vdec.c, , , , , , ` | Log text: "Please call ... (%d)" messages pass `__FUNCTION__` first; "scale height ... larger than pic height" prints the scale width (and "n\n"); `SetBSRdPtr`/`GetBSBuffer` print `eError` (0) instead of `eResult`; `DestroyInstance`/`SeqChange` print `err = 0`. | cosmetic | error path |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapi.c` | `VPU_InitWithBitcode` clears `s_pusBitCode`/`s_bitCodeSize` instead of saving them, so `VPU_Init` and `VPU_SleepWake` would get no firmware; neither has a caller. | wrong data | dead code |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapi.c` | `DecRegisterFrameBuffer`: for SVAC spatial SVC `totalNumOfFbs` can reach 93 and is copied into the 62-entry `frameBufPool`; SVAC is never opened by mhal_vdec (AVC/HEVC only). | crash | dead code |
| 6 | open | `mhal/vcodec/drv/sstar_v2/vpuapi/vpuapi.c, , , ` | `VPU_DecGiveCommand`: SET_USERDATA_REPORT_MODE and DEC_GET_DISPLAY_OUTPUT_INFO dereference/index `args` unchecked (index may be negative), SET_VIRT_ADDR_REP_USERDATA no longer attaches the buffer, DEC_SET_TEMPORAL_ID_MODE stores nothing; none of these commands is issued in the tree. | crash | dead code |

## mhal/venc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_DestroyDevice` returns `E_MHAL_ERR_NOT_SUPPORT` with `g_codec_dev_mutex` still held when `VPU_DeInit` fails. | hang | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` returns 0 (success) without setting `*phInst` when `Vpu_GetCodecInstance` fails (all instances in use), so the caller uses a garbage handle. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `MHAL_VENC_Wrapper_CreateInstance`: the calloc-failure goto reaches `CREATE_INSTANCE_FAIL`, which unlocks `g_codec_dev_mutex` that was never locked. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `MHAL_VENC_Wrapper_SetDevConfig` HW_RESET and HW_PRERESET dereference `pstParam` (and HW_RESET `hDev`) without a NULL check, unlike the other cases. | crash | error path |
| 2 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `SetEncPicParam`/`MHAL_VENC_CalcRefType` compute `% refLongtermPeriod` without a zero check; `refLongtermPeriod = u32Enhance + 1` wraps to 0 for `u32Enhance = 0xFFFFFFFF`. | crash | error path |
| 3 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_DestoryInstance` decrements `venc_dev->inst_cnt` outside `g_codec_dev_mutex` (CreateInstance increments it under the mutex), and never NULL-checks `MHAL_VENC_Get_GDev()`. | wrong data | normal use |
| 3 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `calculateVuiTimingInfo` takes the frame-rate numerator as `frameRateInfo & 0xff` while the field is 16 bits, so VUI timing is wrong for numerators above 255 (e.g. 30000/1001). | wrong data | normal use |
| 3 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_SetParam` silently ignores user settings: H.265 VUI never copies `stVuiAspectRatio` (aspect ratio/overscan), and AVBR `u32MaxStillQp` is never read. | wrong data | normal use |
| 3 | fixed | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `MHAL_VENC_Wrapper_GetParam`: CROP never sets `stCropCfg.bEnable`, and ROI-area never sets `stAttrRoiArea.bAbsQp`, so the caller gets stale values. | wrong data | normal use |
| 4 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_EncodeOneFrame` entry VEN_DBG reads `pCtx->pHandle` before the `!pCtx` check (only evaluated at debug log level). | crash | debug proc only |
| 4 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `MHAL_VENC_Wrapper_SetParam`: I_SPLIT_CTL writes `u32SliceRowCount` before the version check fails; an invalid `eRoiMode` returns ILLEGAL_PARAM but still resets the custom-map options. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` frees the context when `VPU_GetProductInfo` fails but never releases the codec instance taken by `Vpu_GetCodecInstance`. | leak | error path |
| 5 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_GetDevConfig` prints "E_MHAL_VENC_CLK is not support" for the CLK types and returns 0. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, ` | `MHAL_VENC_Wrapper_GetParam`: H.265 DBLK returns -1 (not an MHAL error code); an unknown source format logs an error and reports NV12 with success. | wrong data | error path |
| 5 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, , , , , , , , , ` | `MHAL_VENC_Wrapper_SetParam` rejects bad input (`_PutUserData` failure, SEI/VUI buffer not ready, intra-refresh line*gop, entropy I!=P, baseline+CABAC, H264/H265 TRANS range, MD info) with an error message but leaves `eError` 0. | wrong data | error path |
| 6 | open | `mhal/vcodec/drv/sstar_v2/venc/drv_venc_wrapper.c, , , , , , , , , , ` | Log text: "Please call ... (%d)" messages pass `__FUNCTION__`/line before the value; SEI log uses `%llx` for a 32-bit address; "VLC BUFFER FULL (%d)" passes 0; user-data "overflow max 4" while the limit is 1; TRANS prints "s32CrQpOffset" twice; crop error prints X,W,Y,H; MD_INFO NULL test is on an array (never NULL) and lacks \n; miu-protect warning lacks \n; ReleaseMemory logs "free vbVuiBuf" for vbInstCommonBuf. | cosmetic | normal use |

## mhal/vif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/vif/drv/mhal/mhal_vif.c` | The three static mutexes `gVIFDevConfLock`, `gVIFDevEnLock`, `gVIFPortLock` are never passed to `CamOsMutexInit` (`MHal_VIF_Init` has none), yet every DevSetConfig/DevEnable/PortSetConfig locks them; the CamOs wrapper then warns and dumps a stack on every lock (or locks an uninitialised `struct mutex`, whose zeroed wait list crashes under contention) | crash | normal use |
| 1 | fixed | `mhal/vif/drv/src/common/drv_vif_frame_handler.c` | `uUpdateField[8][8]` is indexed by ring `idx`, but the ITU ISR passes `nPipe + 8` for port 1; in field mode (tag & 0x40) writes at 106/108 and in `FiledModeTrigger` (68) go past the array into `pFuncGetPts`, which is then called as the PTS callback | crash | normal use |
| 1 | fixed | `mhal/vif/drv/src/drv_vif.c` | `DrvVif_setChnFPSBitMask` indexes `SHM_Ring` by physical channel (`nPhyChn + 8` for port 1), but the ring is indexed by pipe (`nPipe + port*8`, as in `DrvVif_QueueFrameBuffer`/`resetSHMRingByChnID(pipe)`); the FPS mask lands on the wrong ring, and port 1 on channels 8-15 writes past the 16-entry `gstRingBuf` | crash | normal use |
| 2 | fixed | `mhal/vif/drv/src/drv_vif.c` | `DrvVif_QueueFrameBuffer` ignores the `DrvVif_GetPipeByPhyChn` result; when the channel has no pipe yet, `nPipe` is 0xFF and `SHM_Ring[0xFF(+8)]` is read and written far out of bounds | crash | error path |
| 2 | fixed | `mhal/vif/hal/mercury6/src/hal_isp_vif.c` | `HalVifIsp_Init` dereferences the `VifIspSysMalloc` result without a NULL check | crash | error path |
| 2 | fixed | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_ChnID2PhyChn` (413) and `HalVif_PhyChn2ChnID` (424) check `> VIF_CHANNEL_NUM`, so 16 passes and is then used to index `g_VIFReg[]`, `SHM_Ring[16]` and the other per-channel arrays | crash | error path |
| 3 | fixed | `mhal/vif/drv/src/drv_vif.c` | `DrvVif_CtxInit` resets only `work_mode[0..3]` of the 16 per-device work modes (it shares the 4-iteration loop with `intf_mode`), so devices 4-15 start as 0 = `E_MHAL_VIF_WORK_MODE_REALTIME` and keep stale modes across re-init | wrong data | normal use |
| 3 | fixed | `mhal/vif/drv/src/linux/vif_sys_linux.c` | `DrvVif_Init_Common` calls `cpumask_set_cpu(1, &_2nd_cpu_mask)` on an uninitialised stack cpumask, so the VIF IRQ affinity hint carries random CPU bits | wrong data | normal use |
| 3 | fixed | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_SensorFormatGroup` reads `reg_vif_ch0_cfg_rd` to keep the frame-mask bits without first setting `cfg_re` and waiting, so it writes back the stale latch value; called right after `HalVif_FrameMask`, it can restore the old frame mask | wrong data | normal use |
| 3 | fixed | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_FrameMask` has no case for `VIF_FRAMERATE_QUARTER`, so a quarter frame rate from `DrvVif_DevSetConfig` (drv_vif.c:1190) falls to the "unsupport frame rate" default and runs at full rate | wrong data | normal use |
| 4 | open | `mhal/vif/drv/src/common/vif_ut.c` | The vif_ut `autotest` command divides `1000000000 / s32FpsX1000` with no zero check (missing or 0 fps argument -> divide by zero) | crash | debug proc only |
| 4 | open | `mhal/vif/drv/src/linux/vif_sys_linux.c` | `vif_fwrite` does not check `vmalloc(size)`, and runs `sscanf(k_buf, "%s", cmd)` plus `DrvVifUt(k_buf)` on a non-NUL-terminated buffer with an unbounded `%s` into `cmd[32]` (stack overflow) | crash | debug proc only |
| 5 | open | `mhal/vif/drv/src/common/drv_vif_isr.c` | `DrvVif_IrqUpdateTimeStamp` computes `tRes.nSec * 1000000000 + tRes.nNanoSec` in 32-bit arithmetic before storing it into u64, so the timestamp wraps about every 4.29 s and the reported frame interval is wrong across the wrap | wrong data | debug proc only |
| 5 | open | `mhal/vif/drv/src/common/drv_vif_isr.c` | `DrvVif_IntGet` never fills `u32FallingCnt` or `u32TotalPixCnt`, so callers (vif_ut autotest) read uninitialised stack values; `DrvVif_IntShow` (54) labels the frame-start count `nVifIntCnt[0]` as "VREF_FALLING" | wrong data | debug proc only |
| 5 | open | `mhal/vif/drv/src/common/vif_ut.c` | vif_ut `alloc_buf`/`free_buf` fetch the allocator with `DrvVifGetSysMemAlloc` but never call `alloc`/`free`, so alloc_buf records address 0 and the buffer commands do nothing | wrong data | debug proc only |
| 5 | open | `mhal/vif/drv/src/linux/vif_sys_linux.c` | `DrvVif_Init_Common` only logs failures of `ioremap`, `request_irq`, `misc_register` and `alloc_chrdev_region` (then calls `vif_create_attr_file(NULL)`) and always returns 0 | wrong data | error path |
| 5 | open | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_ShowInfo` sets `cfg_addr = 0` (2709, 2717) instead of `nPhyChn % 4`, so the pixel format and crop it shows for sub-channels belong to VC0; it also indexes the 4-entry `_PixFmt` with `(rd & 0xFF) >> 4` (up to 15) instead of `(rd >> 4) & 0x3` | wrong data | debug proc only |
| 6 | open | `mhal/vif/drv/mhal/mhal_vif.c` | The "mask already set" debug print in `MHal_VIF_InputMask` calls `DrvVif_CheckMaskStatus` a second time instead of reusing the value | cosmetic | normal use |
| 6 | open | `mhal/vif/drv/src/common/bufptr.c` | `BufPtrInit` dereferences the `CamOsMemAlloc` result without a NULL check; no caller | crash | dead code |
| 6 | open | `mhal/vif/drv/src/common/drv_isp_dma_vif.c` | `DrvVifIsp_PreviewRAWStoreMode` ignores `in_prec` and always programs `ISP_DATAPRECISION_1T4P_16`; no caller | wrong data | dead code |
| 6 | open | `mhal/vif/drv/src/drv_vif.c` | `DrvVif_QueueFrameBuffer` sets `SHM_Ring[mcu_chn].nEnable = 1` and then tests it for 0, so the "not ready to enqueue" check is dead | wrong data | dead code |
| 6 | open | `mhal/vif/drv/src/drv_vif.c` | `_DrvVif_BppBayerIDtoFormat` ignores `eBayerID` and returns RG/GR/BG/GB by bit depth only; no caller | wrong data | dead code |
| 6 | open | `mhal/vif/drv/src/drv_vif.c` | drv_vif.c log strings: `DrvVif_GroupEnable` (1056) and `DrvVif_GroupDisable` (1100) formats have one more `%d` ("chn %d") than arguments; "Portd%" at 2174 is a broken conversion; typos "dose" (1426), "Invaild" (1073 etc.), "Waititg" (3063) | cosmetic | normal use |
| 6 | open | `mhal/vif/drv/src/linux/drv_vif_mem_alloc.c` | `_DrvVifSysMfree` passes `pHnd->pPhys` to `CamOsDirectMemRelease`, which expects the virtual address; `_DrvVifSysMalloc` logs phys/MIU under the labels "miu"/"virt". Only reachable through the vif_ut allocator, which is never invoked | leak | dead code |
| 6 | open | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_IspClkCtrl` calls `CamOsPrintf("%s ISP_CLK:%d\n", nFreq)`, so `%s` receives the enum value (would oops); no caller | crash | dead code |
| 6 | open | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_PhyChn2ChnID` (426) and `HalVif_ChnID2DevID` (437) log the output pointer (`nChnID`/`nDevID`) with `%d` instead of the input number | cosmetic | error path |
| 6 | open | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_TotalLineCount` returns `total_line_cnt1` where `_cnt0` is used everywhere else (ShowInfo, GetInfo); `HalVif_ITU_TDM_IrqRawStatus` (1828) reads the plain `irq_raw_status` without a mask. Neither has a caller | wrong data | dead code |
| 6 | open | `mhal/vif/hal/mercury6/src/hal_vif.c` | `HalVif_FIFOMerge` writes `~u32MergeEn` (inverted) for groups 0/2 and forces 1 for groups 1/3; the only caller passes (3, 1), so the live result is unaffected | wrong data | dead code |

## mhal/vpe

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `mhal/vpe/drv/scl/src/drv_scl.c, mhal/vpe/hal/mercury6/scl/src/hal_scl_if.c` | `_DrvSclIfFillMhalCtxSclInstance` sets `eInMode = E_HAL_SCL_INPUT_MODE_NUM` (6) for PAT input on device 2/3 and only logs "Not Support", after which `eAlreadyRealTimeBind[pstMhalCtx->eInMode]` (size 6) is read/written out of bounds; it also logs "Not Support" for valid MAP input on device 0. | wrong data | error path |
| 2 | fixed | `mhal/vpe/drv/scl/src/drv_scl_ctx.c` | `DrvSclCtxInit` memsets each `pvSramTbl[i]` right after `DrvSclOsMemalloc` without a NULL check, and on the later "Allocate General Ctx Fail" exit leaks all general-context buffers (and leaves `m_bCtxInit` TRUE). | crash | error path |
| 3 | fixed | `mhal/vpe/drv/scl/src/drv_scl.c` | `_DrvSclIfSetSizeHandler` only picks `E_HAL_SCL_FILTER_SELFDEFINED` when the already-stored `stFilterCfg[port].pvCfg` is non-NULL, but it starts NULL and is cleared for every other type, so a user-defined filter is always replaced by AUTO. | wrong data | normal use |
| 3 | fixed | `mhal/vpe/drv/scl/src/drv_scl.c` | `_DrvSclIfSetRotHandler` passes the `eOutMode` bitmask to `_DrvSclIfGetHalPortId` as a port id, so it writes the wrong `enRot[]` slot, or `enRot[8]` (one past the array, into `bMirror[]`) for ROT/multi-port output modes. | wrong data | normal use |
| 3 | skipped (0xFF mask may be a deliberate one-hot low-latency select; nothing ever clears these bits, so a per-bit mask would leave stale enables; needs register spec) | `mhal/vpe/hal/mercury6/scl/src/hal_scl.c` | `_HalSclDmaSetOutputMatchline` writes `1 << enPortId` with mask 0xFF to 0x12103A, clearing the match-line enables of every other low-latency port. | wrong data | normal use |
| 5 | open | `mhal/vpe/drv/MI_HAL/src/mhal_vpe.c` | `MHalVpeSclGetIrqNum` returns TRUE when `piIrqNum` is NULL. | wrong data | error path |
| 5 | open | `mhal/vpe/drv/scl/src/drv_scl.c` | `DrvSclIfPreCropConfig` ignores the return of `_DrvSclIfExecSetSizeFunc` (always reports success), and its `< E_HAL_SCL_OUTPUT_PORT_NUM` check makes the `E_MHAL_SCL_PORT_MAX` global-crop branch of `_DrvSclIfSetCropHandler` (line 467) unreachable. | wrong data | error path |
| 5 | open | `mhal/vpe/drv/scl/src/drv_scl_debug.c` | `DrvSclDebugProcShow` uses a static rotating instance counter: after the wrap it shows instance 0 again and appends with `+=` while writing from `buf` start; the "vpeisp" branch of `DrvSclDebugSetMsgDbgLevel` (line 704) is empty. | wrong data | debug proc only |
| 5 | open | `mhal/vpe/drv/scl/src/drv_scl_irq.c` | `DrvSclIrqGetActiveBuf` fills the addresses but always returns FALSE. | wrong data | normal use |
| 5 | open | `mhal/vpe/hal/mercury6/scl/src/hal_scl.c` | `_HalSclHwSetPatGen`'s third height branch tests `u16HActive < 0x2000` instead of `u16VActive`, giving the wrong pattern block height for tall patterns. | wrong data | debug proc only |
| 5 | open | `mhal/vpe/hal/mercury6/scl/src/hal_scl_debug.c` | `HalSclDebugFuncExec` only handles JPE2SC_RDY/VEN2SC_RDY when `bEnable` is 0, so the debug command can clear but never set them, and RESET/DDA/DMA/HVSP function types are silently ignored. | wrong data | debug proc only |
| 6 | open | `mhal/vpe/drv/scl/src/drv_scl_irq.c` | `DrvSclIrqIsrHandler`'s last debug print passes the 32-bit `enIrqTopType` to `Top [%llx]`, shifting all following values; `GetIsCMDQIdle` (line 474) prints a u16 with `%hhx`. | cosmetic | normal use |
| 6 | open | `mhal/vpe/drv/scl/src/linux/drv_scl_os.c` | drv_scl_os helpers have defects on paths nothing reaches today: `DrvSclOsObtainMutex(SCLOS_WAIT_FOREVER)` returns FALSE after locking, `DrvSclOsCreateMutex`/`DrvSclOsTsemInit` return `MAX\|prefix` instead of -1 when full (lines 332, 365) and never store a name, `DrvSclOsTsemInit` ignores `nVal` (361), `DrvSclOsDeleteEventGroup` has no prefix/range check (796), `DrvSclOsDirectMemAlloc` passes NULL name (1083). | wrong data | dead code |
| 6 | open | `mhal/vpe/hal/mercury6/scl/src/hal_scl.c` | `HAL_SCL_INFO` prints (e.g. `_HalSclSetBindMux` "Port [%d] Reg:[%hx]" and `HalSclHwSwReset` "Reset Abort" at line 3991) are unconditional KERN_DEBUG printk calls, not gated by the debug level. | cosmetic | normal use |
| 6 | open | `mhal/vpe/hal/mercury6/scl/src/hal_scl_if.c` | `_HalSclSetRotationCfg` passes the string from `PARSING_SCL_IF_ROT` to `Rot[%d]` (prints a pointer value), and `PARSING_SCL_IF_COLOR` (line 53) names YCSep422 "YV12" and has no UYVY/RGB565 entries. | cosmetic | normal use |
| 6 | open | `mhal/vpe/hal/mercury6/scl/src/hal_utility.c` | CmdQ is Busy, Retry [%d] in `HalUtilityFilpRegFire`, `HalUtilityW2BYTEMSKDirectCmdqWrite` and `HalUtilityW2BYTEMSKTblWrite` (lines 691, 918, 979) always prints 0 because `u32CmdQInfRetryCnt` is never incremented. | cosmetic | normal use |

## libcam_fs_wrapper

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 4 | open | `userspace/mercury6/libcam_fs_wrapper/cam_fs_wrapper.c` | `CamFsOpen` (LINUX_USER) compares the pointer-cast `open()` result `>= 0`, which is always true, so a failed open returns `CAM_FS_OK` with fd `(void*)-1` | wrong data | error path |

## libcus3a

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libcus3a/isp_cus3a_if.c (also 141)` | `CUS3A_Init` calls `pthread_setschedparam` on `g_thread[eDev]` even when `pthread_create` failed, and its failure message passes `(r, eDev)` to `Dev%d. err=%d` | crash | error path |
| 2 | fixed | `userspace/mercury6/libcus3a/isp_cus3a_if.c (also 915)` | `Cus3A_ProcRoutine` releases the AWB and AF algorithms without `gCus3AMutexLock` (AE's deinit takes it), racing with `Cus3A_ProcAwbCtrl`/`ProcAfCtrl`, which use the algorithm's `pdata` under the lock | crash | normal use |
| 3 | fixed | `userspace/mercury6/libcus3a/isp_cus3a_if.c` | `_DoAeInit` copies every field of `CusAEInitParam_t` except `shutter`, so the AE algorithm's init shutter is always 0 | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libcus3a/isp_cus3a_if.c` | `Cus3A_ProcAWB` passes the whole `MI_ISP_AWB_HW_STATISTICS_t` (starting with `nBlkX`/`nBlkY`) as `pAwbStatisShort` instead of its `nAvg` array, so HDR short-exposure AWB samples are read 8 bytes early | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libcus3a/isp_cus3a_if.c` | `Cus3A_ProcRoutine` runs the enable/disable pass on the zeroed status returned by a 1 s poll timeout, so every inited AE/AWB/AF algorithm is released and re-inited whenever frames pause | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libcus3a/isp_sigma3a_ext.c (also 328, 752)` | `SigmaAeInit` passes stack `tAeInit` (only `sensor_id[0]` copied, other unset fields) and `tAeInput` (only `tAEDebug`/`AvgBlk*` set) to `AeInit`, and `SigmaAwbRun`/`SigmaAfRun` leave fields of `tAwbInput`/`tInput` uninitialised | wrong data | normal use |
| 6 | open | `userspace/mercury6/libcus3a/isp_cus3a_if.c (also 756, 826)` | `Cus3A_ProcAE`, `ProcAWB` and `ProcAF` set `Size` to the wrong type (`sizeof(CusAEInfo_t)`, `sizeof(CusAEResult_t)`, `sizeof(af_info)` = 4); no in-tree consumer checks these fields | cosmetic | normal use |
| 6 | open | `userspace/mercury6/libcus3a/isp_sigma3a_ext.c` | `SigmaAfCtrl` prints "ae_ctrl pdata error" | cosmetic | error path |

## libmi_* (all libs)

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 6 | open | `userspace/mercury6/libmi_rgn/mi_syscall.h (same text in every libmi_*/mi_syscall.h, incl. sys, isp, vpe, divp, vdec, rgn, scl, ldc, venc, ai, ao, jpd, hdmi, ipu, panel, disp, sensor, vif, gfx, mipitx, vdisp, gyro, shadow)` | `_MI_WRAPPER_DEVICE_Open` / `MI_SYSCALL_CLOSE` error messages name `/dev/mi/<x>` while the code opens `/dev/mi_<x>` | cosmetic | error path |

## libmi_ai

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `_MI_AI_InitModule` ignores `_MI_AI_InitGlobalData`'s failure (allocation failure or a device count of 0) and dereferences the NULL/empty `_gastAiDevInfoUsr` | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_GetFrame` divides by `u32MicChnCnt + u32SrcChnCnt`, which are 0 when GET_CHN_DATA_INFO fails, and then returns that ioctl's error although it already took the buffer (handle kept, caller will not release it) | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_GetPubAttr` has no NULL check on `pstAttr` and `MI_AI_DupChn` (line 502) indexes `_gastAiDevInfoUsr[AiDevId]` before validating `AiDevId` | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `_MI_AI_InitGlobalData` memsets only sizeof(MI_U32) of the newly CamOsMemAlloc'd device table, so bDevEnable, bDevAttrSet, stDevAttr and channel state start as heap garbage | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_Disable` sets every channel's `s32ChnFd` to -1 without `MI_SYS_CloseFd` and leaves dump files open, leaking an fd per enabled channel on each enable/disable cycle that skips DisableChn | leak | normal use |
| 3 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_ClrPubAttr` does not reset the cached `bDevAttrSet`/`stDevAttr`, so DupChn and GetFrame keep using the cleared attributes | wrong data | normal use |
| 4 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `_MI_AI_CloseDumpFile` fcloses the PCM (254) and echo (263) dump FILEs but leaves the pointers set, so GetFrame later fwrites to a closed FILE and a second close double-fcloses | crash | debug proc only |
| 5 | open | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_GetFrame` echo dump: in mono mode each echo channel writes `u32MiChnCopySize` bytes instead of `u32CopySize`, and `_gastEchoData[..][..][u32ChnIndex]` (lines 730, 769) is indexed up to `u32SrcChnCnt` with only 2 slots | wrong data | debug proc only |
| 5 | open | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_ReleaseFrame` ignores the result of `MI_SYS_ChnOutputPortPutBuf` and returns success | wrong data | error path |
| 6 | open | `userspace/mercury6/libmi_ai/ai_api.c` | Log messages in ai_api.c say "paramter" (lines 594, 871, 895) | cosmetic | error path |
| 2 | fixed | `userspace/mercury6/libmi_ai/ai_api.c` | `MI_AI_GetFrame` keeps the read locks while it waits for data, and new readers pass a writer that waits: with two reading threads, or one that waits without a limit, `MI_AI_Disable`, `DisableChn` and `SetPubAttr` never get in | hang | stopping while threads read |

## libmi_ao

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | `MI_AO_SendFrame` checks `astChanInfo[AoChn].bChanEnable` (always channel 0) inside the per-channel loop, so with 2-channel mono and channel 1 disabled it proceeds and `_MI_AO_SendToChnInputPort` memsets channel 1's NULL input buffer | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | `MI_AO_SendFrame` (lines 937, 1005, 1019) and `MI_AO_Enable` (line 659) loop up to `stDevAttr.u32ChnCnt` over `astChanInfo[2]` and the stack array `u32ChnDataLen[2]`, overflowing if a channel count > 2 was accepted | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | `MI_AO_Disable` frees `pu8DevOutputBuff` before the DISABLE ioctl; if the ioctl fails `bDevEnable` stays TRUE with a NULL buffer, and the next SendFrame memsets NULL | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | `_MI_AO_SendToChnInputPort` interleaves two mono channels as MI_S16 samples while `u32SampleCnt = u32SendSize / 4` for 24-bit, so 24-bit 2-channel output uses half the data and splits samples | wrong data | normal use |
| 4 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | `_MI_AO_CloseDumpFile` fcloses `_gastPcmData` but does not clear it, so after re-enabling a channel without dumping, SendFrame fwrites to the closed FILE | crash | debug proc only |
| 4 | open | `userspace/mercury6/libmi_ao/ao_api.c` | `MI_AO_DisableChn` frees the queue and buffers and marks the channel disabled when the DISABLE_CHN ioctl failed (the condition ORs in buffer existence), so user state diverges from the kernel | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_ao/ao_api.c` | `MI_AO_Enable` allocates `pu8DevOutputBuff` and leaks it when the ENABLE ioctl fails (line 669); the next Enable allocates again | leak | error path |
| 6 | open | `userspace/mercury6/libmi_ao/ao_api.c` | ao_api.c log messages say "valume" (lines 1293, 1314) and the dump-path error names "MI_AI_DUMP_PATH" in the AO library (line 314) | cosmetic | error path |
| 2 | fixed | `userspace/mercury6/libmi_ao/ao_api.c` | new readers pass a writer that waits: two threads in `MI_AO_SendFrame` keep `MI_AO_DisableChn`, `Disable` and `SetPubAttr` out for ever | hang | stopping while threads send |

## libmi_common

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c (also 457)` | `MI_OS_WaitCond`/`MI_OS_WaitCondTimed` call `pthread_cond_(timed)wait` on the wrapper mutex without locking it (and the API offers no way to), so the waiter returns owning the mutex and `MI_OS_WaitCondSignal` from another thread blocks until the waiter waits again, forever once it stops | hang | normal use |
| 1 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c (destructor free at 89)` | The thread-key destructor `_MI_OS_ThreadKeyDestroy` frees the thread wrapper when the thread exits, so `MI_OS_ThreadStop` on a thread that already returned writes `bShouldStop` into freed memory and passes the freed (allocator-overwritten) `tid` to `pthread_join` | crash | normal use |
| 2 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_ThreadShouldStop` dereferences the `pthread_getspecific` result without a NULL check, crashing when called from a thread not created by `MI_OS_ThreadCreate` | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_ThreadGetName` ignores `nLen`; `PR_GET_NAME` writes 16 bytes into a possibly smaller caller buffer | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_WaitCondTimed` reports a plain timeout (`ETIMEDOUT`) as `MI_OS_ERR_FAILED` and prints a failure message every time | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_ThreadCreate` sets a sched priority without `PTHREAD_EXPLICIT_SCHED` and a realtime policy, so the requested priority is silently ignored | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_MathDivU64` divides unsigned 64-bit values with signed `lldiv`, giving wrong results for operands >= 2^63 | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_MsSleep` computes `nMsec * 1000` in 32 bits, wrapping for sleeps of about 71.6 minutes or more | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_common/mi_os_posix.c (also 451)` | `MI_OS_SemaphoreTimedDown`/`MI_OS_WaitCondTimed` normalise the deadline with `tv_nsec > 1000000000` instead of `>=`, so an exact 1e9 gives `EINVAL` | wrong data | normal use |
| 5 | open | `userspace/mercury6/libmi_common/mi_os_posix.c` | `MI_OS_SetTimeOfDay` ignores the `clock_settime` result and always returns success | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_common/mi_os_posix.c (also 141)` | `MI_OS_ThreadCreate` leaks the wrapper when `pthread_create` fails, returns raw 12 (`E_MI_ERR_NOMEM`) instead of an `MI_DEF_ERR` code on malloc failure, and never calls `pthread_attr_destroy` | leak | error path |
| 5 | open | `userspace/mercury6/libmi_common/mi_os_posix.c (also 374, 387, 403, 410, 418, 433, 460)` | The WaitCond functions print `strerror(errno)` instead of the pthread return code, and `MI_OS_WaitCondSignal` suppresses a real unlock failure when a stale `errno` happens to be `EAGAIN` | wrong data | error path |

## libmi_divp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | deferred (switching to the STRETCH_BLIT_EX ioctl changes which kernel command is used; mi_divp kernel is not in the tree, so whether cmd 10 is handled (vs ENOTTY) and whether STRETCH_BUF already honours eFilterType cannot be checked) | `userspace/mercury6/libmi_divp/divp_api.c` | `MI_DIVP_StretchBufEx` issues `MI_DIVP_STRETCH_BUF` (cmd 9) instead of the STRETCH_BLIT_EX command (cmd 10), so the Ex call goes through the plain StretchBuf kernel path | wrong data | normal use |

## libmi_hdmi

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `MI_HDMI_Init` and `MI_HDMI_InitDev` (line 1340) dereference `pstInitParam` without a NULL check | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ParseEdidBlock1` reads block-1 DTDs at `&pu8Data[128 + u8Length + i*18]` with `u8Length = 128 + d` (offset 256 + d instead of 128 + d), takes the count as `(u8)(128 - u8Length)/18 = (256 - d)/18`, and u8Length wraps for d >= 128; it parses wrong bytes and can read past `au8Edid[512]` | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_PraseEdid` always parses block 1, so an EDID without a CEA extension (DVI monitor, u8EdidExternBlockNum == 0) makes MI_HDMI_GetSinkInfo fail with EDID_PRASE_ERR | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | VICs and timings missing from the platform table map to E_MI_HDMI_TIMING_MAX and the code sets `abVideoFmtSupported[E_MI_HDMI_TIMING_MAX]`, which is `bSupportYCbCr444` (also lines 35, 540, 771), so YCbCr444 is reported for nearly every sink | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ParseAudioDataBlock` uses an else-if chain over the sample-rate bits, so only the lowest supported rate of each SAD is recorded | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ParseAudioDataBlock` sets `u32MaxPcmChannels = bits & 7`, but the CEA SAD field holds channels - 1 | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ParseVendorSpecDataBlock` assigns `u8InterlacedVideoLatency` twice ([10] then [11]) and never sets `u8InterlacedAudioLatency`; bytes 10-11 are read without checking u8Len or the I_Latency present flag | wrong data | normal use |
| 4 | open | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `mi_hdmi_process` ignores the first `MI_HDMI_GetAttr` result, so `bLastStatus` can come from an uninitialised stAttr, causing a spurious or missed hotplug event | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ParseBlock0DtdTiming` copies 13 monitor-name bytes into `u8ProductName[13]` with no NUL when no 0x0A terminator is present, then prints it with %s | wrong data | debug proc only |
| 5 | open | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `_MI_HDMI_ScreenSupportTimming` issues IS_SUPPORT_TIMING for every index, re-sending the stale eTiming for unsupported ones, and returns only the last ioctl's result | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | `MI_HDMI_ForceGetEdid` maps any ioctl failure to MI_ERR_HDMI_EDID_DATA_ERR | wrong data | error path |
| 6 | open | `userspace/mercury6/libmi_hdmi/hdmi_api.c` | Debug prints: "year:%d ,week:%d" gets week then year (line 426); "support 3d" prints the HDMI_Video_present bit (line 828) | cosmetic | debug proc only |

## libmi_ipu

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_ipu/ipu_api.c` | `MI_IPU_DestroyDevice` returns on the last-reference path without `_MI_IPU_DeviceUnlock` (the DEVICE_UNLOCK ioctl), leaving the device lock held after closing the fd | hang | normal use |
| 2 | fixed | `userspace/mercury6/libmi_ipu/ipu_api.c` | `MI_IPU_Invoke`: an FP32 output with `u32TensorDim == 0` makes the `u32TensorDim - 1` bound wrap and reads `u32TensorShape[-1]` | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_ipu/ipu_api.c` | `MI_IPU_Invoke` never fills `phyTensorAddr[1]` of the local vector for outputs with `bFP32Out`, so uninitialised stack goes to the kernel | wrong data | normal use |
| 4 | open | `userspace/mercury6/libmi_ipu/ipu_api.c` | `MI_IPU_CreateCHN` and `MI_IPU_DestroyCHN` (line 1362) lock `g_stDev.CHNLock` before checking the reference count; the mutex is initialised only by CreateDevice and destroyed by the last DestroyDevice | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_ipu/ipu_api.c` | `MI_IPU_CreateCHNWrap` ignores `_MI_IPU_GetPrivatePool`'s result; a private pool failure only prints and creation continues | wrong data | error path |

## libmi_iqserver

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | `getIspUartDebugEnable` returns the `sscanf` count 2 when `/tmp/isp_uart` parses but the key/value don't match (e.g. `nIspUartEnable=0`); `MI_IQSERVER_Open` treats it as enabled, SIGSTOPs `sh` and starts the UART listener | hang | normal use |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | `MI_IQSERVER_SetDataPath` `sprintf`s the caller's path into the 32-byte global `iqserver_data_path` with no bound | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c (also 400)` | `thread_cmd_handle` and `process_uart_cmd` log a malloc failure and carry on using the NULL buffers | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cali_func.c (also 41, 49)` | `IQSERVER_load_xml_data` returns 0 (success) when open, stat or mmap fails, so `MI_IQSERVER_DownloadFile` memcpys from a NULL `pData` with an uninitialised `data_size` | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c (also 2310)` | `MI_IQSERVER_SetApi` trusts `paramNum` and `paramOffset[]` from the network packet: `paramNum > 6` overflows the stack array `paramArray[6]`, and the memcpy (repeated from `paramArray[0]` on every iteration) uses an unchecked offset/length | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_net_fun.c` | `mst_NoBlock_Send` sends without `MSG_NOSIGNAL`: a tuning tool that disconnects during an answer ends the program with SIGPIPE | crash | IQ tool connection |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c`, `iqserver_cmd_handle.c` | when the answer to a picture command is not sent (the tool is gone, no frame came, or a later picture of a series fails), the list of pictures stays in the place of the heap buffer: the server clears memory behind it, calls `free` on a global variable and never returns the frames | crash | IQ tool connection |
| 3 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | `thread_uart_listen_handle` reads exactly 13 bytes into the 13-byte `strStart` and `strcmp`s it, reading past the unterminated buffer, so the "iq uart start" match is unreliable | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c (also 610)` | `thread_listen_handle` (and the UART listener) pass the address of their local `hConnSock`/`ttyFd` to the new thread, which reads it after the listener may have changed it | wrong data | normal use |
| 5 | open | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_SetApi` RC-param path ignores the `MI_VENC_SetRcParam` result and returns success | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c (also 1172, 1571, 1577)` | `MI_IQSERVER_GetRawDataCommon`/`GetRawStreamCommon` return `ret` (MI_SUCCESS) when the VIF device is not found or doesn't match | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c (also 1723)` | `PutVpeRawDataThread` on open or size failure closes fd -1 and, because `ubindRet` starts at 0, re-binds the still-zeroed source/destination ports | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c (also 699)` | `MI_IQSERVER_GetJpeg` jumps to `EXIT_UNBIND` when `MI_VENC_CreateChn` fails, unbinding uninitialised `stSclChnPort`/`stVencChnPort` and destroying a channel it never created; the bind-error message always prints port 1 | wrong data | error path |
| 6 | open | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_DownloadFile` writes 0 into the incoming command buffer's second word and then echoes that 0 in the reply instead of the client's value | cosmetic | normal use |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_GetApi` answers the id `ID_API_CUS_ENABLE_ISP_OUT_IMAGE`, whose structure holds the address the ISP writes to, with what the client sent before | memory corruption | a hostile client |
| 3 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | the listen threads set `ISThreadRuning` after the thread was made: a client that leaves at once clears it before, and no other client is accepted until the program restarts | hang | a client that leaves at once |
| 3 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | `MI_IQSERVER_Open` stops the shell to get the serial port, and nothing lets it go on, also not when the thread cannot be made | console dead | serial debugging |

## libmi_isp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_isp/isp_cus3a_api.c (also 594)` | `_MI_ISP_SetIspApiData`/`_MI_ISP_GetIspApiData` (used by every `MI_ISP_*` IQ getter/setter) index the agent tables with the caller's unchecked `u32DevId`/`u32Channel` and call whatever pointer is there | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_isp/isp_cus3a_api.c (check at 561)` | `MI_ISP_RegisterIspApiAgent` bounds-checks `Channel` but not `Dev` before writing `fpSet/GetIspApiData[2][16]`, and returns raw 6 (`E_MI_ERR_NULL_PTR`) for a bad channel | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_isp/isp_cus3a_api.c (also 103)` | `MI_ISP_CUS3A_SetAECropSize`/`SetAWBCropSize` pass `CusAWBSample_t` (12 bytes) as the param type for the 8-byte `CusAEAWBCropSize_t`, over-reading the caller's struct by 4 bytes; the kernel (`libcamera_io.c:930`) rejects the size, so both calls always fail | wrong data | normal use |

## libmi_jpd

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_jpd/jpd_api.c` | `MI_JPD_GetStreamBuf` translates only `pu8HeadVirtAddr` to the user mapping; `pu8TailVirtAddr` keeps the kernel's value, so writing the wrapped second part of the ring buffer goes to a bogus address | crash | normal use |
| 2 | fixed | `userspace/mercury6/libmi_jpd/jpd_api.c` | `MI_JPD_CreateChn`, `DestroyChn` (line 81) and `GetStreamBuf` (line 175) index `_astUsrChnInfo[16]` with `JpdChn` without a bounds check | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_jpd/jpd_api.c` | `MI_JPD_DestroyChn` destroys the channel mutex even when Munmap or the destroy ioctl failed, and never clears VA/hHandle, so a still-existing channel later locks a destroyed mutex and hands out pointers into an unmapped VA | crash | error path |
| 5 | open | `userspace/mercury6/libmi_jpd/jpd_api.c` | `MI_JPD_CreateChn` maps MI_ERR_JPD_CHN_EXIST to success without initialising the user-side mutex and ring-pool state for the channel | wrong data | error path |

## libmi_panel

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `userspace/mercury6/libmi_panel/panel_api.c` | `MI_PANEL_SetBackLight` sends `MI_PANEL_DEINIT` (0x6901, size 0) instead of `MI_PANEL_SETBACKLIGHT`, so a backlight request de-initialises the panel (the .ko's own panel_api.c build has the same constant) | wrong data | normal use |
| 5 | open | `userspace/mercury6/libmi_panel/panel_api.c` | `MI_PANEL_DeInitDev` overwrites the DEINIT ioctl result with close()'s result | wrong data | error path |

## libmi_rgn

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_rgn/rgn_api.c` | `MI_RGN_GetCanvasInfo` and `MI_RGN_UpdateCanvas` (line 198) index `_gstCanvasUsrAddr[hHandle]` without checking `hHandle < MI_RGN_MAX_HANDLE` (UpdateCanvas does so before the kernel validates the handle) | crash | error path |
| 6 | open | `userspace/mercury6/libmi_rgn/rgn_api.c` | `_MI_RGN_Internal_Init` passes `&pstPaletteTable` (a 4-byte pointer) to `MI_RGN_INIT`, which is declared with an 8-byte `MI_U64` size, so the kernel copies 4 extra bytes of user stack (it only uses the low 4) | cosmetic | normal use |
| 2 | fixed | `userspace/mercury6/libmi_rgn/rgn_api.c` | `MI_RGN_Destroy` and `MI_RGN_DeInit` leave the canvas mapped, and a new region with the same handle gets the old address | wrong data | normal use |

## libmi_scl

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 4 | open | `userspace/mercury6/libmi_scl/scl_api.c` | `MI_SCL_GetChnParam`, `MI_SCL_GetInputPortCrop` (line 121) and `MI_SCL_GetOutputPortParam` (line 176) copy the zeroed result to the caller even when the ioctl failed | wrong data | error path |

## libmi_scl, libmi_ldc, libmi_vif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 5 | open | `userspace/mercury6/libmi_scl/scl_api.c, userspace/mercury6/libmi_ldc/ldc_api.c, userspace/mercury6/libmi_vif/vif_api.c` | `MI_SCL_DestroyDevice`, `MI_LDC_DestroyDevice` and `MI_VIF_DestroyDevGroup` close the fd whenever the use count is 0, even when the destroy ioctl failed or nothing was created, and return close()'s result, masking the ioctl error | wrong data | error path |

## libmi_sed

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_sed/sed_api.c (lock at 1390)` | `MI_SED_DestroyChn` holds `semLock` while it stops the detector and `CamOsThreadJoin`s the worker; a motion-detect worker that already passed the `bStart` check blocks on `semLock` in `_MI_SED_DoMotionDetect`, deadlocking the join | hang | normal use |
| 2 | fixed | `userspace/mercury6/libmi_sed/sed_api.c` | `MI_SED_GetRect` has no NULL check on `pstRectInfo` and copies `stRect` without `semLock` while the worker rewrites it | crash | error path |
| 3 | fixed | `userspace/mercury6/libmi_sed/sed_api.c` | `_MI_SED_BindYUVtoVDF` builds the bind frame rate as `Num & (Den << 16)`, which is 0 for normal values | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_sed/sed_api.c (flag set at 1316)` | `_MI_SED_Init` memsets all of `_stModRes` right after `MI_SED_CreateChn` sets `bNeedReInitVDF = TRUE`, so `MI_VDF_Stop`/`MI_VDF_Uninit` never run on Stop/Uninit and a debug level set before the first CreateChn is lost | leak | normal use |
| 5 | open | `userspace/mercury6/libmi_sed/sed_api.c` | `MI_SED_StartDetector` returns on `MI_VDF_Run` failure without undoing `_MI_SED_BindYUVtoVDF` | leak | error path |
| 5 | fixed | `userspace/mercury6/libmi_sed/sed_api.c` | `MI_SED_CreateChn` with the CNN type prints "not supported" but returns success and leaves the channel created with no worker thread | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_sed/sed_api.c (also 1471, 1526, 1574, 1579, 1607, 1612)` | Start, Stop, Destroy, Attach and Detach return `MI_ERR_VENC_INVALID_CHNID` (and log "VENC") for an invalid SED channel or target | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_sed/sed_api.c (also 621, 1630, 1196)` | `MI_SED_AttachToVencChn`, `_MI_SED_GetImageSize`, `MI_SED_DetachFromVencChn` and the CNN WorkThread branch return bare `E_MI_ERR_*` enum values instead of `MI_ERR_SED_*` codes | wrong data | error path |
| 6 | open | `userspace/mercury6/libmi_sed/sed_api.c (also 1361)` | `MI_SED_CreateChn` calls `prctl(PR_SET_NAME)` after creating the worker, renaming the caller's thread instead of the worker | cosmetic | normal use |
| 6 | open | `userspace/mercury6/libmi_sed/sed_api.c (also 320, 931)` | `_MI_SED_TransResultToRect` prints `u32Left` twice instead of `u32Top` and its per-rect line always shows `stRect[0]`; `_MI_SED_SetSmartDetInfo` labels `u16SadRangeRatio[3]` as "input3" and skips [2] | cosmetic | normal use |

## libmi_sys

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_sys/sys_api.c` | `MI_SYS_SetChnMMAConf` memcpys `strlen+1` bytes of the caller's heap name into the 64-byte stack `u8MMAHeapName` with no bound | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_sys/sys_api.c` | `MI_SYS_ConfigPrivateMMAPool` per-chn-port-output case clamps the name to `MI_MAX_MMA_HEAP_LENGTH` (32) instead of 31, so a 32-char name leaves the 32-byte `u8MMAHeapName` unterminated; the kernel then uses it as an snprintf format and reads past the struct | wrong data | error path |
| 4 | open | `userspace/mercury6/libmi_sys/sys_api.c (also 201, 234, 250-251, 280-281, 308-309, 322, 336-337)` | `MI_SYS_Mmap`, `GetReg`, `GetChnMMAConf`, Input/Output `GetBuf`(+`Pa`) and `DupBuf` copy outputs from the uninitialised ioctl struct even when the ioctl fails | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_sys/sys_api.c (also 427, 434, 462)` | `MI_SYS_GetFd` replaces real error codes with `MI_ERR_SYS_FAILED` and, when the `/dev/mi_poll` ioctl or SET_FD fails, calls `MI_SYS_CloseFd` which sends a PUT_POLL ioctl for an fd never registered; `MI_SYS_CloseFd` ORs `MI_ERR_SYS_FAILED` into the ioctl result | wrong data | error path |

## libmi_vdec

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_SendStream` with leftover data scans the framing buffer for `u32RemainSize + u32Len` bytes although only `u32RemainSize + u32CopyLen` bytes were copied in; once remain + len exceeds 512 KiB the boundary search and the sent frame run past the end of the (mmap-backed) heap buffer | crash | normal use |
| 2 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_CreateChn`, `StartChn`, `StopChn` and `SendStream` index `_astFramingParams[33]` with `VdecChn` without a bounds check (write before the kernel has validated the channel) | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `_MI_VDEC_ForceToPanic` is an endless busy loop (silent when the debug level is 0), entered when the framing buffer fills without a frame start (corrupt or unsupported stream) | hang | error path |
| 2 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_SendStream` retries forever with a 30 ms timeout when the remaining data is >= the framing buffer and the send keeps failing (e.g. decoder input full), ignoring the caller's s32MilliSec | hang | error path |
| 3 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_CreateChn` records `eCodecType` only when the framing buffer is first allocated, so re-creating a channel with another codec keeps framing it with the old codec | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_GetUserData` returns `pu8Addr` pointing into a function-static buffer, so concurrent or later calls on any channel overwrite data the caller still holds | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_vdec/vdec_framing.c` | `get_next_frame_start_position` treats only HEVC TRAIL_R and IDR_W_RADL NAL units as frame starts, so TRAIL_N, CRA, IDR_N_LP, RASL/RADL etc. are merged into the previous frame | wrong data | normal use |
| 5 | open | `userspace/mercury6/libmi_vdec/vdec_api.c` | `MI_VDEC_DestroyChn` never frees the 512 KiB framing buffer allocated by CreateChn (it is only reused by a later CreateChn of the same channel) | leak | normal use |

## libmi_vdf

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_vdf/vdf_api.c (also 2829)` | `MI_VDF_GetChnAttr` returns -1 when `MI_MD_GetParam`/`MI_OD_GetAttr` fails without releasing `mutexVDFChn[VdfChn]` and the `g_mutexMoudleVDF` rwsem, so every later VDF call deadlocks | hang | error path |
| 3 | fixed | `userspace/mercury6/libmi_vdf/vdf_api.c` | `_MI_VDF_SetBufCnt` clamps OD and VG buffer counts to the MD maximum (8, OD allows 16) and always warns with the MD text | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_vdf/vdf_api.c` | `MI_VDF_GetResult` ignores `s32MilliSec` and never waits for a result | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_vdf/vdf_api.c (init at 1893)` | `bAllChnNotStarted` in the YUV task is set FALSE once and never reset to TRUE per loop, so after all channels stop the task keeps waiting on shadow input instead of the idle sleep | wrong data | normal use |
| 4 | open | `userspace/mercury6/libmi_vdf/vdf_api.c (also 1304)` | `_MI_VDF_CmdDumpImage` memcpys the argv path into the 128-byte global `DumpImagePath` with no bound and no terminating NUL | crash | debug proc only |
| 5 | open | `userspace/mercury6/libmi_vdf/vdf_api.c` | `MI_VDF_SetChnAttr` returns raw 21 (`E_MI_ERR_NOT_INIT`) when VG re-init fails | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_vdf/vdf_api.c` | The self-check reports stride/alignment OK only if `stride >= height` as well, unrelated to alignment | wrong data | debug proc only |
| 5 | open | `userspace/mercury6/libmi_vdf/vdf_api.c (also 597)` | The VDF self-check compares `u32RunCnt[i]`, which nothing ever increments, so it always reports running threads as "maybe block"; the trailing YUV-thread check reuses `i` left at `E_MI_VDF_WORK_MODE_MAX` | wrong data | debug proc only |
| 6 | open | `userspace/mercury6/libmi_vdf/vdf_api.c (also 1240, 1337, 1702, 1712, 1839, 2177, 761-762)` | Log text bugs: `_MI_VDF_Run_OD` says "Run MD error", `CmdChnEnable`/`CmdDumpImage` print "In" at exit, both MD result prints label their pointer "MDObjDataAddr", the VG result line prints `alarm[0]` four times, the VG drop warning names `stOdAttr`, the OD dump truncates `M`/`MotionSensitivity` to `MI_U8` | cosmetic | debug proc only |

## libmi_venc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | skipped (CamOsMutexInit refuses to re-init an initialised CamOs mutex (cam_os_wrapper.c CamOsMutexInit LINUX_USER: nInited == INIT_MAGIC_NUM -> 'already inited', CAM_OS_FAIL), so a held mutex is never reset; only a warning is printed) | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_CreateChn` (and `MI_VENC_DupChn`, line 249) re-initialise the channel's three mutexes before the create ioctl, including when the channel already exists (ERR_EXIST is mapped to success at line 234), so a mutex another thread holds in GetStream can be reset under it | wrong data | error path |
| 3 | fixed | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_GetH265InterPred` never copies the ioctl result back to `pstH265InterPred` | wrong data | normal use |
| 3 | fixed | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_FreeCustomMap` returns MI_ERR_VENC_UNDEFINED when no custom map was mapped, and always destroys `stCustomMapMutex` (line 289) although the channel and its later Alloc/Apply/FreeCustomMap calls still use it | wrong data | normal use |
| 4 | open | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_GetStream` (lines 638, 660) and `MI_VENC_ReleaseStream` (line 823) write a source line number (729, 748, 1005) into `pstStream->u32Seq` on error paths; ReleaseStream additionally returns MI_SUCCESS there without releasing anything | wrong data | error path |
| 5 | open | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_DestroyChn` and `MI_VENC_CloseFd` (line 1021, empty body) never close the per-channel `/dev/mi_poll` fd; it stays open until DestroyDev | leak | normal use |
| 5 | open | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_ReleaseStream` with `u32PackCount == 0` only logs, releases no ring record, clears hMiSys and returns success, so the frame's ring-pool record is leaked | leak | error path |

## libmi_vpe

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `userspace/mercury6/libmi_vpe/vpe_api.c` | `MI_VPE_CreateChannel` calls `MI_ISP_EnableUserspace3A(VpeCh, &stU3aAttr)` using the 2020 two-argument ABI, but the 2021 libmi_isp exports `MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)`, so the attr pointer becomes the channel number; it also runs when the create ioctl failed | crash | normal use |
| 2 | fixed | `userspace/mercury6/libmi_vpe/vpe_api.c` | `MI_VPE_GetChannelRegionLuma` copies `u32RegionNum` rects into `astWinRect[6]` and later `u32RegionNum` words out of `au32LumaData[6]` (line 180) without bounding `u32RegionNum` | crash | error path |
| 2 | fixed | `userspace/mercury6/libmi_vpe/vpe_api.c` | `MI_VPE_LDCSetViewConfig` ignores the result of `MI_VPE_Alloc_IspDataBuf` (which stores the zeroed, NULL address even on ioctl failure, line 381) and memcpy's the config into NULL | crash | error path |
| 4 | open | `userspace/mercury6/libmi_vpe/vpe_api.c` | `MI_VPE_GetPortCurZoomAttr` copies the zeroed local struct to the caller even when the GET_CUR_ZOOMATTR ioctl failed | wrong data | error path |

## Found while fixing

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_SetApi` copies the command's parameter block into the 0xC800-byte ISP buffer unbounded, while the command buffer grows to whatever size the client sends | crash | IQ tool connection |
| 2 | fixed | `mi_shadow/mi_shadow_impl.c` | `MI_SHADOW_IMPL_WaitCallBack` returns on timeout without setting the event; libmi_shadow zeroes it before each wait, so every timeout runs the bind-input-port callback with zeroed ports | wrong data | normal use |
| 3 | fixed | `mhal/vif/drv/src/drv_vif.c` | `DrvVif_QueryFrames`, `DrvVif_DequeueFrameBuffer` use an uninitialised pipe when the channel has none | crash | error path |
| 3 | fixed | `mhal/isp/drv/src/linux/drv_isp_module.c` | the `isp_isr` sysfs command requests the ISP IRQ on every use and it is never freed | leak | debug sysfs |
| 2 | fixed in a separate PR | `kernel/hdmitx/hal/infinity2m/hdmitx/halHDMITx.c` (infinity2m) | the HDMI vendor-specific InfoFrame bug fixed here in mhal hdmitx is also in the infinity2m copy of the HAL: format not shifted into PB4 bits 7:5, 3D/VIC byte in PB6, checksum overwriting it instead of PB0 | wrong data | HDMI 3D/4K output |


## Found in review

Found by the automated review of the pull requests, after the list above was made.

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | fixed | `mhal/aio/drv/src/common/drv_audio.c` | the free space of the playback ring is the ring size minus the DMA level counter, signed and unchecked: a level above the ring size gives a negative copy length, then a copy of about 1 MB, with the DMA lock held; also in the 2022 and 2024 versions | crash, then a CPU spins in the audio interrupt | wrong level counter |
| 2 | fixed | `mhal/aio/drv/src/common/drv_audio.c` | `DrvAudIsXrun` of the 2024 version marks a running stream XRUN without stopping the DMA, which is then reset while it runs | wrong level counter | underrun, overrun |
| 2 | fixed | `mi_ao/mi_ao_impl.c` | `MI_AO_IMPL_SendFrame` repeats a failed DMA write or start forever inside the ioctl | hang | error path |
| 3 | fixed | `mi_sys/mi_sys_impl_2.inc` | the worker threads delete the monitor timer on their stack without waiting for its function, which starts it again | memory corruption | thread ends after a 10 s stall |
| 2 | fixed | `mi_common/device.c` | `MI_DEVICE_Ioctl` ignores a failed copy of the call envelope, passes `memdup_user`'s error pointer on to the handler and `kfree`, and gives handlers a buffer of the caller's stated length while they use the whole struct | memory corruption | any MI ioctl |
| 2 | fixed | `mi_common/device.c`, `mi_sys/poll.c` | the devices of all MI modules belong to mi_common and `/dev/mi_poll` to nobody, so an open device does not hold the module behind it: `rmmod` succeeds while a program uses the module, also between looking up the device and opening it | crash | rmmod while in use |
| 2 | fixed | `mi_sys/mi_syscfg_config.c`, `mi_sys/mi_syscfg_mmap.c`, `mi_sys/linux.c` | `MI_SYSCFG_ConfigGet`/`ConfigSet` copy at any offset and length past `g_stConfig` through the world-readable `config_info` entry; `MI_SYSCFG_ShowMmap` `sprintf`s into a buffer of the reader's size and `commonraw_proc_read` returns uninitialised heap | kernel memory read, memory corruption | proc read (any user), proc write |
| 2 | fixed | `mi_ldc/eptz/mi_eptz.c` | `mi_eptz_config_parse` reads the whole config file into 512 bytes and runs `strlen` on it unterminated | memory corruption | file-based EPTZ config |
| 2 | fixed | `mi_ldc/eptz/mi_eptz.c` | `mi_eptz_path_copy` bounds each path by 0x3ff in 512-byte slots; the last slot runs into `path_name_len` | memory corruption | EPTZ config text |
| 2 | fixed | `mi_ldc/eptz/file.c` | `file_path_init` uses three configured paths as `sprintf` formats | memory corruption | EPTZ config text |
| 2 | fixed | `mi_ldc/eptz/cjson.c` | `cjson_strtod` accumulates the exponent without a bound; once it wraps negative the `n >>= 1` loop never ends, with preemption off | hang | EPTZ JSON config |
| 2 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_GetApi` bypass and I2C requests read parameters at a client-chosen `paramNum` offset past the received command | crash | IQ tool connection |
| 3 | fixed | `userspace/mercury6/libmi_venc/venc_api.c` | `MI_VENC_ReleaseStream` releases one ring record per pack slot of the caller's capacity, also past the frame `MI_VENC_GetStream` returned, dropping the next frames | wrong data | normal use with more than one pack slot |
| 3 | fixed | `mi_ldc/mi_ldc_impl.c` | `MI_LDC_IMPL_Memcpy` ignores a failed copy from user space and the copy macros carry on; a config size of 0xFFFFFFFF wraps the allocation to zero and hits a `BUG_ON`; when a set-up fails, `_MI_LDC_IMPL_SetChnAttr` frees the map buffers the caller named even where its working copy still shares them with the live channel | wrong data, crash | LDC channel set-up |
| 3 | fixed | `mhal/ispalgo/drv/src/camalgo/drv_cam_autofocus.c`, `userspace/mercury6/libispalgo/drv_cam_autofocus.c` | `pAF_SetAccWeight` accepts window counts above the 16x16 weight table | wrong data | ISP IQ API |
| 3 | fixed | `mi_rgn/mi_rgn_impl.c` | `MI_RGN_IMPL_Init` registers the device and its commands before checking the palette pointer and returns without undoing it | leak | error path |
| 4 | fixed | `mi_sys/sys_ioctl.c` | `MI_SYS_IOCTL_MmaAlloc` writes the address of a kernel string into the caller's struct, which is copied back | kernel address leak | normal use |
| 4 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_cmd_handle.c` | `MI_IQSERVER_SetApi` copies into the ISP buffer without checking that it was allocated | crash | error path |
| 5 | fixed | `userspace/mercury6/libmi_vdec/vdec_framing.c` | `get_next_frame_start_position` reads the start code before checking the chunk holds one | crash | stream chunk under 4 bytes |
| 5 | fixed | `userspace/mercury6/libcam_os_wrapper/cam_os_wrapper.c` | `CamOsMutexTryLock` tests `EAGAIN`, but a held mutex gives `EBUSY` | wrong data | contended trylock |
| 5 | fixed | `userspace/mercury6/libcam_os_wrapper/cam_os_wrapper.c` | `CamOsThreadCreate` ignores `pthread_create`'s result and its own attribute failures; `CamOsWorkQueueCreate` returns success without a worker; the 2048-byte stack it asks for is below glibc's minimum, so its thread was never created (stacks below the minimum are now raised to it) | wrong data | error path |
| 2 | deferred | `mi_sys/poll.c` | the `/dev/mi_poll` ioctl takes a pointer from user space as a kernel `MI_COMMON_PollFile_t` and later calls its `fState`/`fRelease`; this is SigmaStar's protocol between libmi_sys and the kernel, and fixing it changes that interface | kernel code execution | root (device node) |
| 2 | deferred | `mi_vif/vif_ioctl.c` | the VIF callback register/unregister ioctls `memcpy` from a user-space pointer, and register stores a user-space function pointer the VIF task calls; same interface question | kernel code execution | root (device node) |
| 3 | deferred | `mi_ldc/mi_ldc_impl.c` | `MI_LDC_IMPL_Memcpy` copies from a caller pointer at a kernel address with plain `memcpy`; in-kernel callers rely on it, so telling them apart from ioctl callers needs a flag through the call chain | kernel memory read | root (device node) |
| 5 | open | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | an upload's declared length is not limited; the data goes to `/tmp/raw_data.raw` in RAM | resource exhaustion | IQ tool connection |
| 5 | fixed | `userspace/mercury6/libmi_iqserver/iqserver_api.c` | a custom-command `length` that does not match the packet is only logged and still passed to the app's callback | wrong data | IQ tool connection |
| 6 | fixed | `mi_ldc/eptz/ldc_bin.c` | `ldc_bin_concantenate` uses its two allocations unchecked; nothing in mi_ldc calls it | crash | unreachable |
| 3 | fixed | `mi_ldc/eptz/world2cam.c` | `world2cam_interpolation_LUT_180to220` multiplies the step between two table entries by 0, so for angles over 180 degrees it returns the lower entry; effect: the map moves in steps there (worst error 1243 of 65535 on random test tables, 1.5 after the fix) | wrong data | fisheye lens over 180 degrees |
| 3 | fixed | `mi_ldc/eptz/eptz_fixedpt.c` | a failed map leaves the handle in `BIN_RUN`, and so does a caller that asks for the size and then gives up; effect: every later map on that view is refused with "bin not done" | wrong data | error path |
| 3 | fixed | `mi_ldc/eptz/world2cam.c` | the calibration files are read with the curve count and the table sizes stored in them, unchecked | memory corruption | bad calibration file |
| 5 | fixed | `mi_ldc/eptz/world2cam.c` | a failed read of the first calibration curve is overwritten by the result of the second | wrong data | bad calibration file |
| 5 | fixed | `mi_ldc/eptz/ldc_bin.c, region.c` | `ldc_bin_gen` and `region_map_find_valid_ROI` use their allocations unchecked | crash | error path |
| 5 | fixed | `mi_ldc/eptz/eptz_fixedpt.c, st_stitch.c` | the parts of the work buffer are handed out without checking that they fit; the stitching size leaves out the two calibration tables | memory corruption | unreachable |
| 6 | fixed | `mi_ldc/eptz/st_stitch.c` | `st_stitch_map_gen` leaks the finished bins when a later one fails | leak | unreachable |
| 6 | fixed | `mi_ldc/eptz/ldc_bin.c` | `ldc_bin_write` and `ldc_bin_write_eptz` open the file without creating it, and the name uses `%4.2f`, which the kernel does not print. Both return success when the write fails | wrong data | unreachable |
