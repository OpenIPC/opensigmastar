# Infinity6E: SigmaStar bugs found in mhal.ko

Noted while rebuilding `mhal.ko` from source, by reading the code and by comparing
it with SigmaStar's module in emulation. Severity 1 marks the two that were seen
as kernel oopses of SigmaStar's module on an SSC30KQ camera; the others were not
reproduced on a camera or in QEMU. The target is the module in the OpenIPC
firmware; rows that name "the firmware build" do not apply to the module of the
9.1.0 SDK. The rebuild keeps SigmaStar's behaviour for a
correct program; some of them are fixed in our source. The severity scale is that of `mercury6-vendor-bugs.md`:

- 1-3: crash, hang, memory corruption, wrong data in normal use, crashes and
  leaks on error paths (1: reproduced)
- 4-6: rare error paths, debug output, cosmetic, dead code

Locations are paths below `kernel/infinity6e/mhal`. Four bugs of the SDK module are
already fixed in the firmware's and are not listed: `DrvVif_ISR` called the check
instead of the clear function, `IQ_API20_SET_YEE` copied the automatic values in
manual mode, `IQ_INTERPA_HSV` overwrote its input tables, and the channel limit
was 32 for a table of 4.

Totals: severity 1: 3, severity 2: 69, severity 3: 69, severity 4: 45, severity 5: 44, severity 6: 59. Fixed: 16, open: 273.

## aio

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/aio/drv/src/common/drv_audio.c` | The `_AudDmaRdCopy*` functions and `_WaitForAvail` use the DMA substream without a NULL check; effect: NULL dereference when a stream is not open | crash | bad input or bad configuration |
| 1 | fixed | `chip_common/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_Init` and `MHAL_AUDIO_DeInit` of the firmware build return with the mutex locked on two paths, from the third open of `mi_ai` and `mi_ao` together on; effect: every later open, close and exit of a program with sound hangs (seen in QEMU) | hang | normal use |
| 2 | open | `chip_common/aio/drv/src/linux/drv_audio_api_linux.c` | `DrvAudApiDtsInit` tests the `of_clk_get` result against NULL, not `IS_ERR`; effect: an error pointer is used as a clock | crash | error path |
| 3 | open | `chip_common/aio/drv/src/common/drv_audio.c` | `_AudDmaRdCopyI32`, `_AudDmaRdCopyN32` and `_AudDmaWrCopyN32` are empty, while 32-bit samples are accepted by the configuration; effect: no samples are copied and success is returned | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/aio/drv/src/linux/drv_audio_api_linux.c` | `DrvAudApiDtsInit` never calls `of_node_put` for the node it looked up; effect: one reference lost per probe | leak | normal use |
| 3 | open | `chip_common/aio/hal/infinity6e/src/hal_audio.c` | `HalAudAtopOpen` and `HalAudAtopClose` of the firmware build let `ePath` 3 pass the range check; effect: the path table is read one entry past its end | wrong data | bad input or bad configuration |
| 4 | open | `chip_common/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_GetPcmOutStartPts` copies the PTS variable to the caller when reading it failed; effect: uninitialised value | wrong data | error path |
| 4 | open | `chip_common/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_ConfigI2sIn` continues after an unknown `eMode` with the translated mode unset; effect: uninitialised value goes to the driver | wrong data | bad input or bad configuration |
| 5 | fixed | `chip_common/aio/drv/src/common/drv_audio.c` | `DrvAudOpenDma` returns on failure without freeing `pPrivateData` or the interrupt; effect: memory leak | leak | error path |
| 5 | open | `chip_common/aio/drv/src/common/mhal_audio.c` | `MHAL_AUDIO_ConfigPcmOut` returns 3 for an unsupported bit width instead of an audio error code; effect: caller sees another module's code | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/aio/drv/src/linux/drv_audio_api_linux.c` | `DrvAudApiDtsInit` prints "Failed to gpio_request" when a pad-mux property cannot be read; effect: misleading message | cosmetic | error path |
| 6 | open | `chip_common/aio/hal/infinity6e/src/hal_audio.c` | `HalAudDmaSetPhyAddr` prints the buffer size under the label `eDmaChannel`; effect: misleading message | cosmetic | error path |
| 6 | open | `chip_common/aio/hal/infinity6e/src/hal_audio.c` | Several messages of the audio HAL have a conversion without an argument (`HalAudDmaWrConfigMch`, `HalAudSetPadMux`); effect: a stack value is printed | cosmetic | error path |
| 6 | open | `chip_common/aio/hal/infinity6e/src/hal_audio.c` | `HalAudDpgaSetGain` prints an unknown channel but writes the register back and returns 1; effect: the caller sees success | wrong data | bad input or bad configuration |

## cmdq_service

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/cmdq_service/drv/src/mhal_cmdq.c` | `MHAL_CMDQ_GetSysCmdqService` uses the private data after `MDrvCmdqInit` returned NULL; effect: NULL dereference | crash | error path |
| 3 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Set_Ratio` ORs the ratio into the bits `HAL_CMDQ_Set_Timer` uses and never clears the old value; effect: wrong timer after a change | wrong data | normal use |
| 4 | open | `chip_common/cmdq_service/drv/src/drv_cmdq.c` | `MDrvCmdqPrintfCrashCommand` indexes the 5-entry name table with the command nibble unchecked; effect: out-of-bounds read, then a wild string pointer | crash | error path |
| 4 | open | `chip_common/cmdq_service/drv/src/drvcmdq_stat.c` | The `DrvCmdqStat*` functions index `gDrvCmdqStatInfo` with the engine id unchecked; effect: out-of-bounds access for an unknown id | crash | bad input or bad configuration |
| 4 | open | `chip_common/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqStatProcWrite` does not check the engine number the user wrote; effect: write outside `gDrvCmdqStatInfo` | crash | debug proc only |
| 5 | open | `chip_common/cmdq_service/drv/src/drv_cmdq.c` | `MDrvCmdqInit` returns NULL on a time-out of the early run or a failed interrupt request without releasing its private data; effect: memory leak | leak | error path |
| 5 | open | `chip_common/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqStatProcShow` does not reset the accumulated command count between engines; effect: later engines show too many commands | wrong data | debug proc only |
| 5 | open | `chip_common/cmdq_service/drv/src/linux/cmdq_proc.c` | `CmdqProcInit` removes the entry that failed instead of the ones created, and never `dbglvl` or the directory; effect: stale proc entries | leak | error path |
| 6 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Print_All` prints CMDQ_dummy twice and "cmdq write >= cmdq end" without its arguments; effect: misleading dump | cosmetic | debug proc only |
| 6 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Get_Phy_TrigEvnt` prints another function's message for an unknown event; effect: misleading message | cosmetic | error path |
| 6 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Skip_Commands` has a third range test that cannot be reached; effect: none | cosmetic | dead code |
| 6 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Clear_TiggerBusIrq` reads the trigger mode register instead of the interrupt register; effect: none today, no caller | wrong data | dead code |
| 6 | open | `chip_common/cmdq_service/hal/infinity6e/src/hal_cmdq.c` | `HAL_CMDQ_Set_Offset_Pointer` writes the end pointer; effect: none today, no caller | wrong data | dead code |

