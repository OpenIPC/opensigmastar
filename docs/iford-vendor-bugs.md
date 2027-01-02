# Iford: SigmaStar bugs in the kernel modules

Bugs found in SigmaStar's Iford MI modules (Linux 5.10) while they were rebuilt as
source. They were found by reading the code and in an instruction emulator, not on a
camera.

- Classes: **A** crash, hang, memory error or wrong result in normal or
  application-controlled use; **B** error path or rare case; **C** wrong log, cosmetic
  or no effect today.
- **kept**: our source does the same as SigmaStar's. **fixed**: repaired, valid use is
  unchanged.
- **worth fixing** marks those that can crash the kernel or that any program able to
  open the device can reach.
- Locations are relative to `kernel/iford/src/`.

A division by zero does not stop this kernel: it logs "Division by zero in kernel."
with a call trace and goes on with 0.

Listed: 227. Kept: 190, of them 42 worth fixing. Fixed: 37.

## Sys

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `sys/sys_ioctl.c` GetChnMMAConf | A length of 0 writes one byte in front of a buffer on the stack. | returns an error |
| B | fixed | `sys/mi_sys_vma.c` mapping for a program | When the record of the mapping cannot be allocated the kernel stops (BUG). | the mapping is undone, returns MI_ERR_SYS_NOMEM |
| A | kept | `sys/mi_sys_poll.c` | The wait queue of a poll handle is freed while a reader may still wait on it, and GetPoll accepts a handle after it is freed. | worth fixing |
| A | kept | `sys/mi_sys_mprotect.c` SetMiuProtectIdList | When the range cannot be allocated the function returns with the protection of that range left enabled. |  |
| A | kept | `sys/mi_sys_mprotect.c` setMiuProtectMMa | Walks the range list without its lock. |  |
| A | kept | `sys/mi_sys_mprotect.c` AddKRange | When a range joins its next neighbour the hardware is programmed with the previous range, not the next. |  |
| A | kept | `sys/mi_sys_impl.c` parse_miuprotect_file | Lines of the file are read into fixed buffers without a limit. | the file comes from the root file system |
| A | kept | `sys/mi_sys_cmdq.c` MI_SYS_Cmdq_FreeBuffer | Releases a MIU address where a physical address is expected. |  |
| A | kept | `sys/mi_sys_mma_heap.c` _MI_SYS_Mma_AllocatorVmapKern | The second kernel mapping of a buffer with one plane returns the array of pointers instead of the address. |  |
| A | kept | `sys/mi_sys_impl.c` _MI_SYS_IMPL_Lcm, least common multiple | The alignment is cut to 16 bits. |  |
| A | kept | `sys/mi_sys_pass.c` _MI_SYS_Pass_KickOffInputTask | The task counter array has 3 entries and is indexed with `& 3`. |  |
| A | fixed | `sys/mi_sys_dma.c` MI_SYS_Dma_MemcpyPaEx | A length of 0 stops the kernel (BUG_ON); any program that can open the device can ask for it. | returns success and copies nothing, as MemcpyPa and MemsetPa do |
| A | kept | `sys/mi_sys_dma.c` MemsetPa, MemcpyPa, MemcpyPaEx and the picture fill and copy | The physical addresses of the caller are not checked, so a program that can open the device can read and write all of the memory, the kernel included. | worth fixing. Valid callers also use memory outside the MMA heaps (buffers of `/dev/msys`, IMI, and PM memory with its own addresses), so a check against the heaps would refuse them. MI_SYS_SetReg gives the same access through the registers |
| B | kept | `sys/hal_common/hal_cmdq.c` _MHal_cmdq_ByIdClrGroupIrq2, EnableIdleNotifyCmdq | The error return leaves the mutex locked. | worth fixing |
| B | kept | `sys/hal_common/mhal_cmdq.c` MHal_cmdq_CreateMemoryScriptCmdq | When the buffer cannot be allocated the slot stays marked as used. |  |
| B | fixed | `sys/mi_sys_mma.c` MI_SYS_Mma_ConfigChnPortBufPrivateHeap | The result of creating the heap is used without a NULL check. | returns MI_ERR_SYS_NOMEM |
| B | kept | `sys/mi_sys_mma_heap.c` allocator create | Three tables are used without a NULL check; when the chunk manager fails the MMU stays enabled and its data is lost. |  |
| B | kept | `sys/mi_sys_mma_heap.c` allocator destroy | The global pointers to the allocator and chunk manager keep the freed address. |  |
| B | kept | `sys/mi_sys_meta_heap.c` | A failed kernel mapping is not undone. |  |
| B | kept | `sys/mi_sys_chunk.c` split of a chunk | When the second allocation fails and there is no chunk before, the first split is not undone. |  |
| B | kept | `sys/mi_sys_chunk.c` MI_SYS_Chunk_ExchangeBufinfo | An address without a chunk returns with the semaphore held. | worth fixing |
| B | kept | `sys/mi_sys_pass.c` DoDirectBufTask | With a timeout of 0 the buffer info leaks when the insert fails. |  |
| B | kept | `sys/mi_sys_pass.c` KickOffInputTask | The error paths release the buffer config twice. |  |
| B | fixed | `common/common_process.c` MI_COMMON_AddResource | When the record of a new process cannot be allocated the function returns with the lock of the list taken: every later open resource waits for ever. | the lock is released |
| B | kept | all `*_ioctl.c` with MI_COMMON_AddResource | The result is ignored: when memory runs out the object exists, but is not released at the end of the process and cannot be destroyed by it. | fixed for the LDC device and channel |
| B | fixed | `common/mi_common_cjson.c` mi_common_CjsonLoad | When the file cannot be opened for the second time it is read and closed through a file handle that was never set. | returns NULL |
| C | kept | `sys/mi_sys_impl.c` MemCacheDestroy | The cache of the metadata is destroyed twice. | on unload |
| C | kept | `sys/mi_sys_impl.c` InitDevPass | The limits of the port counts are one too high (`> 3`, `> 9`). |  |
| C | kept | `sys/mi_sys_impl.c` DisableInputPort | Returns the bare number 0x12, not an MI error code. |  |
| C | kept | `sys/mi_sys_dma.c` BufBlitPa | The text "Illegal src param" prints the y of the destination. |  |
| C | kept | `sys/mi_sys_mma_heap.c` | A 32-bit value is printed with `%llx`. |  |
| A | fixed | `sys/sys_ioctl.c`, `sys/mi_sys_impl.c` MI_SYS_IMPL_ChnInputPortSetUserPicture | The call starts a thread that uses the buffer handle. If the picture was not enabled afterwards, neither the program nor its end stopped the thread, and returning the buffer freed the handle under it. | the thread is recorded when it starts and ends before the handle is freed |
| A | fixed | `sys/mi_sys_impl.c` MI_SYS_IMPL_ChnInputPortGetBuf | Sleeps on the input port without holding the device, so a device closed meanwhile was used after it was freed. | closing the device wakes the callers and waits for them; they get MI_ERR_SYS_NOBUF |
| B | fixed | `sys/mi_sys_proc.c` MI_SYS_Proc_DevCommonReg | The `/proc` file was created before its device was set, so a program reading it at that moment stopped the kernel. | the device is set first |