## csi

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 5 | fixed | `chip_common/csi/drv/src/linux/drv_csi_module.c` | `mstar_csi_init` allocates another character device region when the driver registration fails and returns 0, and does not set the device number on success; effect: a region is leaked and the failure is hidden | leak | error path |
| 5 | open | `chip_common/csi/drv/src/linux/drv_csi_module.c` | `csi_remove` leaves a mapped register bank and its device number; effect: stale entries after unload | leak | normal use |
| 6 | open | `chip_common/csi/drv/src/linux/drv_csi_module.c` | `csi_create_bin_file` overwrites the result of the first file; effect: a failure is not reported | cosmetic | error path |
| 6 | open | `chip_common/csi/hal/infinity6e/src/hal_csi.c` | `HalCsiAna4Lane_SkipHsInHSRXMode` ignores its arguments and always writes 0x13; effect: none, all callers pass 0x13 | wrong data | dead code |
| 6 | open | `chip_common/csi/hal/infinity6e/src/hal_csi.c` | `HalCsiAna4Lane_UlpsSetting` always programs PHY 0; effect: none seen for other PHYs | wrong data | normal use |

## dis

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/dis/drv/src/drv_dis_algo.c` | `DRV_DIS_ALGO_Calc_Rsc` writes `rsc_amv[i + 1]` for up to 30 slices into a 30-entry array; effect: the frame time behind it is overwritten | crash | bad input or bad configuration |
| 3 | open | `chip_common/dis/drv/src/drv_dis_algo.c` | `DRV_DIS_ALGO_Calc_Lim` can read `height[-1]`; effect: a wrong limit from the data in front of the array | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/dis/drv/src/drv_dis_algo.c` | `DRV_DIS_ALGO_Calc_Rsc` uses the pitch limit `eis_lim_p` for the negative yaw limit; effect: wrong stabilisation limit in one direction | wrong data | normal use |
| 3 | open | `chip_common/dis/drv/src/mhal_dis.c` | The DIS deinit never frees the FIFO buffer, and the error paths of its init return without freeing; effect: memory leak | leak | normal use |
| 4 | open | `chip_common/dis/drv/src/linux/drv_dis_sysfs.c` | The DIS sysfs parsers use the words of the line without counting them; effect: NULL dereference on a short line | crash | debug proc only |
| 6 | open | `chip_common/dis/drv/src/drv_dis_algo.c` | `DRV_DIS_ALGO_Update_Logger` prints its channel message without the argument, `DRV_DIS_ALGO_EIS_Param_Runtime_Update` prints 64-bit values with `%d`, and the parameter dump prints a pointer as `MatrixOn` and the output width twice; effect: wrong text | cosmetic | debug proc only |

## disp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `chip_common/disp/drv/disp/src/drv_disp_ctx.c` | `DrvDispCtxInit` leaves `gbDispCtxInit` set when an allocation failed; effect: later calls succeed and use NULL | crash | error path |
| 2 | open | `chip_common/disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqEnable` and its users ignore a failed interrupt query and index with an uninitialised number; effect: out-of-bounds access | crash | error path |
| 3 | open | `chip_common/disp/hal/infinity6e/src/hal_disp_irq.c` | `HalDispIrqIoCtl` rejects `TIMEZONE_ENABLE`, which its caller uses; effect: the time-zone interrupt is not enabled that way | wrong data | normal use |
| 4 | open | `chip_common/disp/drv/disp/src/linux/drv_disp_os.c` | `DrvDispOsParsingTxt` copies a line of any length into `LinePattern[1024]`; effect: stack overflow | crash | debug proc only |
| 5 | open | `chip_common/disp/drv/disp/src/drv_disp_irq.c` | `DrvDispIrqGetIsrNum` returns success with interrupt 0 when the DMA query failed; effect: a wrong interrupt is requested | wrong data | error path |
| 5 | open | `chip_common/disp/drv/disp/src/linux/disp_module.c` | `_DrvDispModuleInit`, `_DrvPnlModuleInit` and `_DrvMipiTxCsiModuleInit` ignore the `alloc_chrdev_region` result and add the character device only when the class already existed; effect: a device node with nothing behind it | wrong data | error path |
| 6 | open | `chip_common/disp/drv/disp/src/linux/drv_disp_os.c` | `DrvDispOsGetFileSize` ignores a failed `kern_path`; effect: size of an uninitialised path | wrong data | debug proc only |
| 6 | open | `chip_common/disp/drv/midisp/src/mhal_disp.c` | `MHAL_DISP_DeviceSetPqConfig` and `MHAL_DISP_InputPortSetCropAttr` print the names of other functions, and several messages of the display code lack an argument; effect: misleading messages | cosmetic | error path |
| 6 | open | `chip_common/disp/drv/disp/src/drv_disp_if.c`, `chip_common/disp/hal/infinity6e/src/hal_disp_if.c` | The debug messages of `_DrvDispIfTransDmaBufferAttrToHal` and `_HalDispIfSetDeviceOutputTiming` have fewer arguments than the format; effect: wrong numbers in the log | wrong data | debug proc only |

## divp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/divp/drv/src/mdrv_divp.c` | `MHAL_DIVP_WaitCmdQFrameDone` of the firmware build continues after a NULL command queue or an unknown event; effect: NULL dereference | crash | bad input or bad configuration |
| 3 | open | `chip_common/divp/drv/src/mdrv_divp.c` | `MHAL_DIVP_DestroyInstance` skips the release when no free function was given; effect: the instance is leaked | leak | error path |
| 3 | open | `chip_common/divp/drv/src/mdrv_divp.c` | `MHAL_DIVP_ProcessDramData` of the firmware build leaves `bUpdateHvsp` at 4 instead of clearing it; effect: the scaler tables are loaded again for every frame | wrong data | normal use |
| 4 | open | `chip_common/divp/drv/src/linux/divp_proc.c` | `DivpDumpHvspProcWrite` ignores the text and always dumps with fixed arguments (0x280); effect: other settings cannot be dumped | wrong data | debug proc only |
| 4 | open | `chip_common/divp/drv/src/mdrv_divp.c` | `MHAL_DIVP_CreateInstance` keeps the instance count raised when no channel is free; effect: wrong count | wrong data | error path |
| 6 | open | `chip_common/divp/drv/src/linux/drv_dip_os.c` | `DrvDIPOsClkOn` prints the message of the EMAC driver when the clock is missing; effect: misleading message | cosmetic | error path |

## init

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 5 | open | `chip_common/init/hal/src/infinity6e/module_camdriver.c` | `camdriver_exit` never de-initialises the panel and display drivers; effect: their devices and buffers stay after unload | leak | normal use |
| 3 | open | `chip_common/init/hal/src/infinity6e/module_camdriver.c` | `camdriver_init` returns 0 whatever the 15 drivers it starts return (a failure is printed now); effect: the module loads although a driver is missing, and the MI modules call into it | crash | error path |

## isp

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 3 | fixed | `chip_common/isp/drv/src/linux/drv_isp_module.c` | The debug command `isp_isr` requests the interrupt, and nothing gives it back; effect: a call into a module that is gone | crash | debug proc only |
| 2 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `HalIsp_Init` returns 0 when its allocation fails; effect: the caller continues with a NULL handle | crash | error path |
| 2 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `ISP_AWB_SetWin` divides by the block counts it is given; effect: division by zero for 0 | crash | bad input or bad configuration |
| 2 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `ISP_AF_SetWins` does not check the window index; effect: register offsets are read from behind the table | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/isp/drv/src/linux/drv_isp_module.c` | `isp_ioctl` calls `BUG()` for a bad user address; effect: kernel panic | crash | bad input or bad configuration |
| 3 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `HalIsp_ExtWdmaSetBaseAddr` places the V plane at the Y address plus the chroma size; effect: V overwrites part of Y in planar formats | wrong data | bad input or bad configuration |
| 4 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `ISP_AF_SetROIMode` reports `vertical_block_number` 0 and continues; effect: a window count of 0 is programmed | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/isp/hal/infinity6e/src/hal_isp.c` | `HalIsp_ShowInfo` builds the first histogram address from the high register twice; effect: wrong address in the dump | wrong data | debug proc only |
| 6 | open | `chip_common/isp/drv/src/common/drv_isp.c` | `DrvIsp_InOutModeConfig` and `DrvIsp_3A_StatisticConfig` read through the handle or the attribute before their NULL check; effect: the check is useless | crash | dead code |
| 6 | open | `chip_common/isp/hal/infinity6e/src/isp_interrupt_handler.c` | `HalIspClearIntAll` writes the mask registers instead of the clear registers; effect: none today, no caller | wrong data | dead code |

## ispalgo

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_SetNthWin` limits the window counts to at least 1 but divides by the unlimited `u2NumX`/`u2NumY`; effect: division by zero for 0 windows | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AeInit`, `AwbInit`, `AfInit`, `IqInit` and the attribute wrappers of `isp_3a_if.c` use the `CamOsMemCalloc` result without a check; effect: NULL dereference | crash | error path |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_CalRGBIRTargetwithSmooth` divides by a ratio and a target that are 0 for a dark picture; effect: division by zero | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_SetPlainExpTbl` and `pAE_SetPlainShortExpTbl` test "NULL and not empty"; effect: a NULL table is dereferenced by the test itself | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_SetManualExpo` and `AE_ConversionExpoTbl` index `Log2LumxBASE` with the aperture they are given; effect: out-of-bounds read | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_ConversionExpoTbl` reads the custom table before its NULL check and does not limit the number of points; effect: NULL dereference, or points behind the table are overwritten | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autofocus.c` | `AF_Acc_CheckUnstable` divides by the number of windows, and `pAF_SetAccWeight` accepts 0; effect: division by zero | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autofocus.c` | `AF_CalcAccRatio` divides by the motor range, and `pAF_SetMotor` accepts equal limits; effect: division by zero | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_MultiLS_PeakCheck` stores the peaks it finds without a limit; effect: the caller's stack arrays can be overrun | crash | normal use |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_ColorTempToGain` is a pointer the firmware build never sets, but it is called for a manual colour temperature; effect: call through NULL | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/drv/src/camalgo/isp_3a_if.c` | `DrvAlgo_IF_AWB_GetAttr`, `DrvAlgo_IF_AWB_SetAttrEx` and `DrvAlgo_IF_AWB_GetAttrEx` use their allocation without a check; effect: NULL dereference | crash | error path |
| 2 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `pIQ_Cali_LSC_Apply` and `pIQ_Cali_ALSC_Apply` report more than 3 colour temperatures in the header but continue; effect: `flag[3]` on the stack is overrun | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_shadow.c` | `IspRegSetHDR` divides by the exposure ratio shifted right by 10; effect: division by zero for a ratio below 1024 | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_shadow.c` | `IspRegSetSpikeNR` divides by `blend_in0`, by the distance of neighbouring points and by `600 - in4` without checks; effect: division by zero for equal points | crash | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_SetNthWin` rounds the X steps with half of `u2NumY`, and neither scales nor limits the X offset as it does for Y; effect: shifted windows | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_CalApexSVforHDRShort` computes the difference from the manual gain but outputs the gain of the long exposure; effect: the short exposure misses its target | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_StrategyEX_GetCntPcntx10` adds the histogram in 16 bits and divides by the constant 33909; effect: wrong bright and dark percentages | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_FindClosestAV` starts mode 2 with an aperture value instead of a distance; effect: a closer point can be missed | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_CalApexTVforHDRShort` takes the point count from the long table and indexes the short table; effect: wrong limits when the tables differ in length | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_CalApexTVforHDRShort` limits the sensor gain and does not move the rest into the digital gain; effect: the requested exposure is not met | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_GetStrategyBTDT` stores the average times 40 into the "x10" field of the dark tone; effect: the reported value is 4 times too large | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `DoAe` clears `u4DebandFPS` and `bOneShot` right after the flicker detection set them; effect: the deband frame rate is always 0 | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `AE_InitBV` stores APEX values into the plain `u4PrevSensorGain` and `u4PrevSensorUSec`; effect: a wrong previous exposure after start | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_StrategyEX_GetToneY` cuts intermediate values to 16 bits; effect: a wrong target for large values | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_GetStatisticsExt` adds the long exposure to `sTotalCount` again in its HDR pass over the short exposure, without counting; effect: the total average is about twice too high in HDR | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_GetLightAreaHighPrecisionCount` adds long exposure values for points classified on the short exposure; effect: wrong light source averages in HDR | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_GetCTStatistics` starts each row at `y * 128` and ignores `u2SubSampleY`; effect: only the top rows are returned with subsampling | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_CTManualGain` writes 32 bits into the 16-bit `u2Bgain`; effect: the first 2 bytes of `sExtraAttr` are cleared | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_GetParamFromCfg` does not limit the light numbers of the tuning file; effect: the peak search overruns arrays on the stack | crash | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/iq_utility.c` | `InterpU64` subtracts Y values unsigned; effect: garbage when Y falls over the interval | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/drv/src/camalgo/isp_3a_if.c` | `DrvAlgo_IF_AE_GetManualExpo`, `DrvAlgo_IF_AE_GetManualExpoShort` and `DrvAlgo_IF_AE_GetExposureLimit` write the 32-bit aperture fields through a 16-bit pointer; effect: the upper half keeps the caller's bytes | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `pIQ_Cali_LSC_Apply` always copies 32 entries per channel; effect: reads past the heap buffer when the table is shorter | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `pIQ_Cali_SDC_Apply` always reads 256 entries from the caller's buffer; effect: garbage in the SDC table when it holds fewer | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `IQ_API20_WDRCurveAdv_RecoveryToEasyModeCurve` and `IQ_API20_SET_WDR_LOC` index the 16 curves with the user's dark tone strength; effect: reads behind the tables | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `IQ_API20_SET_GAMA_C2A_ISP` subtracts 1 from a blend ratio that is 0 before the first report; effect: a random gamma curve for that frame | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_regset.c` | `IQ_CCM_SaturctionCalc` writes each result back into the matrix it still reads; effect: later rows use changed coefficients | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_regset.c` | `IQ_INTERPA_HSV` of the firmware build swaps only the first byte of the left and right tables in mode 3 and leaves two bytes of the output unset; effect: wrong hue table between two colour temperatures | wrong data | normal use |
| 3 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_shadow.c` | `IspRegSetALSC_MirrorFlip` flips the ALSC tables in place on every register set; effect: a second set without a rebuild flips them back | wrong data | normal use |
| 4 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_Debug_FixISO` passes NULL to `pIQ_GetIsoInd`, which writes through it; effect: NULL dereference as soon as the ISO debug property is set | crash | debug proc only |
| 4 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `IQ_API20_SET_ADJUV` clears the YUV enable of the first ISO entry only; effect: the others keep the value of the tuning file | wrong data | normal use |
| 5 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_CalSortYByPcent` counts one window in full when less was asked for; effect: weights add up to more than the divisor | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_Debug_FixISO` releases the fixed ISO by forcing index 11; effect: the ISO stays fixed | wrong data | debug proc only |
| 5 | open | `chip_common/ispalgo/drv/src/camalgo/isp_3a_if.c` | `DrvAlgo_IF_AWB_SetAttr` reports only the result of the manual gain setter; effect: other failures are lost | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_DoDeBanding` prints the limited gains also as the input gains; effect: misleading message | cosmetic | debug proc only |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_GetExpMode` prints `eExpMode` but returns the user's mode, and `pAE_SetMinGains` labels the minimum "Max"; effect: misleading messages | cosmetic | debug proc only |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autoexposure.c` | `pAE_CalApexSV2` prints without asking the debug level; effect: one line per frame with shutter priority | cosmetic | normal use |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autofocus.c` | `AF_StepSpeedCtrl`, `AF_FSM_Wobbling` and `AF_FSM_Check_AFaccState` have no caller, and `AF_Calc4ptSlope` passes a signed value as unsigned; effect: none today | wrong data | dead code |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | `pAWB_SetPreferBRatio` and `pAWB_GetPreferBRatio` print "Prefer R Ratio Error", `pAWB_GetWeight` prints on every limit, and the debug log shows "Diff_Rgain" twice; effect: misleading messages | cosmetic | error path |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_autowhitebalance.c` | The AWB debug line has "TBg = %hu,05" instead of a width; effect: wrong text | cosmetic | debug proc only |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/drv_cam_iq.c` | `IQ_ApiReset` prints its message without a line end; effect: joined log lines | cosmetic | normal use |
| 6 | open | `chip_common/ispalgo/drv/src/camalgo/iq_utility.c` | `Int2TwoComp` returns 0 for positive input with a small range; effect: none, no caller | wrong data | dead code |
| 6 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_api.c` | `IQ_API20_SET_ALSC` uses 1 for the first nine entries of the X table in mode 15; effect: the row adds up to 102 instead of 104 | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/ispalgo/hal/infinity6e/src/camalgo/iq_regset.c` | `IQ_Set_cfgdata` steps 2 or 4 times too far in its two-dimensional 16-bit and 32-bit cases; effect: none, no caller | wrong data | dead code |