## Sensor

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `sensor/mi/src/mi_sensor_impl.c` MI_SENSOR_IMPL_CustFunction | A direction out of range is reported but the call goes on; the data size from the application is not limited and a failed allocation only prints. | worth fixing |
| A | kept | `sensor/drv/src/common/sensorif/drv_sensor_if.c` DRV_SENSOR_IF_GetInfo | Has no case for a sensor without HDR, so linear sensors report HDR mode 7 (the maximum). |  |
| A | kept | `sensor/mi/src/mi_sensor_cjsonparser.c` lane_select, lane_swap | The lists of the JSON file are written without a limit. | the file comes from the root file system |
| A | kept | `sensor/mi/src/mi_sensor_cjsonparser.c` GPIO mode | The name table has 1 entry, the loop reads 3. |  |
| A | kept | `sensor/mi/src/mi_sensor_cjsonparser.c` | A missing string (NULL) is passed on to the comparison of the hardware class. |  |
| A | kept | `sensor/mi/src/mi_sensor_cjsonparser.c` LoadExtrnalConfig | Looks for the file in the other folders but then opens the first path. |  |
| A | kept | `sensor/drv/` CSI_UT, DrvSensorIfUt | Test commands are read with `%s` into buffers of 64 and 128 bytes. | root only |
| A | kept | `sensor/drv/src/common/sensorif/drv_sensor_if.c` status output | The string table is read with an unchecked index. |  |
| C | kept | `sensor/drv/src/common/csi/drv_csi_isr.c` DRV_CSI_ISR_IsrHandler | The "done" interrupts of virtual channel 2 are counted for channel 3. |  |
| C | kept | `sensor/drv/src/common/sensorif/drv_sensor_if.c` DRV_SENSOR_IF_FrameStartNotify | Clears its result only; the infrared information is never set. |  |
| C | kept | `sensor/mi/src/` | The text "PadId range 0~3" names a pad too many. |  |