## ispmid

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `chip_common/ispmid/src/linux/libcamera_module.c` | `IOCTL_ISPMID_GET_3A_STATISTIC` writes the statistics with `memcpy` to the address the caller gives; effect: any program that may open the device can overwrite kernel memory | crash | bad input or bad configuration |
| 1 | open | `chip_common/ispmid/src/linux/libcamera_module.c` | `mstar_ispmid_remove` leaves the `isp_fe` and `ispmid_cusapi` misc devices of the probe registered (and other nodes and links); effect: after unload the kernel's list of misc devices points into freed module memory, and loading the module again oopses in `misc_register` | crash | normal use |
| 2 | open | `chip_common/ispmid/src/common/isp_api_iq.c` | `MI_ISP_ALGO_API_CmdLoadBinFile` does not advance after a packet with a wrong magic; effect: endless loop in the kernel for a bad file | hang | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/common/isp_api_iq.c` | `MI_ISP_ALGO_API_CmdLoadBinFile` subtracts the packet length without checking it; effect: walks past the buffer for a too long packet | crash | bad input or bad configuration |
| 2 | fixed | `chip_common/ispmid/src/common/isp_api_iq.c` | `MI_ISP_API_EXCUTE_CMD` fills a 6-entry stack array with the parameter count from the file; effect: stack overflow for more than 6 | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIsp_CheckOpenAttrParamValid` accepts channel 4 while `pChData` has 4 entries; effect: `MhalCameraOpen` stores a pointer behind the table | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraSetAeParam`, `CameraGetAfCurStatus`, `CameraSetAfParam` and the other setters of `libcamera.c` read `pChData[nCh]` and its members before they check the number and the pointer; effect: a crash instead of an error for a closed channel | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIsp_CaptureRawImage`, `CameraIsp_CaptureHdrPipeRawImage` and `CameraIspCheckExtDmaRequestFromTool` never check the channel number, and `CameraIsp_EnableChannel3A`, `CameraIsp_GetStatusCus3A`, `CameraIsp_SensorI2cRead` and `CameraISP_ImageStoreEnable` use it before the check; effect: out-of-bounds read, then a wild pointer | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIspAlgo_LoadIQFile` prints `*pIqBuf` also when the allocation failed; effect: NULL dereference | crash | error path |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraRawFetchTrigger` returns on an error without unlocking the global lock; effect: the next camera call blocks | hang | error path |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | The error path of `MhalCameraOpen` frees the channel data also when the channel was already open; effect: use after free by the running channel | crash | error path |
| 2 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraContextSwitch` does not check the channel number; effect: wild pointer | crash | bad input or bad configuration |
| 2 | open | `chip_common/ispmid/src/linux/libcamera_module.c` | `mstar_ispmid_probe` ignores failures of `kzalloc`, `misc_register`, `alloc_chrdev_region` and `CamDeviceCreate`; effect: NULL or error pointer dereference | crash | error path |
| 3 | open | `chip_common/ispmid/src/common/libcamera.c` | `Camera3DNR_AllocateBuffer` clears only half of the motion and noise buffers it allocates twice as large; effect: old memory content in the first frames | wrong data | normal use |
| 3 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIspAlgo_WDR_ReleaseBuffer` gives the physical address to a function that wants the MIU address; effect: a wrong block is freed when the two differ | wrong data | debug proc only |
| 3 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraGetHistoStats` reads histogram 1 from `pHisto0` plus the size; effect: wrong data for the second histogram | wrong data | normal use |
| 3 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIsp_InitChannelFmt` returns the enum for an 8-bit Bayer format and indexes a table with the unchecked Bayer id; effect: wrong format or an out-of-bounds read | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIspAlgo_3A_IQ_Init` returns without a message or a result when an algorithm cannot start; effect: the channel runs without it | wrong data | error path |
| 3 | open | `chip_common/ispmid/src/linux/libcamera_poll.c` | `IspMid_CusApi_Open` initialises the shared mutex on every open; effect: a mutex in use is reset | hang | bad input or bad configuration |
| 4 | open | `chip_common/ispmid/src/common/isplog.c` | `IspLogPrintTimeStamp` adds the length it wanted to write, not the one it wrote; effect: the time log runs past its buffer | crash | debug proc only |
| 4 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraDebugGetMloadHandle` uses channel 0 without a check; effect: NULL dereference when it is closed | crash | debug proc only |
| 4 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraDebugSetControlFlag`, `CameraDebugAE`, `CameraDebugAWB` and `CameraDebugIQ` do not check the channel, and the last three not a negative command number; effect: writes outside the tables | crash | debug proc only |
| 4 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIspAlgo_DoHdrLinearAeConversion` ignores failed sensor queries; effect: uninitialised gain limits | wrong data | error path |
| 4 | open | `chip_common/ispmid/src/common/libcamera_io.c` | `MS_CAM_IspApiSet` and `MS_CAM_IspApiGet` write through the pointer in the branch that found it NULL (`DeBugLevel_AF`); effect: NULL dereference | crash | debug proc only |
| 4 | fixed | `chip_common/ispmid/src/linux/libcamera_module.c` | `ispmid_fwrite`, `isp_fwrite`, `mload_fwrite`, `vif_fwrite` and `sensorif_fwrite` do not check `vmalloc`, do not end the text and read a word of any length into a short stack array; effect: stack overflow | crash | debug proc only |
| 4 | fixed | `chip_common/ispmid/src/linux/libcamera_module.c` | `ispmid_isproot_store` copies the text into the 128-byte `g_IspRoot` without a limit; effect: overwrites the data behind it | crash | debug proc only |
| 4 | fixed | `chip_common/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` calls `BUG()` for a bad user address; effect: kernel panic | crash | bad input or bad configuration |
| 4 | open | `chip_common/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` uses `pVpeMhalCmdQ` and the current channel's data without a check; effect: NULL dereference when the command queue was not set or the channel is closed | crash | bad input or bad configuration |
| 4 | open | `chip_common/ispmid/src/linux/libcamera_module.c` | `CameraReadIqData` writes the path of up to 128 bytes into a 64-byte buffer; effect: stack overflow for a long `isproot` | crash | bad input or bad configuration |
| 5 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraTimeDiff` uses the previous difference instead of the current time after a counter wrap; effect: wrong timing statistics | wrong data | debug proc only |
| 5 | open | `chip_common/ispmid/src/linux/libcamera_module.c` | `ispmid_ioctl` leaves `eYuvOrder` and `eIspDataPrecision` unset in the raw fetch and raw store requests; effect: random value | wrong data | normal use |
| 5 | open | `chip_common/ispmid/src/linux/libcamera_poll.c` | `IspmidCusApiGet` always returns 0; effect: the caller never sees a failure | wrong data | error path |
| 6 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraIsp_GetStatusCus3A` writes through `pEn` also when it is NULL; effect: none today, all callers give one | crash | dead code |
| 6 | open | `chip_common/ispmid/src/common/libcamera.c` | `CameraCmdqPollWait` prints "CameraCmdqRegW error"; effect: misleading message | cosmetic | error path |
| 6 | open | `chip_common/ispmid/src/common/libcamera.c` | Messages of the camera layer: `KERN_ERR` inside a debug message, the crop message with 4 of its 6 arguments, "[C1]nMetaInfo", and the digital gain message without its first value; effect: wrong text | cosmetic | debug proc only |
| 6 | open | `chip_common/ispmid/src/common/mhal_vpe_isp.c` | `MHalVpeIspAssignMetadataBuffer` tests the address of an array inside the structure for NULL; effect: the check does nothing | cosmetic | dead code |

## ldc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/ldc/drv/src/drv_ldc.c` | `DRV_LDC_DevIsrFunc` indexes `pstInsts` with the instance number from the hardware register; effect: a wild pointer for an unexpected number | crash | error path |
| 2 | open | `chip_common/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_Init_KernelModule` only prints when the class is an error pointer and then uses it; effect: wild pointer | crash | error path |
| 3 | open | `chip_common/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_Init_ClockSetting` passes the preset clock index as a rate; effect: the clock is not set | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_Trigger` goes on after the command queue stayed full until the time-out; effect: commands are lost or overwrite others | wrong data | error path |
| 4 | open | `chip_common/ldc/drv/src/linux/drv_ldc_sysfs.c` | `check_inst_table_info_show` and `check_inst_statistic_show` use the instance number and pointer unchecked, as do the parsers of the LDC sysfs files; effect: out-of-bounds or NULL dereference | crash | debug proc only |
| 4 | open | `chip_common/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_GetDevConfig` reads the counters of an instance that may not exist; effect: NULL dereference | crash | bad input or bad configuration |
| 4 | open | `chip_common/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_DestroyDevice` frees the device while the sysfs files still point at it; effect: use after free when they are read | crash | debug proc only |
| 4 | open | `chip_common/ldc/hal/infinity6e/src/hal_ldc.c` | `HAL_LDC_SetClockRate` keeps the clock gate bit for a new rate; effect: the clock stays off after it was switched off | wrong data | debug proc only |
| 5 | open | `chip_common/ldc/drv/src/linux/drv_ldc_module.c` | `DRV_LDC_DeInit_KernelModule` does not clear `devicenode`; effect: the device and its files are not created a second time | wrong data | normal use |
| 5 | open | `chip_common/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_SetFrmAttr`, `MHAL_LDC_SetBlkAttr`, `MHAL_LDC_SetWDmaAttr` and `MHAL_LDC_Trigger` print "Fail" and return 0; effect: the caller does not see the failure | wrong data | error path |
| 5 | open | `chip_common/ldc/drv/src/mhal_ldc.c` | `MHAL_LDC_CreateInstance` frees an instance it could not register without destroying its mutex; effect: none seen | cosmetic | error path |
| 6 | open | `chip_common/ldc/drv/src/drv_ldc.c` | `_DRV_LDC_InstRelease` prints "NULL Pointer" and then uses it; effect: none, no caller | crash | dead code |
| 6 | open | `chip_common/ldc/hal/infinity6e/src/hal_ldc.c` | `HAL_LDC_DumpSram` leaves the SRAM access bit set; effect: later register writes keep it | wrong data | debug proc only |

## mipitx

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/mipitx/drv/src/drv_mipitx_csi_ctx.c` | `DrvMipiTxCsiCtxInit` sets its flag before the allocations and leaves a freed pointer; effect: later calls succeed and use it | crash | error path |
| 3 | open | `chip_common/mipitx/drv/src/drv_mipitx_csi.c` | `_DrvMipiTxCsiIfTransParamToMhal` never copies `eCh4`; effect: the getter returns a stale swap | wrong data | normal use |
| 3 | open | `chip_common/mipitx/hal/infinity6e/src/hal_mipitx_csi.c` | `_HalMipiTxCsiSetOutputCfg` and `HalMipiTxCsiHwSetProcess` know the size of YUV422 and RAW8 only; effect: a size of 0 is programmed for other formats | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/mipitx/drv/src/drv_mipitx_csi_ctx.c` | `DrvMipiTxCsiCtxAllocate` says "CtxConfig is Empty" when the context is in use, and `HalMipiTxCsiSetClk` prints without a debug level; effect: misleading messages | cosmetic | normal use |
| 6 | open | `chip_common/mipitx/hal/infinity6e/src/hal_mipitx_csi.c` | The MIPI TX set-process path writes the enable register twice; effect: none seen | cosmetic | normal use |
| 6 | open | `chip_common/mipitx/hal/infinity6e/src/hal_mipitx_csi_irq.c` | `HalMipiTxCsiIrqGetMask` returns the mask without the asked interrupt; effect: none while there is one source | wrong data | normal use |

## mload

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 1 | open | `chip_common/mload/drv/src/common/mload_common.c` | `MloadSetMemAllocator` keeps the first caller's pointers until `mhal.ko` itself is unloaded and refuses every later caller; effect: after the module that opened the camera first (`mi_vpe`) is unloaded or replaced, `_MloadAllocMemAllocator` calls into freed module memory | crash | normal use |
| 2 | open | `chip_common/mload/drv/src/common/drv_mload.c` | `DrvIsp_MLoadChangeCmdQ`, `DrvIsp_MLoadApply`, `DrvScl_MLoadApply` and the table setters lock through the handle before they test it for NULL; effect: NULL dereference | crash | bad input or bad configuration |
| 2 | open | `chip_common/mload/drv/src/common/drv_mload.c` | `_DrvIsp_MLoadFreeCfg` accepts negative indexes; effect: a wild pointer is used, the callers in the tree check first | crash | bad input or bad configuration |
| 4 | open | `chip_common/mload/drv/src/common/drv_mload.c` | `_DrvIsp_MLoadNewCfg` does not lower the allocated count when it drops an entry without a buffer; effect: wrong statistics | wrong data | error path |
| 6 | open | `chip_common/mload/hal/infinity6e/src/hal_mload.c` | `ISP_MLoadApply` starts behind the two ALSC tables; effect: tables set for them are not loaded and stay marked | wrong data | dead code |
| 4 | fixed | `chip_common/mload/drv/src/linux/mload_module.c` | `mload_combie_call_show` prints up to 60 entries of 15 numbers with `sprintf`; effect: more than the 4096 bytes of the sysfs buffer when most entries are full | crash | debug proc only |

## panel

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | fixed | `chip_common/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxInit` leaves `gbPnlCtxInit` set when an allocation fails; effect: later calls succeed and `DrvPnlCtxAllocate` clears NULL | crash | error path |
| 2 | fixed | `chip_common/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxInit` releases NULL instead of the two buffers it already has when the third allocation fails; effect: both buffers are lost | leak | error path |
| 2 | open | `chip_common/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxAllocate` and `DrvPnlCtxGet` read `*pCtx` for a NULL configuration without setting it; effect: success with the caller's old pointer | crash | bad input or bad configuration |
| 3 | open | `chip_common/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransUnifiedParamToMhal` writes the lane numbers over `u8PolCh0..4` and never fills `u8SwapCh0..4`; effect: the getter returns a wrong polarity and no lane swap | wrong data | normal use |
| 3 | open | `chip_common/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransDrvCurrentConfigToHal` and `...ToMhal` copy in the opposite direction; effect: the caller's current is overwritten and 0 goes to the hardware | wrong data | normal use |
| 3 | open | `chip_common/panel/drv/pnl/src/drv_pnl_if.c` | `_DrvPnlIfTransParamToMhal` never copies `eCh4`; effect: the getter returns a stale swap for lane 4 | wrong data | normal use |
| 4 | open | `chip_common/panel/drv/pnl/src/linux/pnl_sysfs.c` | `_PnlClkStore` lets `_kstrtol` write a long into a one-byte variable; effect: overwrites the stack next to it | crash | debug proc only |
| 6 | open | `chip_common/panel/drv/pnl/src/drv_pnl_ctx.c` | `DrvPnlCtxFree` clears `pstHalUnfdCtx` with the size of another structure; effect: part of it stays, the next allocation clears it | cosmetic | normal use |
| 6 | open | `chip_common/panel/hal/infinity6e/src/hal_pnl_if.c` | `_HalPnlIfSetClkSetConfig` reads the clock enable, rate and count through overlapping offsets of a structure with zero-length arrays; effect: none, the clock count is 0 | wrong data | dead code |

## rgn

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/rgn/hal/infinity6e/src/hal_cover.c` | The cover functions test the window number only for equality with the count; effect: out-of-bounds access for a larger number | crash | bad input or bad configuration |
| 2 | open | `chip_common/rgn/hal/infinity6e/src/hal_rgn_common.c` | `HalRgnWrite2Byte` and `HalRgnWrite2ByteMsk` only print "Cnt overflow" when the command buffer is full; effect: later writes go behind the allocated buffer | crash | normal use |
| 3 | open | `chip_common/rgn/hal/infinity6e/src/hal_gop.c` | `HalGopSetAlphaPointVal` returns the constant alpha for ARGB1555 alpha 0; effect: the two shadows overwrite each other | wrong data | normal use |
| 5 | open | `chip_common/rgn/drv/src/drv_osd.c` | `DrvOsdSetEnable` returns TRUE for an unknown OSD; effect: the caller does not see the failure | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/rgn/drv/src/linux/rgn_proc.c` | `RgnSysfsInit` removes "dbglvl" where it created "dbglv" and never the directory; effect: stale proc entries | leak | error path |
| 5 | open | `chip_common/rgn/drv/src/linux/rgn_proc.c` | `rgn_dbglv_store` does not end the copied text; effect: stack bytes can be read as digits | wrong data | debug proc only |
| 5 | open | `chip_common/rgn/drv/src/mhal_rgn.c` | `MHAL_RGN_SetGopBindOsd` returns 0xFF on failure, the others -1; effect: a test for -1 misses it | wrong data | error path |

## sensorif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 4 | fixed | `chip_common/sensorif/drv/src/linux/sensorif_module.c` | `mstar_sensorif_probe` clears its private data without checking the allocation | crash | allocation failure |
| 2 | open | `chip_common/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorSetSkipFrame` divides by the frame rate; effect: division by zero for 0 fps | crash | bad input or bad configuration |
| 2 | open | `chip_common/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorGetPlaneInfo` does not check the plane number; effect: wild pointer from behind the handle table | crash | bad input or bad configuration |
| 2 | open | `chip_common/sensorif/drv/src/linux/sensorif_module.c` | `mstar_sensorif_probe` creates files on a NULL device when the character device number cannot be allocated; effect: NULL dereference | crash | error path |
| 3 | open | `chip_common/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_GetOrien` ignores a failed query; effect: success with an uninitialised orientation | wrong data | error path |
| 3 | open | `chip_common/sensorif/drv/src/common/drv_sensor_if.c` | The sensor functions called with a device number (`DrvSensorSetGain`, `DrvSensorSetUs`, `DrvSensorAeNotify` and others) ignore a failed `DrvVif_GetDev2SNRPadID`; effect: pad and plane are uninitialised | crash | bad input or bad configuration |
| 3 | open | `chip_common/sensorif/drv/src/linux/i2c_hacking.c` | `WriteRegisterPair`, `ReadRegisterPair`, `WriteRegisterBurst` and `ReadRegisterBurst` never return the I2C adapter; effect: one reference lost per access | leak | normal use |
| 5 | open | `chip_common/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_GetEarlyInitSnrInfo` compares the 0/1 answer with -1; effect: early init is always reported | wrong data | normal use |
| 5 | open | `chip_common/sensorif/drv/src/common/drv_sensor_if.c` | `DrvSensorGetID` reads its table before the range check; effect: out-of-bounds read | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/sensorif/drv/mhal_src/mhal_sensorif.c` | `MHal_SNR_GetFPS_x1000` returns the same value as `MHal_SNR_GetFPS`; effect: the value depends on the sensor driver | wrong data | normal use |
| 6 | open | `chip_common/sensorif/drv/src/common/sensorif_ut.c` | `DrvSensorIfUt` prints the frame rate message of "enable" without its argument, `DrvVifUt` the "devcfg" message with one missing; effect: wrong text | cosmetic | debug proc only |
| 6 | open | `chip_common/sensorif/drv/src/common/sensorif_ut.c` | `DrvSensorIfUt` prints two values and gives one for `enable`; effect: wrong number in the log | wrong data | debug proc only |
| 4 | fixed | `chip_common/sensorif/drv/src/linux/i2c_hacking.c` | `WriteRegisterBurst` and `ReadRegisterBurst` check only the upper limit of the signed length; effect: a sensor driver that gives a negative one overflows the stack | crash | bad input or bad configuration |
| 5 | open | `chip_common/sensorif/drv/src/linux/i2c_hacking.c` | `ReadRegisterBurst` reads nothing for a format other than A8D8, but returns success; effect: the caller gets zeros | wrong data | bad input or bad configuration |