## VIF

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `vif/mi/mi_vif_impl.c` SelectCustFunc | Command 2 stores a function address from the application, which the kernel calls later. | worth fixing |
| A | kept | `vif/mi/mi_vif_impl.c` SelectCustFunc | The results of SetSleepMode and SetAeShutterGain and a wrong size are ignored; the call returns 0. |  |
| A | kept | `vif/drv/src/common/drv_vif_link.c` DRV_VIF_FindLinkByDestSubdev | Compares only the number of the sub device, not its type. |  |
| A | kept | `vif/drv/` QueueBuff, QueryBuffInfo, EventInit | Shared lists are used without a lock. |  |
| A | kept | `vif/mi/mi_vif_impl.c` _MI_VIF_IMPL_WaitPortAllFrameDone | Waits without end when a task never comes back. |  |
| A | kept | `vif/mi/mi_vif_impl.c` callback list | The list is walked and checked outside its lock. |  |
| A | kept | `vif/hal/chip/iford/hal_vif.c` HAL_VIF_ItuTdmEnable | A table of 2 registers is read at group * 4. |  |
| A | kept | `vif/hal/chip/iford/hal_vif.c` HAL_VIF_IspVifIntRawStatus | Reads the old 9-bit status register instead of the new one. |  |
| A | kept | `vif/mi/mi_vif_debug.c` MI_VIF_DEBUG_DumpFrame | In HDR mode the height is halved once more for each plane. |  |
| B | fixed | `vif/drv/src/common/drv_vif_link.c` DRV_VIF_LinkCreate | On failure the link is destroyed and then freed again; it is also taken from a list it was never put in. | the link is put in the list first and freed once |
| B | kept | `vif/mi/mi_vif_impl.c` EnableDev, DisableDev, EnableOutputPort, DisableAllOutputPort | Return with the device lock held when the sys device handle is NULL. | worth fixing |
| B | kept | `vif/mi/mi_vif_pass.c` MI_VIF_PASS_OnBindOutputPort | Returns with the device lock held when the realtime bind check fails. | worth fixing |
| B | kept | `vif/hal/chip/iford/hal_vif_if.c` WdmaQueueBuff, WdmaCfg, WdmaReset | The error returns leave the clock gate of the write DMA switched the wrong way. |  |
| B | kept | `vif/mi/mi_vif_impl.c` _MI_VIF_IMPL_DevCfg | An allocation failure of the channel configuration is ignored. |  |
| B | kept | `vif/mi/mi_vif_pass.c` _MI_VIF_PASS_GetFrameDoneCnt, DequeueOutputTaskDev | The buffer info is read before, or without, its NULL check. | the second only with latency debugging on |
| B | kept | `vif/drv/` module start | A failed start leaves its interrupts requested. |  |
| B | kept | `vif/hal/chip/iford/hal_vif.c` HAL_VIF_Init, WdmaInit | Register mappings are not checked and never given back. |  |
| C | kept | `vif/drv/` irq name | One static buffer holds the name of both interrupts. |  |
| C | kept | `vif/drv/src/common/drv_vif_api.c` DRV_VIF_QueryOutputInfo | Clears 4 bytes, the size of the pointer, instead of the structure. |  |
| C | kept | `vif/mi/mi_vif_work.c` MI_VIF_WORK_ThreadWqFlush | Uses a pool that is never set up. | nobody calls it |
| C | kept | `vif/mi/` line count event | Runs the callbacks of the frame start. |  |
| C | kept | `vif/mi/mi_vif_impl.c` | The message about the crop range ends with the characters `\n`. |  |
| A | fixed | `vif/mi/mi_vif_impl.c` _MI_VIF_IMPL_GroupStitchCfg | Every bit of the stitch mask is an index into the table of the two inputs; higher bits read and wrote behind it. | such a mask is refused with MI_ERR_VIF_INVALID_PARA |
| A | fixed | `vif/vif_ioctl.c` CreateDevGroup | A second program that asked for a group that was there already was recorded as its owner; its end destroyed the group of the first. | same answer, but only the creator destroys it |

## RGN

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `rgn/hal_common/iford/hal_rgn_cmdq.c` HAL_RGN_CMDQ_Create | The memory queue of the encoder is created with the type of the normal queue. Disable and Enable then write 12-byte entries into a buffer for 8-byte entries. | worth fixing |
| A | kept | `rgn/hal_common/iford/hal_rgn_cmdq.c` | Writes past the end of the queue are dropped without an error. |  |
| A | kept | `rgn/mi_rgn_drv.c` _MI_RGN_DRV_WindowUpdate | Returns success when the queue is full. |  |
| A | kept | `rgn/mi_rgn_impl.c` SetBitMap | Returns 0 for a pixel format it does not support. |  |
| A | kept | `rgn/hal_common/iford/hal_rgn_mff.c` SetOnOff, VencSetOnOff | Read the old state of the first window whatever the group is. |  |
| A | kept | `rgn/hal_common/iford/hal_rgn_mff.c` HAL_RGN_MFF_SetPalette | Always fails. |  |
| A | kept | `rgn/mi_rgn_sys.c` MI_RGN_SYS_FillRectBuf | 2, 4 and 8-bit formats are filled with the raw colour value and 1-bit with 0; a rectangle outside the canvas only prints. |  |
| A | kept | `rgn/hal_common/iford/` register base | A device number that is not listed gives register base 0. |  |
| A | kept | `rgn/mi_rgn_state.h` checkout | The new state is stored directly, so the hold bit is lost. |  |
| B | kept | `rgn/` HAL_RGN_CMDQ_Create, CreateBufListHead, GetBuf, AllocBuf | Allocations are cleared or used without a NULL check. | worth fixing |
| B | kept | `rgn/hal_common/iford/hal_rgn_mff.c` HAL_RGN_MFF_Create | Tests the address of the result instead of the allocation; the palette is not checked. | worth fixing |
| B | kept | `rgn/mi_rgn_drv.c` _MI_RGN_DRV_WindowCreate | A failed allocation is given to the free function, which stops the kernel on NULL. |  |
| B | fixed | `rgn/rgn_ioctl.c` MI_RGN_IOCTL_DetachFromChn | When a detach fails the record for the end of the process is put back with the channel port in place of the handle, so the region stays attached when the process ends. | the record holds handle and port |
| C | kept | `rgn/hal_common/iford/hal_rgn_cmdq.c` MemRegUpdate | Tests one function pointer and calls another. | both are always set |
| C | kept | `rgn/` HAL_RGN_GOP_IsSupportGopFmt | Accepts any format on the cursor layer. |  |
| C | kept | `rgn/` messages | "Too many different format OSD" is printed without its values; SetContrast prints blue twice; SetColorKey prints the enable flag as red. |  |