## venc

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 5 | open | `chip_common/venc/drv/common/linux/drv_venc_module.c` | a failed probe disables its clocks but does not give them back | leak | allocation failure |
| 2 | open | `chip_common/venc/drv/common/linux/drv_venc_module.c` | `venc_dev_init` uses `venc_dev` after it was tested for NULL without leaving; effect: NULL dereference after a failed probe | crash | error path |
| 2 | open | `chip_common/venc/drv/jpe/common/linux/drv_jpe_proc.c` | `JpeProcInit` uses its list entry without checking the allocation; effect: NULL dereference | crash | error path |
| 2 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeOneFrame`, `MHAL_JPE_EncodeFrameDone` and `MHAL_JPE_CheckInstanceStatus` use the context or its device without or before the NULL check; effect: NULL dereference | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_CalcRefType` and the reference setup divide by `refLongtermPeriod` and `intraPeriod` without a check; effect: division by zero for a wrapped setting | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_SetDevConfig` reads `pstParam` in its pre-reset case without a check; effect: NULL dereference | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/drv/sstar_v2/linux/ramlog_host.c` | `RamlogHandler` prints that its allocation failed and copies into NULL; effect: NULL dereference | crash | error path |
| 2 | open | `chip_common/venc/drv/sstar_v2/misc/mhal_venc_debug.c` | `WriteRegVCE` waits without a limit while the register reads all ones; effect: endless loop | hang | error path |
| 2 | open | `chip_common/venc/drv/sstar_v2/vdi/vdi.c` | `codec3_wait_bus_busy`, `codec3_wait_vcpu_bus_busy` and `codec3_wait_interrupt` ignore their time-out; effect: endless loop when the encoder does not answer | hang | error path |
| 2 | open | `chip_common/venc/drv/sstar_v2/vdi/vdi.c` | The functions of `vdi.c` and `product.c` index their tables with the core and product number unchecked; effect: out-of-bounds access for an unknown product | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/drv/sstar_v2/vpuapi/vpuapifunc.c` | `GetTimestamp` reads the frame rate through a pointer that is always NULL; effect: crash when `enablePTS` is set | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuEncParaChange` returns without unlocking the core on a time-out; effect: the next call blocks | hang | error path |
| 2 | open | `chip_common/venc/hal/i6e/jpe/sstar_v2/src/hal_jpe_ios.c` | `_AddOutBuff` reads the base address through the NULL pointer it reports; effect: NULL dereference | crash | bad input or bad configuration |
| 2 | open | `chip_common/venc/hal/i6e/jpe/sstar_v2/src/hal_jpe_marker.c` | `drv_jpegenc_marker_baseline_add_com` and the other marker functions do not check `drv_jpegenc_marker_alloc`; effect: NULL dereference when the header buffer is full | crash | error path |
| 3 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeOneFrame` waits for the command queue with an unsigned counter it tests for less than zero; effect: a time-out is missed and commands go into a full queue | wrong data | error path |
| 3 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_BarrierOneFrame` writes the results of comparisons into the address registers; effect: wrong addresses in the dummy frame | wrong data | normal use |
| 3 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_EncodeFrameDone` takes `done_inst & 0xF` as the instance number; effect: a wrong instance is served when more than one bit is set | wrong data | normal use |
| 3 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `g_u8ErrFlag`, set by the hardware reset, is never cleared; effect: every later reset counts as a repeated one | wrong data | error path |
| 3 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_DestoryInstance` uses the handle before its NULL check and counts instances without a lock; effect: crash for a NULL handle, wrong count when two run together | crash | bad input or bad configuration |
| 3 | open | `chip_common/venc/drv/sstar_v2/vdi/vdi.c` | `codec3_allocate_common_memory` does not free the "venc_dev" buffer on failure; effect: memory leak | leak | error path |
| 3 | open | `chip_common/venc/hal/i6e/jpe/sstar_v2/src/hal_jpe_ops.c` | `_JpeSetInBuf` halves the pitch a second time for YUYV input through EMI; effect: wrong pitch | wrong data | bad input or bad configuration |
| 4 | open | `chip_common/venc/drv/common/linux/drv_venc_module.c` | `venc_remove` and `jpe_remove` read the device number from the device they just destroyed; effect: use after free | crash | normal use |
| 4 | open | `chip_common/venc/drv/common/linux/drv_venc_sys.c` | `venc_sys_clock_get` skips the step of its loop when a rate is 1 or less, and reads the device before its NULL check; effect: endless loop with the semaphore held | hang | debug proc only |
| 4 | open | `chip_common/venc/drv/common/linux/drv_venc_sys.c` | `ven_log_filter_set` and `venc_param_set` read a word of any length into a stack array; effect: stack overflow | crash | debug proc only |
| 4 | open | `chip_common/venc/drv/common/linux/drv_venc_sys.c` | `venc_param_set` indexes the contexts with the user's number, and "mblv" compares one field and writes another for H.264; effect: out-of-bounds read, setting without effect | crash | debug proc only |
| 4 | open | `chip_common/venc/drv/jpe/common/linux/drv_jpe_sys.c` | `jpe_clock_get` reads the device and the clock before their NULL checks; effect: NULL dereference | crash | debug proc only |
| 4 | open | `chip_common/venc/drv/jpe/common/linux/drv_jpe_sys.c` | `jpe_rc_attr_set` indexes the contexts with the user's number and returns with the context locked when the mode is not CBR; effect: out-of-bounds read, the channel blocks | hang | debug proc only |
| 4 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeOneFrame` prints that a pitch or height is not aligned to 16 and uses it; effect: wrong picture | wrong data | bad input or bad configuration |
| 4 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_EncodeOneFrame` reads `pCtx` in its first debug message before the check; effect: NULL dereference at debug level | crash | debug proc only |
| 4 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` returns 0 when no codec instance is free; effect: the caller uses an unset handle | crash | bad input or bad configuration |
| 5 | open | `chip_common/venc/drv/common/linux/drv_venc_module.c` | `venc_probe` returns the result of `cdev_add` when a later step fails; effect: a failed probe reports success | wrong data | error path |
| 5 | open | `chip_common/venc/drv/common/linux/drv_venc_sys.c` | `venc_sys_clock_set` limits every clock to the maximum of the main one; effect: wrong limit for the second clock | wrong data | debug proc only |
| 5 | open | `chip_common/venc/drv/jpe/common/linux/drv_jpe_module.c` | `jpe_probe` returns 0 when a step after `cdev_add` fails; effect: a failed probe reports success | wrong data | error path |
| 5 | open | `chip_common/venc/drv/jpe/common/linux/drv_jpe_proc.c` | `JpeProcShowCtxInfo` does not reset its counters between contexts and shows the minimum and maximum quality exchanged; effect: wrong values | wrong data | debug proc only |
| 5 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | `MHAL_JPE_EncodeAddOutBuff` returns the NULL pointer error for a rejected buffer; effect: misleading code | wrong data | error path |
| 5 | open | `chip_common/venc/drv/jpe/sstar_v2/mhal_jpe.c` | Setting user data does not mark the JPEG header for a new encoding; effect: the data appears only after another header change | wrong data | normal use |
| 5 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_CreateInstance` does not release the codec instance when a later step fails; effect: the instance is lost | leak | error path |
| 5 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_GetDevConfig` prints that the clock is not supported and returns 0; effect: the caller does not see it | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | `MHAL_VENC_Wrapper_SetParam` reports some rejected values only in the log; effect: the caller gets success | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/venc/drv/sstar_v2/vpuapi/wave/wave5.c` | `Wave5VpuDecGetResult` does not multiply the fallback cycle count; effect: none, decoding is not used | wrong data | dead code |
| 6 | open | `chip_common/venc/drv/jpe/sstar_v2/drv_jpe_dev.c` | `JpeDevLockAndFire` calls through the operations before their NULL check; effect: none today | crash | dead code |
| 6 | open | `chip_common/venc/drv/sstar_v2/vpuapi/product.c` | Many messages of the encoder driver lack arguments or have them in the wrong order (`MHAL_VENC_Wrapper_EncodeFrameDone`, `MHAL_VENC_Wrapper_EncodeOneFrame`, `MHAL_VENC_Wrapper_CreateInstance`, `venc_dev_preset`, the `ProductVpu*` and `Wave5*` functions); effect: wrong text | cosmetic | error path |
| 6 | open | `chip_common/venc/hal/i6e/common/hal_math.c` | `fExp` warns about a zero divisor and divides by it; effect: none seen for its input range | crash | error path |
| 6 | open | `chip_common/venc/hal/i6e/jpe/sstar_v2/src/hal_jpe_ops.c` | The allocation messages of `JpeOpsAcquire`, `JpeIosAcquire` and `JpeCtxAcquire` have "%s" without an argument; effect: a wild string pointer on the error path | crash | error path |
| 6 | open | `chip_common/venc/hal/i6e/jpe/sstar_v2/src/hal_jpe_ops.c` | The default message of `_GetConf` has no argument for the type; effect: wrong number in the log | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/venc/drv/sstar_v2/drv_venc_wrapper.c` | The crop message of `MHAL_VENC_Wrapper_SetParam` has six numbers and four arguments; effect: wrong numbers in the log | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/venc/drv/sstar_v2/misc/mhal_venc_debug.c` | `wave5xx_bpu_status` does not give the index to its stack message; effect: wrong numbers in the log | wrong data | debug proc only |

## vif

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 2 | open | `chip_common/vif/drv/src/drv_vif.c` | `DrvVif_DevEnable` and `DrvVif_DevSetConfig` use the device number without a range check; effect: out-of-bounds read and write in the driver context | crash | bad input or bad configuration |
| 2 | open | `chip_common/vif/drv/src/linux/vif_sys_linux.c` | `DrvVif_Init_Common` ignores failures of `ioremap`, `request_irq`, `misc_register` and the device number, then creates files on the missing device; effect: a dead driver or a NULL dereference | crash | error path |
| 2 | open | `chip_common/vif/hal/infinity6e/src/hal_isp_vif.c` | `HalVifIsp_Init` and `BufPtrInit` use their allocation without a check; effect: NULL dereference | crash | error path |
| 3 | open | `chip_common/vif/drv/src/common/drv_vif_frame_handler.c` | `FillFieldID` asks for the BT.656 field of `idx / 3`, which is the port, not the channel; effect: the field of another channel is used | wrong data | normal use |
| 3 | open | `chip_common/vif/hal/infinity6e/src/hal_vif.c` | `HalVif_FrameMask` has no case for a quarter of the frame rate; effect: it runs at the full rate | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/vif/hal/infinity6e/src/hal_vif.c` | `HalVif_FrameMask` always writes the register of the even channel, `HalVif_GetVifInfo` always reads the odd one; effect: wrong channel in frame-sync mode | wrong data | normal use |
| 3 | open | `chip_common/vif/hal/infinity6e/src/hal_vif.c` | `HalVif_SensorHsyncPolarity` writes the vertical field for odd channels; effect: wrong polarity | wrong data | bad input or bad configuration |
| 3 | open | `chip_common/vif/hal/infinity6e/src/hal_vif.c` | `HalVif_ParallelPclkSrc` rejects sensor group 2; effect: no parallel clock source for the third pad | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/vif/drv/src/common/drv_vif_isr.c` | `DrvVif_ISR` computes the time in 32 bits; effect: wraps every 4.29 seconds and shows a wrong interval | wrong data | debug proc only |
| 5 | open | `chip_common/vif/drv/src/drv_vif.c` | `GetTimerCnt64` is one tick short after a wrap; effect: time stamps lose one tick | wrong data | normal use |
| 5 | open | `chip_common/vif/drv/src/linux/vif_sys_linux.c` | `vif_ioctl` returns 0 for unknown commands; effect: the caller thinks they work | wrong data | bad input or bad configuration |
| 6 | open | `chip_common/vif/drv/src/common/drv_isp_dma_vif.c` | `DrvVifIsp_PreviewRAWStoreMode` ignores the precision, and `_DrvVif_BppBayerIDtoFormat` the Bayer order; effect: none, no caller | wrong data | dead code |
| 6 | open | `chip_common/vif/drv/src/drv_vif.c` | `DrvVif_QueueFrameBuffer` enables the ring and then tests whether it is enabled; effect: the check does nothing | cosmetic | normal use |
| 6 | open | `chip_common/vif/drv/src/linux/drv_vif_mem_alloc.c` | `_DrvVifSysMfree` gives the physical address to a function that wants the virtual one; effect: only the test commands use it | crash | dead code |
| 6 | open | `chip_common/vif/hal/infinity6e/src/hal_vif.c` | `HalVif_IspClkCtrl` prints an integer with "%s"; effect: wild string pointer, no caller | crash | dead code |