## AI, AO and AIO

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `ai/mi_ai_impl.c` MI_AI_IMPL_SetMute | Takes a lock with an unchecked channel group, and the parameter errors return with both locks held. | |
| A | fixed | `ai/mi_ai_impl.c` SetMute, GetMute, SetDpgaGain, GetDpgaGain | With 16 channels in a group they run over tables of 8 values and 4 interfaces. | the first 8 channels are used |
| A | fixed | `ai/ai_ioctl.c`, `ao/ao_ioctl.c` OpenWithCfgFile | The path from the application may have no end. | |
| A | kept | `ai/mi_ai_impl.c` HwTimerCb, HwWdmaCb, DoXrunCb | The sys handle is used without a NULL check. |  |
| A | kept | `ai/mi_ai_impl.c` resume | Passes the number of channel groups as the number of interfaces. |  |
| A | kept | `ao/mi_ao_impl.c` ParseI2sTx | Reads "bSyncClock" as the number of TDM slots. |  |
| A | kept | `ao/mi_ao_impl.c` Write, StartDma | Retry without end when the DMA does not start. |  |
| A | kept | `aio/hal_common/drv_audio.c` _AudDmaRdCopyI32, _AudDmaRdCopyN32, _AudDmaWrCopyN32 | Are empty: 32-bit playback and 32-bit separate-channel capture are accepted but copy nothing. |  |
| A | kept | `aio/hal_common/mhal_audio.c` direct DMA numbers | The number is raised by 2 twice: capture gets a playback DMA, and playback number 14 is past the end of the DMA tables and is written. | worth fixing |
| A | kept | `aio/hal_common/mhal_audio.c` MhalAoStart | Always checks playback DMA A for an underrun. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudDirectDmaRateSet | Writes 8 kHz with mask 0x0004 instead of 0x00f0. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudDpgaSetGainOffset | Uses the register of DPGA A for G, and a wrong one for J. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudI2sSetTdmDetails | Stores the TX settings in the wrong table entry, so the status is wrong. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudDmaClearInt | Always waits for the playback bit, also when it clears a capture interrupt. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudAiSetIfSampleRate | Sets 48 kHz for 96 kHz. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` _HalAudBckCalculate | Tests the receive clock for both directions. |  |
| A | kept | `aio/hal_common/iford/hal_audio.c` HalAudDigMicSetGain | Stores the gain before the channel is checked. |  |
| A | kept | `aio/hal_common/iford/hal_audio_os_api_linux.c` HalAudApiDtsInit | Reads 2 values of ADC_OUT_SEL and passes on 4. |  |
| A | fixed | `ai/ai_ioctl.c` MI_AI_IOCTL_AttachIf | The number of interfaces is not checked: more than 8 write over the stack, which stops the kernel. Any program that can open the device can do it. | returns MI_AI_ERR_ILLEGAL_PARAM |
| B | kept | `ai/mi_ai_impl.c` EnableChnGrp | When the output port fails the channel stays enabled and the DMA runs. |  |
| B | kept | `ai/mi_ai_impl.c` OpenWithCfgFile | The JSON tree leaks when the open fails. |  |
| B | kept | `ao/mi_ao_impl.c` OpenWithCfgFile | The device stays open when a later step fails. |  |
| B | kept | `ao/mi_ao_impl.c` Open | A failed DMA open of a pass-through device frees buffers that were never allocated. |  |
| B | kept | `aio/hal_common/drv_audio.c` DrvAudOpenDma | A late error leaks the PCM data and the interrupt. |  |
| B | kept | `aio/hal_common/iford/hal_audio.c` HalAudDmaSineGenGetEnable | Returns 0 for DMIC and AMIC without setting the result. |  |
| C | fixed | `ai/mi_ai_impl.c` EnableChnGrp | "Chn %d failed to enable output port" is printed without the channel. | only the text differs |
| C | kept | `ai/mi_ai_impl.c` ParseI2sRx | An error is printed with `%s` but without its argument. |  |
| C | kept | `aio/hal_common/iford/hal_audio.c` HalAudGetI2sStatus | The mode is copied into the wrong field, the word select fields are never filled. |  |
| C | kept | `ao/mi_ao_impl.c` | The message about a failed restart always names device 0. |  |
| B | fixed | `ai/mi_ai_impl.c` EnqueueAsyncOutputTaskCb, OnPollingAsyncOutputTaskConfigCb | For a device that is not started the resource mutex is released without having been taken. | returns directly |

## Shadow

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `shadow/mi_shadow_impl.c` SetChannelStatus, GetPortBuf, SetInputPortBufExtConf, SetOutputPortBufExtConf | Channel and port come from the application and are not checked. | worth fixing |
| A | kept | `shadow/mi_shadow_impl.c` GetPortBuf | The error path unmaps into its own parameter and then clears the buffer info of sys. | worth fixing |
| A | kept | `shadow/mi_shadow_impl.c` RegisterDev, UnRegisterDev | One global debug pointer is allocated for each device and freed for each device: two devices leak it and free it twice. | worth fixing |
| A | kept | `shadow/mi_shadow_impl.c` SuspendNotify | Always walks 16 channels, whatever the device has, and waits without end when a buffer does not come back. |  |
| A | kept | `shadow/mi_shadow_impl.c` CopyDumpBufFromUser | Copies 32 KB without an end mark, stops the kernel on a NULL address and ignores a failed copy. | worth fixing |
| A | kept | `shadow/mi_shadow_impl.c` WaitCallBack | Ignores the time limit of the caller, and holds the read lock while it waits. |  |
| A | kept | `shadow/mi_shadow_impl.c` DeInit | The end of any client removes all devices. |  |
| B | kept | `shadow/mi_shadow_impl.c` RegisterDev | Every failed allocation returns with the write lock held and leaks the channel data. | worth fixing |
| B | kept | `shadow/mi_shadow_impl.c` BufQueueInit | Allocations are not checked and the result is ignored; the channel count has no limit. | worth fixing |
| B | kept | `shadow/mi_shadow_impl.c` SetChannelStatus | The channel is marked as enabled even when enabling fails. |  |
| C | kept | `shadow/mi_shadow_impl.c` WaitOnInputTaskAvailable | Always returns 0. |  |
| C | kept | `shadow/mi_shadow_impl.c` ioctl table | ExitEventThread has the size of another command. |  |

## Dummy

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `dummy/mi_dummy_impl.c` | Module, device and channel numbers from the application are used as table indexes without a check. | worth fixing |
| A | kept | `dummy/mi_dummy_impl.c` channel check | Compares as signed, so negative numbers pass. | worth fixing |
| A | kept | `dummy/mi_dummy_impl.c` SetMiuProtect | The number of clients is not limited to 32 and the heap names are not ended. | worth fixing |
| A | kept | `dummy/mi_dummy_impl.c` | The sys handle of a device that is not enabled is NULL and is passed on. |  |
| A | kept | `dummy/mi_dummy_impl.c` | The number of sub planes is not limited. |  |
| A | kept | `dummy/mi_dummy_impl.c` HWTIMER mode | The timer is never registered, so the mode uses a NULL timer. |  |
| A | kept | `dummy/mi_dummy_impl.c` ProcessExit | The end of any client removes all devices. |  |
| B | kept | `dummy/mi_dummy_impl.c` InitDev | A failed cache leaves the device registered. |  |
| B | kept | `dummy/mi_dummy_impl.c` IsSWFenceDone | Uses the fence uninitialised when it cannot be read. |  |

## Debug

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `debug/mi_debug_sensor.c` OnDumpPadAttr, PlaneAttr, SetFps, SetMirrorFlip | The pad table is indexed as a pointer to arrays: pads 1 and 2 read past it, SetMirrorFlip writes there. | worth fixing |
| A | kept | `debug/mi_debug_shadow.c` OnDumpDevAttr | Uses the text of the application as the format string. | worth fixing |
| A | kept | `debug/hal_vif_debug.c` HalVifProcInit | Gives the address of a local variable to the proc files; each later read uses a dead stack address. | worth fixing |
| A | kept | `debug/hal_venc_debug.c` VencDebugProcParseCfg | Lines over 63 bytes and more than 64 lines write past the buffers; a missing value is used as NULL. | root only |
| A | fixed | `debug/hal_scl_debug.c` _HAL_SCL_DEBUG_DvDropStore | Reads a 32-bit number into a byte on the stack. In SigmaStar's object this clears the device number, so the setting always goes to device 0. | device 1 is now set when it is asked for |
| A | kept | `debug/hal_disp_debug.c` _HAL_DISP_DEBUG_IntsShow | debug and disp were built with different sizes of the interrupt history, so the file prints other data as counters. |  |
| A | kept | `debug/hal_disp_debug.c` _HAL_DISP_DEBUG_CfgShow | Prints the matrix number with `%s` and lacks the argument for the sharpness. | worth fixing |
| A | kept | `debug/hal_disp_debug.c` _HAL_DISP_DEBUG_ParsingCommand | An empty command writes before the argument array. |  |
| A | kept | `debug/hal_isp_debug.c` IspFileWriteStore | The file name is read with `%s` into 32 bytes; device and channel numbers are not checked. | root only |
| A | kept | `debug/mi_debug_ai.c` ProcDumpMhalChn, ProcDumpMiChn | A parameter error releases a lock that was not taken. |  |
| A | kept | `debug/mi_debug_rgn.c` DumpRgnBufToFile | An empty canvas list returns with its semaphore held. | worth fixing |
| A | kept | `debug/mi_debug_rgn.c` DumpChannelPortInfo | LINE regions are always shown as off and their list entries leak. |  |
| A | kept | `debug/mi_debug_ldc.c` ProcDumpAlgoBin | The test for the private buffer is the wrong way round. |  |
| A | kept | `debug/mi_debug_ldc.c`, `debug/mi_debug_vdisp.c`, `debug/mi_debug_wbc.c`, `debug/mi_sys_dump_common_info.c` | File paths are joined in fixed buffers, partly without a limit. | root only |
| A | kept | `debug/mi_debug_vif.c`, `debug/mi_debug_isp.c`, `debug/mi_debug_sensor.c` | Device, port and channel numbers of commands are not checked. | root only |
| A | kept | `debug/` vif ProcForceDeque and ProcDataGen, sensor ProcSetIr, venc commands, rgn ForceUpdate, scl HvspStore | Read one argument more than they checked. |  |
| A | kept | `debug/mi_debug_scl.c` ClearBuf | Always looks up channel 0. |  |
| A | kept | `debug/mi_debug_scl.c` AvgMode | Returns "not supported" also on success. |  |
| A | kept | `debug/mi_debug_venc.c` OnDumpDevAttr | Without show_all no device is printed. |  |
| A | kept | `debug/mi_debug_vif.c` ProcMaskVif, ProcHwReset | The first always changes group 0, the second only prints. |  |
| A | kept | `debug/hal_sys_debug.c` RunPos | Engine 8 passes the check but the table ends at 7. |  |
| A | kept | `debug/` disp OnExecCmd | Compares one letter too few, so a wrong last letter is accepted. |  |
| B | kept | `debug/hal_isp_debug.c` HalIspProcInit | The last error path removes "isp" twice and leaves "mload". |  |
| B | kept | `debug/` | Several allocations are not checked. |  |
| C | kept | `debug/mi_debug_isp.c` | FRC rates are divided by a zero denominator. |  |
| C | kept | `debug/mi_debug_wbc.c` OnDumpDevAttr | A 64-bit count is printed with `%d`, so the next column is wrong. |  |
| C | fixed | `debug/mi_debug_ive.c` | The GMM line lacks its model number, all values are shifted. | only the text differs |
| C | fixed | `debug/mi_debug_vdisp.c` DumpIn | A status is printed without its channel. | only the text differs |
| C | fixed | `debug/mi_debug_sensor.c` SetMirrorFlip | "Dev %d, Set Mirror" is printed without its values. | only the text differs |
| C | kept | `debug/mi_debug_fb.c` SetShow, SetColorKey | The error text prints the wrong argument. |  |
| C | fixed | `debug/mi_debug_sys.c` `_MI_SYS_Cmd_MiuBist` | With two arguments the message prints argv[2], which was never given. | prints MIU_BIST_ALL, only the text differs |

## ISP

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `isp/mi_isp_impl.c` `MI_ISP_IMPL_GetIQApiData` | The data length from the application is not checked; above 81920 bytes the copy writes past the kernel buffer. SetIQApiData does check it. | worth fixing |
| A | kept | `isp/mi_isp_impl.c` `MI_ISP_IMPL_LoadPortZoomTable` | The table size (entries * 10) overflows for a large entry count. | worth fixing |
| A | kept | `isp/mi_isp_impl.c` `MI_ISP_IMPL_StartPortZoom` | With the debug level for function entry the attribute pointer is read before its NULL check. | |
| A | kept | `isp/mi_isp_impl.c` `MI_ISP_IMPL_GetOutputPortParam` | The channel stays locked when the port does not exist. | worth fixing: the next call for the channel hangs |
| A | kept | `isp/isp_ioctl.c` CallBackTaskRegister, CallBackTaskUnregister | An application can set the address that the kernel calls at the end of a frame. | worth fixing |
| A | kept | `isp/mi_isp_modparam.c` | Arrays of the JSON settings are read with the size in bytes as the number of entries, so a longer JSON array writes past them. | the same call is wrong in scl |
| A | kept | `isp/hal_common/ispmid/isplog.c` `IspLogPrintTimeStamp` | A 64-bit time is printed with `%lu`, so the following `%s` takes the upper half of the time as an address. With log flag 0x40 the kernel crashes. The log also runs past its 512 bytes. | worth fixing |
| A | kept | `isp/` `Do3AStatsPostProcessing` | "%s Ch[%d][%d] was not esist" is printed without its arguments: `%s` takes a random address. | worth fixing |
| A | kept | `isp/hal_common/ispmid/libcamera.c` `LIBCAMERA_CameraIspGetHistoStats` | The second histogram is copied from behind the first one (first address + size) and not from its own address, which is only tested for NULL. | |
| A | kept | `isp/hal_common/ispmid/libcamera.c` | Several functions read `_pIspChDatas[nCh]` before the channel number is checked. | |
| A | kept | `isp/hal_common/iford/ispalgo/iq_api.c` pIQ_Cali_LSC_Apply, pIQ_Cali_ALSC_Apply | A header with too many tables or a too large grid is noticed, but the data is still processed and written past the arrays on stack and heap; allocations are used unchecked. | |
| A | kept | `isp/hal_common/iford/ispalgo/iq_api.c` `IQ_API20_SET_ALSC` | The grid size from the application is not checked; above 27x17 it writes past the table. | worth fixing |
| A | kept | `isp/hal_common/iford/ispalgo/iq_api.c` `LutGen_WDR_BG2LY1_WEIGHT` | The filter and detail values from the application index tables of ten entries on the stack without a check; the chosen entry is also changed in place, so larger values overwrite the stack. | worth fixing |
| B | fixed | `isp/` `DrvAlgo_IF_IQ_GetWDRCURVE_Param` | With a NULL handle the curve is copied from address 0x66ca4 before the error is returned. | the error is returned first |
| B | kept | `isp/hal_common/iford/ispalgo/iq_shadow.c` `WriteRegs` | An unknown register bank is written through a NULL pointer. | not reached by the shipped tables |
| B | kept | `isp/` `LineCntHitProc`, `DRV_ISP_3aStatisticConfig`, `AllocIQDataBuf` | Pointers are used before or in spite of their NULL check. | |
| B | kept | `isp/` `IQ_Patch_WDRCurveAlignHDRtoLDR`, `_MI_ISP_DEBUG_WriteOutTaskFile` | Allocations are not checked. | |
| B | kept | `isp/` `IspRegSetHDR`, `IspRegSetSpikeNR`, `IQ_Patch_WDRLOC_calc_nr_th_gain` | Division by values of the tuning file, which can be 0. | |
| C | kept | `isp/` several | Log lines with missing or wrong arguments: `HalIspRotConfig` (64-bit value with `%x`), `MS_CAM_IspApiSet` and `libcamera_io.c` "Size not match" (address of a text as a number), `LoadIqFile`, `mi_isp_trans.c`, `mi_isp_check.c`, `mi_isp_pass.c`. | |
| A | fixed | `isp/isp_ioctl.c` CreateChannel | A second program that asked for a channel that was there already was recorded as its owner; its end destroyed the channel of the first. | same answer, but only the creator destroys it |

## SCL

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `scl/mi_scl_check.c` `MI_SCL_CHECK_DestroyDev` | A refused `DestroyDevice` has already lowered the reference count. The next one wraps below 0 and the device can never be destroyed. | worth fixing |
| A | kept | `scl/mi_scl_modparam.c` | Arrays of the JSON settings are read with the size in bytes as the number of entries. | |
| A | kept | `scl/mi_scl_pass.c` `MI_SCL_PASS_Lock` | A channel that is destroyed while the function waits for its lock is used after it was freed. | |
| B | fixed | `scl/mi_scl_impl.c` `MI_SCL_IMPL_StretchBufByVdec` | A task whose start fails is freed while it is still in the list. | it is taken out of the list first |
| B | kept | `scl/mi_scl_impl.c` EnableOutputPort, DisableOutputPort | Any process can switch the ports of another one. | |
| C | kept | `scl/` | Log lines with missing arguments: `MI_SCL_CHECK_DevChnCreateOutPortSupport`, `MI_SCL_DRVCFG_SetClkCfg`, `ClkDescriptInit`, `AllocDirectValidAddrBuf`. | |

## VENC

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | kept | `venc/mi_venc_impl.c` `MI_VENC_IMPL_SetParams` | SetMaxStreamCnt with 0 returns with the channel locked; the next call for the channel never comes back. | worth fixing |
| A | kept | `venc/mi_venc_impl.c`, `venc/venc_ioctl.c` ReleaseFrame, RingPool calls | The pool handle from the application is used as a kernel pointer, so any program can crash the kernel or read through it. | worth fixing |
| A | kept | `venc/mi_venc_debug.c` `MI_VENC_DEBUG_NeedForceReset` | Division by zero when forced reset is switched on and the critical count is 0. | debug interface only |
| A | kept | `venc/mi_venc_core.c` `MI_VENC_CORE_IsFrameLost` | Division by the number of frames in the GOP, which is 0 when two IDR frames follow each other, and by the source frame rate. | |
| A | kept | `venc/mi_venc_core.c` `_MI_VENC_CORE_SetSplitInfo` | A slice row count of 0xffffffff becomes 0 and passes the check. | |
| A | kept | `venc/mi_venc_impl.c` _MI_VENC_IMPL_SetCrop, _MI_VENC_IMPL_SetRoiCfgParam | Offset plus size can overflow and pass the check. | worth fixing |
| B | kept | `venc/mi_venc_impl.c` _MI_VENC_IMPL_SetRoiCfgParam | The alignment check of a region (16 for H.264, 32 for H.265) refuses only when x, y, width and height are all unaligned. One aligned value lets the other three pass. | worth fixing |
| A | kept | `venc/hal_common/drv/jpe/sstar_v3/drv_jpe_rc.c` `DrvJpeRcSeqInit` | Bit rate times frame rate denominator is calculated in 32 bits and overflows for rates such as 30000/1001, so the pictures get a wrong size. | |
| A | kept | `venc/hal_common/hal/iford/venc/sstar_v5/` mfe, mhe scaling lists | Division by the values of the user's scaling list, which can be 0. | |
| B | kept | `venc/hal_common/drv/jpe/sstar_v3/drv_jpe_ctx.c` `_DrvJpeCtxCaculateQFactor` | The Q-factor offset is subtracted in 8 bits: a small factor wraps round to the best quality. | |
| B | kept | `venc/mi_venc_impl.c` `_MI_VENC_IMPL_ApplyCustomMap` | An unknown map address is reported as success. | |
| B | kept | `venc/mi_venc_impl.c` `MI_VENC_IMPL_SetParams` | A JPEG quality out of range is replaced by 75 and the bad value is then stored over it. | |
| B | kept | `venc/mi_venc_impl.c` `MI_VENC_IMPL_StopRecvPic` | Without driver functions it returns without giving the power reference back. | |
| C | kept | `venc/` `fw_util_queue_last_idx` | Returns the queue size and not 0 when the index equals the size. | not reached with a valid queue |
| C | kept | `venc/mi_venc_core.c`, `drv_jpe_marker.c` | Log lines with missing arguments; "no enough outbuf" prints the address of the function name as the size. | |
| A | fixed | `venc/mi_venc_impl.c` MI_VENC_IMPL_DestroyChn, MI_VENC_IMPL_DeInit | The use count of a channel was lowered before the channel was stopped. When that failed (a stream not given back), the channel could not be destroyed any more, and the end of the program waited for ever on a lock it held itself; the encoder was gone until a restart. | the count goes with the channel, and the devices are closed without the lock |
| A | fixed | `venc/venc_ioctl.c` CreateChn | A second program that asked for a channel that was there already was recorded as its owner; its end destroyed the channel of the first. | same answer, but only the creator destroys it; streams the second one holds are still given back |
| A | fixed | `venc/mi_venc_impl.c` MI_VENC_IMPL_InitDev, MI_VENC_IMPL_DeInitDev, MI_VENC_IMPL_DupChn | The device number, and the channel number in DupChn, are used as index without a check. | returns MI_ERR_VENC_INVALID_DEVID or MI_ERR_VENC_INVALID_CHNID |

## IPU, IVE

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `ipu/ipu_v2/` `MI_IPU_IMPL_Invoke` | The numbers of tasks and tensors from the application are not checked: the size of the table can overflow, and more than 60 tensors in a task run over the table of the task. | returns an error |
| A | kept | `ipu/ipu_v2/` `MI_IPU_IMPL_CreateDev` | The number of the variable group from the application is used without a check. | worth fixing |
| A | kept | `ipu/ipu_v2/` `MI_IPU_TrackThreadExit` | A process that opens the device twice loses all its channels when it closes one of the two. | |
| A | kept | `ive/ive_ioctl.c`, `ive/mi_ive_impl.c` | The channel number from the application is used as an index in every call without a check. | worth fixing |
| C | kept | `ive/` | "req is busy, state=%d" is printed without the state. | |

## DISP, FB, VDISP, LDC

| Class | Status | Location | Problem | Note |
|---|---|---|---|---|
| A | fixed | `ldc/` device and channel calls | The device and channel numbers from the application select a lock without a check. | returns an error |
| A | fixed | `fb/mi_fb_impl.c` MI_FB_IMPL_SetCursorAttr | The picture of the cursor is mapped with a length of 0, which gives no mapping: every new picture is read from address 0 and stops the kernel. Its size is not checked against the 64 KiB buffer either. | the real length is mapped and released; a picture above 64 KiB (128x128 with 4 bytes per pixel) returns MI_ERR_FB_ILLEGAL_PARAM |
| A | fixed | `fb/mi_fb_impl.c` MI_FB_IMPL_SetCmap, MI_FB_IMPL_GetCmap | Each call leaves its three or four mappings behind, and SetCmap its copy of the table as well. A length of 2^31 or more overflows and runs past the buffers, a failed mapping is used. | |
| A | kept | `fb/mi_fb_impl.c` MI_FB_IMPL_SetCursorAttr, SetCmap, GetCmap | The physical addresses of the caller are not checked. | worth fixing. The library takes the buffers from `/dev/msys`, not from an MMA heap, so a check against the heaps would refuse them |
| B | kept | `disp/hal_common/iford/hal_disp_clk.c` HalDispClkSetOdclk, HAL_DISP_CLK_SetGpCtrlCfg | Values are used uninitialised (clock register 0x113348 bits 12 to 15, and the enable flag). | |
| B | kept | `vdisp/` `_MI_VDISP_IMPL_CheckInputAlignment` | The common divisor is calculated with 0, so the alignment test can be wrong. | |
| B | kept | `ldc/` `MI_LDC_IMPL_Insmod` | 36 bytes are allocated and the address just behind them is passed on. | nothing is written there |
| B | fixed | `ldc/ldc_ioctl.c` CreateDevice, CreateChannel | When the record for the end of the process cannot be made, the call reports success, but the process can neither destroy the object nor is it released later. | the object is destroyed and the error returned |
| C | kept | `disp/`, `fb/`, `ldc/` | Log lines with missing arguments or 32-bit values printed as 64-bit: disp gamma table address; fb "did not open", `_MI_FB_NORMAL_HalSetAlphaForCur`; ldc hal, pass and resource manager. | |
| A | fixed | `vdisp/mi_vdisp_impl.c` OpenDevice, CloseDevice | The structure for the `/proc` files is allocated by every open and the last one is freed by every close: a double free with two devices, and use after free in the file of the one left open. | one static structure |
| A | fixed | `vdisp/vdisp_ioctl.c` ProcessExit | The end of any program that had the module open closed all devices. A device that was opened but not started stayed open when its program was killed with channels enabled. | only the program that initialised the module closes them, with the channels disabled first |