## vpe

| Sev | Status | Location | Problem | Effect | Reached by |
|---|---|---|---|---|---|
| 6 | fixed | `chip_common/vpe/drv/scl/src/linux/drv_scl_module.c` | `_DrvSclVpeModuleDeInit` drops the device tree node without `of_node_put` | leak | module unload |
| 2 | open | `chip_common/vpe/drv/scl/src/drv_scl_ctx.c` | `DrvSclCtxAllocate` and `HalSclQuery` index with the instance or queue id unchecked; effect: out-of-bounds access | crash | bad input or bad configuration |
| 2 | open | `chip_common/vpe/drv/scl/src/drv_scl_ctx.c` | `DrvSclCtxInit` leaves `m_bCtxInit` set when an allocation fails; effect: later calls succeed and use NULL | crash | error path |
| 2 | open | `chip_common/vpe/drv/scl/src/drv_scl_irq.c` | `_DrvSclIrqTimeStampCreateEntry` uses its allocation without a check; effect: NULL dereference in the interrupt | crash | error path |
| 2 | open | `chip_common/vpe/hal/infinity6e/scl/src/hal_utility.c` | `HalUtilityW2BYTEMSKDirectCmdqWrite` retries for ever while the command queue is full; effect: endless loop | hang | error path |
| 3 | open | `chip_common/vpe/drv/scl/src/drv_scl.c` | `DrvSclIfProcess` returns TRUE when the buffer setup failed, `DrvSclIfPreCropConfig` always; effect: the caller does not see the failure | wrong data | error path |
| 3 | open | `chip_common/vpe/drv/scl/src/drv_scl.c` | `DrvSclIfRotationConfig` passes a partly uninitialised configuration; effect: random fields go to the hardware layer | wrong data | normal use |
| 4 | open | `chip_common/vpe/drv/scl/src/drv_scl_debug.c` | `_DrvSclDebugProcShowInst` gives `snprintf` a constant size for the rest of the buffer; effect: can write past the page | crash | debug proc only |
| 4 | open | `chip_common/vpe/drv/scl/src/drv_scl_debug.c` | `DrvSclDebugSetPatgen` uses the instance chosen by the user without a range check; effect: wild pointer | crash | debug proc only |
| 4 | open | `chip_common/vpe/drv/scl/src/linux/drv_scl_os.c` | `_DrvSclOsSplit` does not limit the number of words; effect: a long line overruns the pointer array on the caller's stack | crash | debug proc only |
| 4 | open | `chip_common/vpe/drv/scl/src/linux/drv_scl_os.c` | `DrvSclOsSplitString` cuts the last character of the last word also when that word is empty; effect: writes one byte in front of it | crash | debug proc only |
| 4 | open | `chip_common/vpe/drv/scl/src/linux/scl_sysfs.c` | `check_reg_store` and `check_hvsp_store` use the parsed words without checking how many there are; effect: NULL dereference on a short line | crash | debug proc only |
| 5 | open | `chip_common/vpe/drv/MI_HAL/src/mhal_vpe.c` | `MHalVpeSclGetIrqNum` returns TRUE for a NULL result pointer; effect: the caller does not see the error | wrong data | bad input or bad configuration |
| 5 | open | `chip_common/vpe/drv/scl/src/drv_scl_irq.c` | `DrvSclIrqGetActiveBuf` always returns FALSE; effect: the caller ignores valid addresses | wrong data | normal use |
| 5 | open | `chip_common/vpe/drv/scl/src/linux/drv_scl_module.c` | `DrvSclModuleRemove` keeps the pointer to the device it unregistered; effect: a second probe creates no device, a second remove uses a freed one | crash | normal use |
| 6 | open | `chip_common/vpe/drv/scl/src/linux/drv_scl_os.c` | `DrvSclOsObtainMutex` returns FALSE after waiting for ever, `DrvSclOsCreateMutex` and `DrvSclOsTsemInit` return a valid looking id when all are used and never store the name; effect: none today | wrong data | dead code |
| 6 | open | `chip_common/vpe/hal/infinity6e/scl/src/hal_scl_if.c` | "vpeisp" in `DrvSclDebugSetMsgDbgLevel` does nothing; effect: the level cannot be set | cosmetic | debug proc only |
| 6 | open | `chip_common/vpe/hal/infinity6e/scl/src/hal_utility.c` | `HalUtilityW4BYTEDirect` updates the shadow twice, and `HalUtilityAddPollCmd` ignores its register and mask; effect: none seen | cosmetic | normal use |
