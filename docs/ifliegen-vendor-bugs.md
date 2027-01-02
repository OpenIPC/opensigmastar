# Ifliegen: SigmaStar bugs found

Bugs found in SigmaStar's Ifliegen modules and libraries (SDK ILSSV01C12) while
rebuilding them from the binaries. All of them are fixed in this repository; what
is left as it was is at the end. The interface to applications is unchanged,
except that wrong values are refused.

The fixes were tested in QEMU, in instruction emulators, with the static checks of
the compiler and by reading the code. The modules and libraries with the fixes
run on an SSC385 camera, see [ifliegen.md](ifliegen.md). Most of the error paths
need failing hardware or no memory, and have not run there.

Libraries that Ifliegen shares with Infinity6c have their list in
[infinity6c-library-bugs.md](infinity6c-library-bugs.md).

## Common layer (`mi_common`)

### Fix the vendor's mistakes

- An open /dev/mi_* did not hold the module that serves it, so rmmod right
  after killing a streaming process could remove code still in use. Open
  now takes a reference on the module that owns the ioctl table, release
  drops it last. It works for SigmaStar's own modules too.
- An ioctl whose header cannot be read, or without the argument its table
  entry asks for, is refused; a buffer that is only returned is cleared
  first, and a failed copy back is reported.
- Subtracting a region kept the left edge of the previous rectangle, and a
  copy that ran out of memory left a freed list behind.
- The JSON settings are no longer reachable after they are freed, strings
  are limited to the caller's buffer, a file that cannot be opened is not
  read, and paths up to 127 characters work as the module parameter allows.
- The per-process record stays alive while a thread uses it, and locks,
  conditions and minor numbers are given back on failure and unload.

Tested on an SSC385 camera with SigmaStar's other modules: recording,
killing the recorder, unloading while it runs, reloading.

## System and memory (`mi_sys`)

### Check sizes, addresses and mappings of buffers

The buffer code trusts sizes, physical addresses, module, channel and plane
numbers from applications. Wrong values stop the kernel or give a buffer
that is too small; they are refused with an error now. Also fix the
mappings of buffers with several planes and of custom heaps, and the
protection range that grows downwards.

### Cmdq: release mutexes and slots on errors

Error returns of the command queue left mutexes locked and memory script
slots taken, and a memory script could never be emptied or given back. The
queue is stopped and its interrupt freed before its buffer is released.
Masked 32 bit writes without a queue went to the wrong address. The
bridge id search looked behind the last engine, the statistics of only one
engine were cleared, and RejectCmdq got the pass instead of the module. A
frame without a time stamp after two equal ones got a time more than an
hour ahead; it gets the current time now.

### Let a stream without frames be undone

Undoing a realtime binding waits for the last frame of the source without a
limit. When the sensor is already stopped, for example after SIGKILL of the
recording process, the VIF task never ends: the process hangs in
MI_SYS_IMPL_FlushRealTimeOutputBuf and its modules stay in use. Drop such a
task when it is older than 3 s and no binding of its output is valid any
more. A pass with a command queue that does not finish is reset after 5 s.

When a device is still registered at unload, its threads are ended before
the module goes away, and the wait notices a device that leaves late.

### Undo failed tasks completely

A direct task whose buffer reference could not be created kept its
allocation and its list entry, and an output task of a pass with several
inputs read the first input buffer even when that port had none, which stops
the kernel. A sync that runs into its timeout says so.

### Accept only handles of /dev/mi_poll for polling

The poll call used the private data of whatever file descriptor the
application passed. It now looks the file up in the list of files that our
own open call registered. An open file also holds the module, and the wait
queue is added before the spin lock is taken, because that may allocate
memory.

### Lock the timer list against its own removal

A timer could be registered in the list while the last user was freeing it.
Also use the error codes of the module.

### Check ioctl data and undo failed binds

The ioctl layer no longer returns old stack contents or kernel addresses and
terminates the heap names it gets from an application. A frame size larger
than the buffer, a frame rate of 0, an empty length and channel numbers out
of range are refused.

A refused bind leaves both ports as they were, a failed device or channel
setup gives everything back, a duplicated buffer handle is counted before it
can be released and does not share the user picture thread, and the memory
protection file no longer releases a moved pointer.

### Print buffer handles in messages

The handle has 64 bits, so the messages showed the word before it.

### A memory area that is not set has a 64-bit size

The range check compared with the 32-bit value, took the unset areas for real
ones and never ended.

### Do not free a command buffer that is being printed

### Hold a lock while mi_debug's proc callbacks run

rmmod mi_debug could free their code between the check of the pointer and
the call. It now takes the lock to clear the pointers.

### Set the device before its proc file is made

With `mi_debug` loaded, a read in the moment a device opened used a pointer
that was not set yet.

## Sensor (`mi_sensor`)

### Check pad, plane and group numbers before using them

The driver keeps four sensor pads, but the chip has three: pad 3 was used as
an index into the use counters, the sync polarity, the VIF group map and the
parallel data shift, all with three entries. The plane of a VIF channel
without a sensor plane is 0xff and was used as an index as well. Several
functions checked the pad after they had used it, or not at all, and the
padmux list of a sensor description could name more groups than it holds.

SetPlaneMode kept the new mode when it failed; it keeps the old one now.
TryShutter and TryGain give back the value they were asked for when the
channel has no sensor, not an error code that reads as a huge value.
GetHdrCap, GetShutterGainShare, I2cRead and I2cWrite used the handle of a
sensor that may not be there, and the I2C ones reported success when the
transfer failed. The use counter no longer wraps when a pad is switched off
that is not on.

### Power the sensor down again when its start fails

When the init of the sensor failed, the planes that were already powered
stayed on, with nobody left to switch them off. A frame rate change that
failed left the "change in progress" mark on all sensors of a synchronised
group, so every later change was ignored.

### Report the right pad, plane and resolution values

GetPadInfo filled in the MIPI lane number and data format for parallel
sensors and left them unset for MIPI ones. It returned stack contents in the
fields it did not set, read an HDR mode from the settings of buses that have
none, and gave the end mark of the list for a sensor without HDR, where the
header has E_MI_SNR_HDR_TYPE_OFF. The names of a plane and of a resolution
could be copied without an end mark. The information file limited the early
init values before it had read them and printed a frame rate that was never
read when a pad had no sensor.

### Fix the driver's helpers and give the registers back

- The sensor registers were mapped again at every start and never unmapped.
- The sensorif device was announced before the driver was ready, and text
  written to it was read past its end.
- When the worker thread could not be created, its error value was used as a
  thread; work left in the queue at unload was lost memory.
- A burst read of 16 bit registers reported success without reading.
- The integer square root started from a wrong bit for values over 32 bits.
- Test commands with missing numbers used uninitialised values.

### Fix the MIPI receiver driver

- Frames of virtual channel 2 were counted for channel 3.
- The user defined data type of pad 2 was set in the wrong receiver.
- The clocks were freed while the interrupts could still come, and an
  interrupt that was not granted was freed at unload.
- A lane count that does not fit the tables, from the device tree or from the
  sensor description file, wrote behind them.
- Pad numbers are checked, and a clock that is missing is not used.

### Handle failures in the MI layer

- SetFps read a table with the pad number before it was checked, and the BT656
  source calls worked on pad 0 when the pad does not exist.
- A failed enable kept the module awake for power management.
- GetHdrCap reported success when there is no sensor. CustFunction went on
  with a bad direction, and a large size from the application stopped the
  kernel with BUG().
- The start counter stayed raised when the start failed, so the module was
  never started again.
- The unused entries of the pad and PWM parameters were 0 instead of "not
  set". A PWM that could not be had was used anyway, divided by a frame rate
  of 0, or was looked up behind the pin table.
- The GPIOs of the synchronised start are given back; the second start of an
  application could not get them. The PWM use counter of two sensors on one
  physical pad was counted down once only.

### Read the sensor description file safely

The path that was found when the file is not in the usual place was not used.
More than 48 entries, a pad that does not exist, more than 15 pad settings,
more than 16 lanes, a long I2C address or a number where a text is expected
read or wrote outside the tables. The lane lists leaked memory.

### Only the last user switches the sensor off

MI_SNR_Enable succeeds when another process has the sensor on already, but
MI_SNR_Disable switched it off for whoever called it, and an application that
ends took the sensor from nobody but left it on for all. Keep a list of the
processes that enabled a pad: the sensor goes off when nobody is left.

The calls of several threads or processes were not protected from each other.
They take the lock of the module now, like the calls of the other modules.

### Make the 37.125 MHz sensor clock usable

DRV_SENSOR_IfExSensorConvertMclk returns the number of this clock, but the
table with the rates had no entry for it, so the request failed. The clock
tree has the rate. The device tree says which pads may use it in
snr_srN_mclk_37p125, while the driver looked for snrN_mclk_37p125 and never
used the answer. Read the right name and refuse the clock on a pad without
it. A failed clock request is now reported to the sensor driver.

### Restore the HDR type after suspend

MI_SENSOR_IMPL_SetHdrType stored the HDR type for resume, but reading it
back returned the plane mode and nothing used it: resume set the plane mode,
the resolution and the frame rate only. Set the HDR type first, as an
application does, if one was set before the suspend.

### Give the driver a buffer for a custom command without data

With a data size of 0 the sensor driver got the address an empty allocation
returns, and reading its parameter crashed the kernel. The driver is not
told the size, so a size of 1 to 3 let it read and write past the end too.
Pass at least 64 zeroed bytes.

### Set SetSSM_Init for a sensor plane too

Every other function a sensor driver gets is set in both register functions,
and the other chips set the same list in both. Here SetSSM_Init was left
NULL for a plane, so a driver that calls it would crash.

### Work without io_phy_addr in the device tree

The probe printed that the property is missing and mapped the CSI registers
at an uninitialised address. Use the address of the register space, which
is the same on every board with this chip.

### Restore the HDR type when the monitor restarts a sensor

With bSensorMonitor on, mi_vif powers a sensor that sends no lines off and
on again. A driver that forgets the HDR type at power off then started in
the default mode. The type the application has set is given to it again
before the sensor is initialised, as after suspend.

## Video input (`mi_vif`)

### Check numbers and pointers that come from an application

The interface mode, the fusion type and the stitch mask of a group are checked
before they are used as shift counts, loop limits and table indexes. A failed
channel setup is reported by SetDevAttr. Reading the port status between
EnableOutputPort and the first picture no longer uses an empty list. Only a
kernel module can set a callback address. The lock of the shutter and gain
values exists from the first open on, not only after EnableDev. The helpers for
other modules check the channel number. SetIrStatus wants a group that exists,
and a force-frame request without sleep mode returns an error.

### Do not leave a lock held on an error path

Refused real-time bindings, a full pipe list, a bad pad number for the
statistics and a channel without sub device returned with the lock held, and
polling a disabled device released a lock that it had not taken. The checks of
the mi_sys device are done before the lock is taken. When the hardware timer of
a device cannot be registered, the device is disabled again.

### Undo a group that could not be created, repeat a port disable

Creating a group without a physical input, for example group 2, failed half way
and left four mi_sys devices registered; the next try registered them again. The
group is now taken back completely.

When the picture behind a port came back too late, disabling the port stopped
the kernel. It now returns an error and can be repeated, and disabling the
device finishes such a port. An output whose configuration failed can be
configured again. The real-time bind count goes down also when the port was
disabled before the unbind. Resume leaves disabled ports alone. The work thread
is stopped before the locks that it uses go away, and closing the device in one
application no longer removes the sensor callback of another one.

### Lock the callback list and the work queue, fix the multi-sensor setup

The list of interrupt callbacks was walked without its lock, and the lock was
initialised again while an interrupt could hold it. The work queue is filled from
interrupts and from applications at the same time and had no lock on that side.
The sensor monitor timer is stopped with the device; before, it could run after
its data was freed.

Multi-sensor boards: only the first entry of the output table had a default,
so the other channels used output 0; the group count from the configuration is
limited to the table; a second SetDevAttr no longer adds the switch commands
again, which made the driver lose track of the active sensor; all twelve switch
lists are freed. Boards without a switch GPIO no longer free GPIO 0. The
metadata of stitched HDR frames comes from the right plane.

### Fix the debug commands

Dumping a frame checks that the buffer could be mapped, does not write past the
file name or the frame, and gives the right height for every HDR plane. The
buffer change test no longer divides by zero and leaves frames with several
planes alone. Switching the pattern generator off turns cropping on for all
channels again.

### Give registers, clocks and interrupts back, check hardware helpers

Unloading returns the clocks, the device references and the register mappings,
and a failed load is undone. Interrupts and calls from the ISP that arrive when
the driver is not set up are ignored. A pipe number is looked up instead of
used as an index, pipes taken for a failed HDR request are given back, and equal
points in the focus curve no longer divide by zero.

### Do not wait forever for the last frame

Disabling a port waited without a limit for tasks that the system module still
had. The wait ends after a second now and MI_ERR_VIF_BUSY is returned; the port
stays off, and its device and buffers are kept until a later disable finds it
empty. When the last application exits with such a port, the module keeps its
data for the next one instead of freeing it under a running thread.

### A group belongs to the process that made it

MI_VIF_CreateDevGroup succeeds for a group that is there already, and the
caller was then entered as its owner too. When that second process ended or
called MI_VIF_DestroyDevGroup, the group was taken away from the first one,
with its devices and ports. Only the process that made the group, or finds it
without an owner, is entered now.

### Keep the old group attributes when new ones fail

MI_VIF_SetDevGroupAttr switches the inputs of the group off, sets the new
attributes and switches them on. When a step failed, the group stayed off and
without inputs until it was destroyed. The old attributes are put back now.

### Undo a failed start

When a process opened the module and MI_VIF_IMPL_Init failed, the module
kept its user count and its half set up data, so the next process was told
that everything is ready. A failed clock or device tree also stopped the
kernel with a panic. Init now takes back what it did and returns an error,
the process gets no init resource, and every call answers
MI_ERR_VIF_SYS_NOTREADY until a later start succeeds. The same when there
is no memory for the resource entry or for the debug data at insmod.

### Handle failed allocations in the driver layer

The device tree, the sub-devices, the output table and the event table
were made without looking at the result of the allocations, and the first
use then went through a NULL pointer. Each step now returns an error and
DRV_VIF_Init takes back what was made before it. The window list of the
write channels is kept over a suspend, so a resume needs no memory for it.
An output whose switch list entry cannot be stored is not left configured,
and a FIFO taken for a link that fails is given back.
LinkInit freed a pointer that it had moved on.

### Watch the sensor again after the port is enabled

Disabling the output port stops the sensor monitor, but only enabling the
device started it, so after a port was disabled and enabled again a stopped
sensor was no longer found. Enabling the port starts it too. The counters
are cleared for each sensor that is added, not only for the first one, and
the state is changed under the module mutex because the port is enabled
from the worker thread.

### Request the sensor switch GPIOs only once

The GPIOs that switch between sensors were requested again at every resume
although the module still holds them, and two groups that share a GPIO
made it request the GPIO twice and free it twice. A GPIO that the module
holds is now only set again, and only a GPIO that it got is freed.

### Leave groups without a map entry alone

Only the first entry of u8MulSnrRtVifGroupPhyMap was preset to "not set".
With more groups than map entries the others counted as mapped to input 0.

### Note who holds the device lock after it is taken

The debug record named the caller while it still waited for the lock, so
it could show a function that does not hold it.

### Return a VIF error for a channel the chip does not have

MI_VIF_SetDevAttr on a device of group 2 without a sensor map returned the
bare number 0x1f, which is no MI error code. The input source is now also
set back when the channel cannot be configured.

### Queue the buffers of every sensor of a group

Buffers were given to the hardware only when a port had exactly as many
outputs as one HDR frame has exposures. A group of two sensors has more,
and a group without HDR whose fusion type was left at another value has
fewer: no buffer was queued, no error was returned and no frame came. The
buffers are now queued for one sensor after the other, the fusion type
counts only for the HDR modes that use it, and a wrong number of outputs
is an error.

### Accept commands written to /dev/vif

vif_write took the return value 1 of sscanf for a failure and refused every
command. The commands behind it are checked now that they can be reached:
the name is read with a length limit, missing or too large numbers are
refused, width and height of an output are no longer exchanged, nothing
runs before the driver is started and vif_deinit cannot stop a driver that
an application uses.

### Let the monitor restart only a sensor that is on

With bSensorMonitor the monitor restarts a sensor that sends no lines. It
did so too for a sensor no application has enabled or that is suspended: it
powered that sensor on, and before the first MI_SNR call it used a mutex
that is not initialised yet, which panics the kernel.

### Give back the pipes when the outputs of a port cannot be set up

The pipes a port had got were freed only once they were linked to it. When
that failed in between, the pipe and its output stayed marked as used until
the module was started again, and the retry took other ones.

### Count a group its process creates again

libmi_vif counts every MI_VIF_CreateDevGroup that succeeds and closes
/dev/vif when as many MI_VIF_DestroyDevGroup have succeeded. A process that
creates its group twice is entered twice again, as before, so that both
calls succeed. Destroying the group of another process reports
MI_ERR_VIF_NOT_PERM.

### Check that the register banks are mapped

HAL_VIF_Init and HAL_VIF_WdmaInit used the result of ioremap unchecked. A
bank that cannot be mapped now fails the start, and the banks mapped before
it are released.

### Do not push a buffer to a full WDMA queue

When the queue of a WDMA held more buffers than it can, the driver printed
that and pushed the next one anyway. It now returns an error without
pushing, as on Ifado. All queues of a frame are checked before the first
buffer is pushed, also those of the other sensors of the group, so that the
caller can hand the whole task back to MI_SYS and no buffer it returns is
still known to the hardware.

### AF metadata has at least one row

In matrix mode the size of the AF metadata came from the number of rows
minus one. One row gave 0 bytes: the DMA of the statistics kept its old
address and was started. No rows gave 255 rows, 118320 bytes, which mi_isp
copies into the 7424 bytes it has for them.

### Find the link of the right kind of output

The link of an output was looked up by its number alone, and an output to memory
and a direct one to the ISP can have the same number. Enabling or disabling one
could reach the other.

## ISP (`mi_isp`)

### Fix the vendor's mistakes in the MI layer

GetOutputPortParam returned with the channel lock held on an error. LoadPortZoomTable took an entry count that overflows the allocation, and StartPortZoom used a pointer before its check. SetIQApiData and GetIQApiData copied the user's length without comparing it with the buffer or the size of the API entry, and Get ignored a failed copy to the user.

A failed Init or CreateDevice left the irq, the driver, the wake source and the locks behind; CreateChannel left the instances that it had already created. The module parameter arrays were read with their size in bytes instead of elements, and the device and channel numbers in them were not checked.

Also: check the mapping before the debug dump reads it, and pass the port number to two messages that lacked it.

### Refuse callback registration from user space

The ioctl passed a function pointer from the process to the kernel, which called it from the interrupt path. Only the in-kernel interface may register callbacks.

### Clear interrupt group 10 at its own address

IrqInit gave group 10 a wrong clear address. The register header has reg_c_irq_clr1 at 0x158. The AI ring interrupts are in this group.

### Fix the vendor's mistakes in the driver layer

CloseChannel switched the engine off when an unused channel was destroyed while another one was streaming; it now counts the other enabled channels. InitDevice reported success when the command queue could not be opened and left the clocks on. CreateInstance reported success when the channel data could not be allocated and logging was off.

SetInputDataFormat used its argument before the NULL check, the AF window table took more than 16 rows, and the tuning debug buffer was used without checking its allocation. The debug fifo status was never reset, and one AI message printed the wrong channel.

### Fix the vendor's mistakes in the tuning code

Indexes that come from tuning data ran past their tables: the edge shift table (16 entries), the dark tone entry (16), the WDR layer weight (10), the gamma blend ratio and the ALSC grid. They are limited now.

The LSC, ALSC, noise and AWB calibration files were applied after a bad header, with failed allocations, with more segments than the table holds or with zero gains. The unit correction of ALSC wrote its rows without the row length of the table. The LSC calibration copied 32 entries whatever the size of the file's table.

InterpU64 gave a wrong result for falling values, GetColorRatio divided by a zero determinant, the vertical shading check tested the wrong green value, and a smoothing table of six weights had room for two.

### Do not rely on the stack layout of the vendor's compiler

CaptureRawConfig reached the write DMA number through the neighbouring array, HdrDeInit cleared four bytes of a two byte array, and ParseOutPutPortSideBandMsg read a 64-bit message into two 32-bit variables. Use the right variables.

### Limit the AI WDR scope strengths to their table

The documented range is 0 to 10, the value comes from the tuning interface and was used as an index without a check.

### DRV_ISP_CloseChannel: free the split and user sensor buffers correctly

ISP_SYS_MemRelease takes the address of a pointer. The three calls passed the pointer itself, so the first word of the buffer was freed instead of the buffer. The two user sensor buffers come from CamOsMemAlloc and go back with CamOsMemRelease, so the ISP_SYS allocation counter stays right.

### DRV_ISP_ApiGet: unlock the device when the size is wrong

The size check of the root path request returned with devLock held, which blocked every later call.

### DRV_ISP_DeinitDebug: release all buffer types

Only 8 of the 14 dump and inject buffer types were released.

### DRV_ISP_CaptureRawConfig: print the pipe in the done message

The message printed the log level instead of the WDMA pipe id.

### _MI_ISP_DEBUG_GetExtInfo: free the black level buffers

ISP_SYS_MemRelease takes the address of a pointer. The two calls passed the buffer itself, so its first word was freed as a pointer and the buffer leaked.

### MI_ISP_DEBUG_DumpTaskThread: drop a task that cannot be mapped

The thread left the task on the list and tried it again forever. Every task now leaves the list first, under the list lock, and its buffer is freed in every case. The empty check and the clean-up at thread exit take the lock too.

### Isp_poll: check misc_register and order the setup

The lock, the wait queue and the data pointer are ready before the device is registered, and the device is deregistered before they are freed. A second open no longer initialises the wait queue again under a waiting reader.

### Isp_init: undo the setup when a step fails

The driver is unregistered when the poll device or the root path cannot be set up, a failed ioremap fails the probe, and remove unmaps the registers. The exit function does nothing when the setup did not finish.

### No division by zero in the AWB window and AIBNR set-up

HAL_ISP_AwbSetWin divided by the block count of the window as it is, so a count of 0 with a window of 1280x720 or more was a division by zero. Use 128x90 for 0, as the size check already did and as HAL_ISP_AeSetWin does.

HAL_ISP_AiBnrEngineInit left the scaler ratio at 0 for an unknown buffer method and divided by it. Return an error before any register is written, and stop DRV_ISP_AiBnrInit on it.

### Check the allocations of IQ_API_SetYuvgama and _MI_ISP_DEBUG_GetExtInfo

Both wrote through the returned pointers without a check. Return an error instead and free the buffers that were allocated; the caller of _MI_ISP_DEBUG_GetExtInfo already skips the dump on an error.

### Read the device only after its NULL check

The DMA store and fetch configuration functions took the HAL handle from the device before they checked the device for NULL, and DRV_ISP_FullConfig checked the handle before the device, so without a device they faulted instead of returning the error.

### Check the remaining allocations and stop on failure

These allocations were written through without a check: the eight buffers of IqInit, the debug data of each channel in DRV_ISP_InitModule, the scratch buffers of both WDR curve alignments, the I2C buffer and the frame queue of a new channel, the work queue, the LDC info and the command queue IRQ table. Each failure now frees what was allocated before it, clears the pointers and returns an error.

The callers stop on it. Loading leaves the module without state and every later entry is refused with NOTREADY; the module macro has no return value, so insmod itself still succeeds. DRV_ISP_CreateInstance undoes the channel in one place; two of its error paths returned 0 before. A missing or bad IQ file is still accepted, only running out of memory is an error.

A failed WDR curve alignment keeps the last curve in the hardware and is tried again with the next frame. IQ_UTILITY_WdrCurve20To16 and IQ_UTILITY_GenerateWdrCurve report a failure instead of skipping the work without a word.

DRV_ISP_ConfigChannel destroys the new work queue when a later step fails; it is called again for every frame, and each attempt leaked one queue. DRV_IQ_RWCFG_ReleaseDBGInfo and ISP_IQ_IF_GetWdrCurveParam no longer use a NULL handle, and a zoom table that failed to load no longer keeps its old entry count.

### The IQ handle keeps its own copy of the frame input

IqInit, DoIq and DoIqPerFrame stored the caller's pointer in the handle, and
the caller frees that buffer right after the call. A black level, lens
shading or noise calibration applied between two frames then read the mode
and the picture size from freed memory and computed the tables from it.

The handle now owns a copy that is refreshed for each frame and lives as
long as the handle, so a call between two frames sees the input of the last
frame, and before the first frame the defaults of the initialisation. The
pointers in it that are only valid during a frame are cleared at its end.
Frames and API calls both run under the device lock, so no reader can see a
half written copy.

### Free the IQ API buffers also when no device was created

MI_ISP_IMPL_SetIQApiData and GetIQApiData allocate their transfer buffers on
first use, but only MI_ISP_IMPL_DestoryDevice released them. A call before
the device was created, or after it was destroyed, left up to sixteen
buffers behind when the module was closed. MI_ISP_IMPL_DeInit now releases
them too.

### Stop the module start when the driver is not there

MI_ISP_IMPL_Insmod ignored the result of DRV_ISP_ModuleDriverInit, and that
function reported success also when the driver was registered but no device
had been probed. The first device created afterwards then wrote to register
base 0. DRV_ISP_ModuleDriverInit now unregisters the driver and returns
-ENODEV in that case, and Insmod releases the module data and returns an
error, so that later calls answer NOTREADY.

### Run a frame without 3DNR when the DSC setup fails

HAL_ISP_DscConfigPPS writes no register when it gets no memory for its two
work buffers, but DRV_ISP_DnrInit went on and started the compressed
reference path with whatever the registers held. The frame now runs with the
DNR, TNR and Bayer IIR engines off and the history starts again with the
next frame.

### Retry the ALSC table when it could not be mirrored

IQ_SHADOW_RegSetAlsc ignored a failed allocation in the mirror and flip step
and loaded the table in the wrong orientation, which then stayed until the
next ALSC update. The step now comes before the first register is set. If it
fails, the previous table stays in use and the update is asked for again
with the next frame.

### Release the device lock when the AI mode switch fails

DRV_ISP_SwitchChannel and DRV_ISP_SwitchSegBe returned with devLock held
when DRV_ISP_AiSwitchMode failed, which it does when the AI buffers cannot
be allocated. The next call for the device then waited forever.

### Act on a failed IPU start or wait

DRV_ISP_AiInvokeCmdq and DRV_ISP_AiWaitCmdqDone dropped the results of the
IPU, so the next frame used the output of a run that never started or never
finished, and the channel was marked as running on the IPU either way.

Both now return the error. Without ring mode the result belongs to the next
frame: the rest of the current frame is queued as before, a busy IPU is
reset, and AI denoise or AI WDR starts again with a first frame that reads
no IPU output. A run that did not start is not waited for. In ring mode the
result belongs to the same frame, so the command queue reset that also
follows a full FIFO is requested, which drops the queued frames and
configures the channel again.

DRV_ISP_ResetChannel reset the IPU only in ring mode. After a command queue
time-out it now also does so in the other modes if the IPU is still busy,
before the buffers are released.

### Check the ALSC table size of the IQ file

IQ_REGSET_Alsc took the size of the ALSC gain table from the IQ file as
it is. The mload table and the tables in the IQ data have room for 27x17
points; a larger size (up to 255x255) made IQ_SHADOW_RegSetAlsc and the
strength loops read and write far behind them. The API path refuses such
a size since it fills the tables itself.

With a size over 27x17 ALSC is now switched off and an error is printed
once: the picture is shown without the shading correction. The last good
table is not kept, because the gain tables of the current step have
already been replaced by the ones from the same bad file and because at
channel creation there is no earlier table. The size in the handle stays
at the last valid one, so the registers never hold an illegal size. The
default of 27x17 is now set before the IQ data is applied for the first
time. A valid table set through MI_ISP_IQ_SetAlsc switches ALSC on
again.

### Limit the point count of the IQ interpolation tables

IQ_UTILITY_InterpLut and IQ_UTILITY_InterpLutIq take the number of
points from the table. For the ALSC, LSC and WDR strength tables it comes
unchecked from the IQ API and for the AI BNR pre gain from calibration
data. The tables have 16 points: with a count of 0 the functions read
the entry before the first one, with a larger count they read up to
512 KiB behind the table on the kernel stack. The count is now limited
to 1..16, so 0 points give the value of the first one.

The noise ratio table by temperature of the AI BNR was filled at the
index of the ISO step while only the used steps were counted. With an
unused step before a used one, points that were never written were used.
It is now filled without gaps.

### End the HDR ratio fill when there is no ratio at all

_IQ_SHADOW_HdrFillAlignGain fills the steps without a measured ratio from
their neighbours and starts with the HDR ratio of the IQ file. When that
ratio is 0 and nothing was measured, the search for a used step to the
left never ended, and the kernel hung when the channel was created. This
happens with an IQ file whose HDR part is empty. The ratios now stay 0 in
this case.

### Check the AE statistics before the ALSC test mode

With debug level 1 of the ALSC adjust API the shading check ran before
the test for missing AE statistics and read from a NULL pointer. This was
the case for the first frames of a channel. The test comes first now.

### Check the length of calibration data

The OBC, ALSC, LSC, AWB, NE and AI BNR calibration APIs (0x2410..0x241a)
got no length and read as much as the header in the data asks for. With
a buffer mapped by user space that is shorter than its header says, they
read past the end of it. The length given with the request is now passed
down and the data is refused with the size error of the other APIs when
it is shorter than what is read. Longer data is still accepted, since
the calibration library passes the length of its file buffer.

The FPN apply function, which no API reaches at the moment, copied up to
65535 columns from the data into a table of 3840; it now checks both.

### Return an error when an IQ API call of the driver fails

MI_ISP_IMPL_SetIQApiData and MI_ISP_IMPL_GetIQApiData start with an error
code, but copying the request from user space overwrote it with 0. A call
without a device or a channel, or with a wrong size or value, then only
printed a warning and returned success. Only a caller with a mapped
buffer got the error. Infinity6c, Mercury6 and Ifado return the result of
the lower layer for both functions. Now both kinds of buffer return
MI_ERR_ISP_EXIST. The read function still copies the buffer back.

libmi_isp hands the result to its caller, and libcus3a already checks it:
it leaves out one step while there are no statistics yet.

## Scaler (`mi_scl`)

### Fix the vendor bugs of the scaler

A stretch into a badly aligned buffer with a pixel format that has no
replacement buffer, or without memory for one, freed the address given by
the application. Unloading looped for ever when a device could not be
destroyed. A frame dropped by the double vsync check was compared with 8 of
its 16 bits, so the wrong frame could be dropped; the numbers are compared
with their wrap now.

Also: undo a failed creation of a device or a channel, free the channel locks
after the device is unregistered, look at the channel again after its lock was
taken, enable the output port in mi_sys only after the checks, clear the
overlay windows after an error, check numbers from the module settings and the
length of a filter file, give the clocks back when one is missing, and correct
messages with wrong arguments.

### Report an output port that cannot be enabled instead of stopping the kernel

### Open the fences of all inputs after a full reset, no print for missing buffers

## Encoder (`mi_venc`)

### Stop waiting when the control processor does not answer

### Fix the vendor bugs of the interface layer

In normal use these were wrong:
- A channel with refused parameters was reported as created. It stayed
  registered, so the application could not create that channel again.
- Waiting for a stream held the lock of the channel for up to 100 ms and
  the encoder could not queue or finish frames in that time.
- Applying a custom map with an unknown address was reported as success.
- Setting the maximum number of streams to 0 left the channel locked.
- The amount of data left in the stream buffer was never counted down.
- After an application was killed its channels started the device again
  while they were taken down.

Also fixed:
- Frame callbacks used the first task of an empty list.
- A failed bind kept its counters, input mode and links, and one of its
  error paths kept the device locked. The bitmap of ring channels lost
  channels above 31.
- A device reset that fails was repeated without end, now 10 times.
  Stopping a channel waits at most 10 seconds for its frames.
- Region, crop and resolution checks could be passed by an overflow.
- Failure paths of channel and device creation lost buffers, a counter,
  the proc files or a held lock, and reported success.
- A channel could get a rate control mode of another codec.
- Division by zero with an unknown input frame rate.

### Fix the vendor bugs of the encoder driver

The arrays of the driver and of the control processor hold 16 channels,
but the channel number was not compared with that: a larger max_chn_num
wrote behind them. The interrupt handler now checks the channel and the
task it gets from the control processor and always clears the mailbox.

A failed start of the control processor, a failed clock or buffer and a
failed device creation were ignored and left the clock on, the memory
protection set or the device half registered; they are now reported and
undone. A channel is registered only when it is complete and removed
before its memory is freed.

The log of the control processor was parsed without bounds, its thread
leaked, and switching the log off could wait for ever. The module
parameters for the logs overwrote their neighbours.

A channel in ring mode refused every buffer after it was stopped, bound
again or cropped. Reading or writing the rate control file reports its
errors. The proc files no longer print random text for a channel
without a rate control mode, and check device, channel and address.

### Fix the vendor bugs of the JPEG encoder

- A region of interest was written only to the task slot in use when it
  was set, so every second picture was encoded without it. It is now
  written for each picture.
- New quantisation tables were ignored when the Q factor did not change.
- The Q factor offset wrapped around in 8 bits.
- The bits per picture overflowed 32 bits with a frame rate such as
  30000/1001, which gave the rate control a wrong target.
- An error while the header was built was used as the header length. The
  size of the buffer is now checked for every header.
- The context and task numbers read from the hardware are checked before
  they are used in the interrupt handler.
- Starting a stream reports missing buffers, setting the clock reports a
  failure, and an unknown pixel format is refused before anything is
  changed.
- A context is cleared before it is registered and released completely
  when it cannot be set up. The parameters are locked during a picture.
- A failed probe leaves no interrupt behind.

### Fix the vendor bugs of the debug files

- Dumping the custom map of a channel without one crashed the encoder
  thread.
- A path of 128 characters or more written to ven_para_cfg overwrote the
  stack.
- A buffer that could not be mapped was dumped anyway, and a dump file
  that could not be opened was written to.
- The parameter block of the debug files was counted twice and never
  freed at rmmod, the records of a full stream buffer were lost when a
  channel was destroyed.
- The module parameter u32JpeIfbcChnBitMask was read as a flag, so only
  the first channel could be selected.

A forced reset with a frame count of 0 is ignored instead of dividing by
zero; mi_debug does not pass 0 today.

### Take the device lock before the channel lock when binding

Enqueue, barrier, dequeue, start and stop take the device lock and then the
channel lock. Bind and unbind of an input port took them the other way round, so
binding or unbinding a channel while the device was working could stop both
threads for ever.

### Undo the realtime binding of a started channel

Unbinding a scaler from a started channel in realtime mode printed a warning and
returned success without doing anything. The channel stayed in realtime mode and
no other binding was accepted afterwards. mi_sys has already removed the link and
flushed the tasks at this point, so release the binding as it is done for ring
mode.

### Release the binding counters of a destroyed channel

Destroying a channel before its scaler was unbound left the ring and realtime
counters, the bitmap of scaler channels and the remembered output port set until
the device was destroyed, because the later unbind returns early for a channel
that no longer exists. A new binding of another type or from another port was
then refused. The realtime counter was also never decremented for H.264 and H.265.
Unbinding a scaler in frame mode decremented the ring counter and cleared the bit
of the channel although nothing had been counted, which broke the check of
another channel in ring mode. Count both ways in one place.

### Free the JPEG task when the command queue refuses a frame

The task slot and the clock reference taken for a frame stayed in use when its
commands could not be written to the command queue. After two such frames nothing
was encoded any more, and the channel could not be stopped or destroyed. Release
both, load the quantisation table again with the next frame, and treat an
incomplete write as an error too. A wait that succeeded at the last try was also
taken for a failure.

### Wait once for room in the JPEG command queue

mi_sys already waits up to 1.5 seconds for the queue to drain. Encode and barrier
repeated that wait 100 times with the device and the channel locked, so a queue
that no longer moves blocked stopping the channel, ending the process and
unloading the module for minutes per frame. Give up after the first wait and drop
the frame.

### Frame rates with a large denominator

The time scale of the H.264 VUI was computed in 32 bits, so a source frame rate
of 2500000/100000 gave 7100 instead of 50050. The buffer size for the preload
mode, the bit rate of the lost-frame check, the time of the frames left and the
length of a GOP had the same problem. Compute them in 64 bits. A denominator of 0
is already set to 1 when the attributes are checked; treat it the same way in the
CVBR mode and return before dividing in the VUI timing.

### Check the target size of the compressed JPEG mode

The number of bits for one block was computed from the target size minus the
header without a check. With many output frames per channel the share of one frame
is smaller than the header and the result was a huge number; with a large buffer
and a small picture it did not fit the 12-bit register field and was cut to an
unrelated value. Switch the mode off when nothing is left for the picture, and
limit the value to the field.

### Lock the debug list of full buffers

With the output dump enabled and no hardware ring the interrupt adds a record for
every full buffer, while the thread that writes the dump, a dequeue and the
destruction of the channel take records off the same list without a lock. Take
them off one at a time under a spinlock and write or free them outside of it.

### Return the error of the JPEG barrier

The hardware layer refuses the barrier when the command queue has no room,
but the pass dropped the result and reported success. Print it with the
device and channel and return it to mi_sys.

### Protect bind callbacks against channel destroy

Bind and unbind arrive through mi_sys and are not covered by the lock of
the venc ioctls. They looked the channel up before taking a lock, so a
channel destroyed at the same time was used after it had been freed, and
the destroy path took the two channel mutexes of a link in the opposite
order. Look the channel up under the device mutex, check it again once it
is locked, and unlink and free channels under the device mutex as well.

### Reset the JPEG queue when a frame never starts

A JPEG frame that the engine never reaches cannot be cancelled: the cancel
only works on the frame in the engine. The channel kept its slot and
StopRecvPic waited for it forever, also when the process was killed.

When such a frame is still waiting 5 seconds after the normal time limit
(800 ms, or 8 frame intervals for ring and realtime input), ask mi_sys for
the command queue reset that the driver already handles in ResetDevPass:
the queue and the engine are reset, the queued frames of the device are
dropped and their slots are free again. The request runs in a work queue,
because mi_sys can hold the lock it needs while it checks the frame.

### Record again after a stop that found the encoder busy

Stopping a channel while an application still holds a picture switches the
channel's ports off and then answers "busy". Starting it again did nothing,
as the channel counted as running, and no picture came out any more. The
ports are now switched on again, and an error from that is returned.

The module waits for a device that is still in use instead of leaving, and
stays loaded when the device can not be closed. The waits can not be cut
short by a signal, which left the device half closed after a kill.

libmi_venc gives back a stream up to its last pack and keeps its channel
when the driver refuses to destroy it.

### Recover when the picture path stops

The ISP, the scaler and the encoder pass lines to each other without a frame
buffer. At 30 frames per second an SSC385 with an SC535HAI has less than a
millisecond between two frames, and settings that arrive late can stop all
three, mostly in the first second of a stream. The recovery never finished:

- The encoder's own program no longer answers in that state, and the reset
  waited 12 seconds for it. It now waits 0.2 seconds and then restarts the
  program.
- A module that had got no new work since its last reset was left out of the
  next one. The scaler could have taken half a frame in between and then
  waited for the rest for ever. `mi_sys` now resets every module that is
  linked directly to the one being reset.
- The ISP was reset in the middle of a frame, while the sensor kept sending,
  and often stopped again at once. With a sensor linked directly to it, the
  input is now closed first, for 40 ms, and opened again at the start of a
  frame.
- Two of the ISP's three stages wait until the hardware has finished a frame.
  After a reset nothing finishes the frame that stopped, so they gave up 0.7
  seconds later and reset the ISP once more, now while new frames came in. The
  reset now lets them go on.

The stream comes back after about 1.9 seconds.

### Printing the encoder's log no longer stops the kernel

The log of the encoder's program holds addresses of texts in the program's own
memory. Those for `%s` were used as kernel addresses, and none were checked.

## Overlays (`mi_rgn`)

### Check allocations, set colours and buffers correctly

- Most allocations were not checked, or stopped the kernel when they failed.
  They return an error now.
- Channels were told apart without their channel number in one search, and the
  walk over all of them used the wrong size of the table.
- A bitmap was copied from the application with a check of one byte only, and a
  failed copy was reported as success. The error path kept the buffer mapped.
- Attaching a line to another palette kept the colour of the old one and
  counted the users of the wrong device.
- A picture held by an application that was killed stayed mapped.
- Reading the front buffer left a channel locked on an error.
- A wait for a register without the command queue had no limit; it ends after
  0.1 s.
- Every update allocated 32 KB that nothing used.
- Messages printed the address of a function as text.

## Neural network unit (`mi_ipu`)

### Fix the vendor's mistakes

- A run copied the tensor list from user space into an array of 60
  entries without looking at the count, and multiplied the task count
  unchecked. Batch groups, tensor counts, batch mode, priority and
  subgraph number are checked now.
- Creating a channel wrote the batch types past arrays of 10 entries and
  the subgraphs past an array of 32. Larger counts are refused, as are
  models with more tensors than the driver can hold.
- An error while creating a channel left its share of the L3 memory
  taken, mappings of earlier subgraphs and the model data allocated.
- Destroying a channel and the shared channel call used the channel number
  as index into the lock table before checking it, creating and destroying
  a device did the same with the variable group.
- A run on a channel that was destroyed in between left the run counter
  raised, which blocked suspend.
- When memory for a larger variable buffer was missing, the old buffer was
  stored under the wrong group, or its size stayed on record without a
  buffer, and the next run used address 0. A device that never got a
  buffer is shut down again, with its clock.
- A process that ended with a general AI-ISP model leaked the tensor list.
- A failed interrupt request was ignored, and unloading freed the
  interrupt after the registers were unmapped.
- The serial_mode and ipu_log files read past the end of the written text,
  time_stat wrote past a buffer of 512 bytes with more than four channels.

### Give register waits a time limit

The driver waited without an end for the ring's busy bits while creating
the device, resetting, cancelling a task and skipping a frame, and for the
end of a run started without a command queue. When the IPU does not answer
the CPU hung there, partly with interrupts off.

The ring waits end after 10 ms, the wait for a run after about 1 s.
Creating the device returns E_IPU_ERR_IPU_HANG and switches the core off
again, a reset returns E_IPU_ERR_DEV_FAIL_RESET, a wait for a run returns
E_IPU_ERR_IPU_HANG. The interrupt handlers print a message and go on.

### Check the model against its image size

MI_IPU_CREATE_CHN took every address, size and offset of a model as they
came. A model of size 0 was accepted, a command buffer or constant buffer
outside the image was given to the hardware, and a wrong offset in an
AI ISP model made the kernel read outside the mapping.

Refuse a model without image, data or command size, check the constant
buffer, commands, MMU table and swdisp data of each subgraph against the
image, and check the offsets inside the header, the AI ISP information,
the runtime context, the tensor descriptions and the swdisp table before
they are used. The checks compare with the rest of the image, so that a
large value cannot wrap around.

### Load the bias on the core that runs the task

MI_IPU_IMPL_InvokeCmdq programs every engine of the pipeline core, but
started the bias load always on core 0.

### Do not free a log buffer that is in use

A write to ipu_log freed the buffers of a core while its task was running
and the log engine still wrote to them. When a new buffer could not be
allocated, the function returned success and the devices kept the address
of the freed one.

Wait until the core has no task, for up to a second, and hold the lock
that gives cores to tasks while the buffers change. Refuse the change with
EBUSY when the core stays busy or when an AI ISP channel exists, whose
tasks are started from the command queue. Stop a log that no interrupt
has stopped (command queue, cancelled task, timeout) before its buffer is
freed and before a device is released, and reset the log engine when it
does not stop. Clear the address in the devices and return ENOMEM when the
allocation fails.

### Check the bias data of a model against its constant buffer

The bias data follows the part of the constant buffer that goes to the L3
memory, and the driver gives its address to the hardware. Only the place
of the parameters was checked. Refuse a model when the constant buffer is
outside the image or the bias data is longer than what is left of the
constant buffer. In all 90 AI ISP models of the SDK the two parts fill the
constant buffer exactly.

The driver does not load bias data for an audio model, so do not look at
it there.

### Refuse a model outside the media memory

MI_IPU_CREATE_CHN took any physical address for the model image, mapped it
into the kernel and gave it to the hardware. Ask mi_sys whether the whole
image lies in an MMA heap, as is done for the variable buffer.

### Check the ROI pooling parameters

The parameters of the ROI pooling callbacks came unchecked from the model
and are used in the interrupt handler. A large output size kept it in a
loop of up to 65535 x 65535 steps, and an output size of 0 gave wrong
divisions. A register number outside the register block read other
registers, and the offset of the coordinates was not compared with the size
of the mapped buffer.

Refuse such a model when the channel is created. The pooling registers hold
the output position in 4 bits and the flags in 16 bits, so an output of
ROI pooling has at most 16 x 16 cells. At run time check the register
number, the core count and the offset, which come from the hardware
registers, and use the longest mapping when a buffer was mapped twice.

### Read the model header and tables only once

The image of a model stays mapped in the application, and the driver read
the header, the runtime contexts, the tensor descriptions and the general
info from it several times while a channel was created. An application that
changed them between the check and the use got around the checks, and could
make the driver write behind the private data or read outside the mapping.

Copy them once into kernel memory, and check and use only the copy. The
copy is released at the end of the creation, on every path.

### Give the ROI pooling callbacks a private copy

The data of the ROI pooling callbacks was checked when a channel was
created, but the callbacks read it from the image, which the application
can still change. An output size changed after the check kept the interrupt
handler in a loop of up to 65535 x 65535 steps again, and a changed entry
count or offset made it read outside the mapping.

Copy the data into kernel memory when the channel is created, check the
copy and give it to the callbacks. It is released when the creation fails,
when the channel is destroyed and when the process ends.

The table of the callbacks could still point to the data of a channel whose
last task had timed out. Remove it from the table before the copy is
released, and protect the table with a lock, because the interrupt handler
of one core reads it while a task on the other core sets it.

### Keep the ROI pooling callback table per core

There was one table for both IPU cores. Every task start set or cleared it
and every finished task cleared it, also for the other core. A ROI pooling
callback of a task on one core then found no table, or the parameters of
the model on the other core.

Infinity6c has one core, so its single table is enough. Ifado has one core
and no ROI pooling callbacks. Keep one table per core here, and set, clear
and read it with the core of the task or of the interrupt.

### Search the ROI buffers of the running subgraph

A task maps its buffers for the ROI pooling callbacks into the list of its
own subgraph, but the callbacks always searched the list of subgraph 0. A
callback of any other subgraph did not find its buffer and failed, or got
one that belonged to an earlier task of subgraph 0.

Infinity6c and Ifado have no subgraphs, only one list per channel. Remember
the subgraph of the task that runs on each core, and search its list.

### Keep a list of ROI buffers for each core

The mapped buffers of a ROI callback were listed per channel and
subgraph. When both cores ran the same subgraph, the start of the second
task unmapped the variable buffer and the inputs of the first one while
its callback interrupts still read them.

Each subgraph with ROI data now has one list per core, in the same
allocation as the private copy of the data. A task start first detaches
the core from the callback table, which waits for a running callback,
then replaces the buffers of its own core and attaches the table and the
list. Channel destruction detaches the channel from both cores before it
unmaps the lists, so an interrupt of a task that timed out finds no table
instead of released memory.

The cleanup of a killed process did not take the channel lock and removed
a channel while another process still ran it. It now waits for these
tasks like the destroy call does. A core that the killed process left
stopped after a time-out is released before that: a task of another
process may wait for this core with the channel lock held, and the
shutdown of the core waited for it for ever.

### A channel number belongs to the process that took it

- A process that opened the device twice lost all its channels when it
  closed one of them.
- A number could be given back while its channel was alive, and was then
  handed out again. A channel could be created on a number nobody took.
- Any process could run or destroy the channels of another one.
- Starting the first core forgot the numbers already in use.
- A child that uses its parent's open device was not found in the list, so
  its channels were never freed.
- A batch type the model does not have was run with an empty command.

Two hangs are gone as well. A job with several batches took the device lock
before every batch, while a process that closes the core holds that lock and
waits for the job. And a job that is held for a suspend shared one semaphore
with the process that suspends it, so it could take its own wake-up.

## Image operations (`mi_ive`)

### Fix the vendor's mistakes

- The 24 operations this engine has no hardware for returned success
  without touching the output. They return NOT_SUPPORT now.
- A second operation on a channel that is still busy was refused only
  after it had replaced the parameters of the waiting one. It is refused
  before that.
- The block mode of a SAD operation is checked; a large one divided by
  zero.
- Create: the device stayed registered when the clock could not be
  enabled, and a failure to map the debug memory was reported as success
  with an address that is not mapped any more.
- Destroy removed whatever request was first in the queue, which may be
  another channel's, and could leave its own behind, pointing at freed
  memory. It removes its own.
- Probe: a failure left a pointer to freed memory that init, exit, create,
  suspend and resume then used; the interrupt was requested before its
  work queue existed. Remove switched the clock off before freeing the
  interrupt.
- The clock stayed enabled when its rate was not the expected one.
- Suspend reported a timeout when the engine became ready on the last try.
- A done interrupt without a request left the engine busy for good.

## Detection (`mi_vdf`)

### Check numbers, count users, wait for the right buffer

- Device and channel numbers were not checked before they were used as an index.
- The debug command copied more arguments, and longer ones, than its shared
  memory has room for.
- The first process that closed the module took it away from the others. Users
  are counted now, and a failed start is reported.
- Creating a device twice leaked the first one. A device was unregistered while
  its lock was held and while a channel could still be in use.
- Starting a channel that was never created, or creating one that runs, is
  refused.
- Giving back a buffer that does not exist was reported as success.
- Stopping a channel that did not finish printed data that was already freed,
  and looked at the next buffer in a changed list.

### Do not trust the shared debug memory

The kernel shares a page with the program that registers a vdf device and
uses it for the /proc debug commands. It read the address of the dump buffer
back from that page and waited without a limit for the program's answer:

- a program that wrote another address there crashed the kernel on the next
  read of /proc/mi_modules/mi_vdf;
- a status written by the program made MI_VDF_DestroyDev wait for ever;
- a program that did not answer blocked the reader for ever;
- the checks for missing shared memory came after its first use.

Keep the kernel's own copy of the dump buffer and its own busy and closing
flags, and give up after two seconds. A new request is refused while the
program still owes an answer to the last one.

MI_VDF_StopChn waits until the program has returned all buffers. If the
program was killed, nobody returns them, so drop them in that case.

## Virtual display (`mi_vdisp`)

### Fix SigmaStar's bugs

- User access to a channel's part of the frame returned a wrong address: the
  frame was mapped into the kernel instead of the process, mi_sys expects a
  pointer to the list of addresses, and the offset into the frame was missing.
  The mutex that guards the mapping table was never initialised.
- Kernel access returned the start of the frame, not of the channel's part.
- Unbinding an input released a lock that it did not hold when the device was
  closed. Task callbacks returned an error code as task status.
- A buffer released after its device was closed wrote to freed memory.
- Creating a device leaked the device, timer or memory cache on errors, closing
  it leaked the finished overlays, and unloading destroyed locks in use.
- Windows larger than the frame passed the check by overflow. Frame rates above
  1000 gave a timer period of 0. The pixel format was used as an index before
  it was checked. Overlay pieces could overflow their array.
- A channel's window was not checked against buffers queued before the output
  size changed.
- The time stamp was set after waking the thread that reads it.
- Missing parts were filled again on every poll while a channel was running.
- Frame dumps of several channels shared one counter, used an uninitialised
  name and wrote only half of each YUYV line.

Tested on an SSC385 camera: scaler input, two overlays, access from user space,
exit without clean-up, kills, unload. The frame dumps are not tested: they are
started through mi_debug.

## Display (`mi_disp`)

### Check the device and layer tables before using them

They exist only while a device is open: a layer or device call before the
first enable read through NULL, and one after the last disable used freed
memory.

### Check the whole device and port number

They were cut to eight bits before the check, so device or port 256 was
taken for number 0. The device settings written through /proc were stored
without a check, one entry past the table for any device but 0.

### Batch mode: check the input port and clear its state

Showing, hiding or disabling a port that was never set up read through
NULL between batch begin and end. A port whose two requests cancelled
each other out kept its batch state, and the next batch judged requests
by it.

### Report failures and return complete results

MI_DISP_GetPubAttr left the caller's structure alone and still returned
success until the device was enabled, and gave the old background colour
after it was changed. MI_DISP_SetVideoLayerAttr returned success when the
driver refused. MI_DISP_GetCurrentPts looked at the frame on the screen
before taking the lock that keeps it there.

### Release every device and layer

Disabling a device whose layer was still bound read through NULL while
freeing the layer. A layer that was never bound was dropped without being
freed, and as the driver has one, no layer could be created until reboot.
The same went for a device left open when the last user goes away, whose
interrupt handler then stayed registered. The driver also kept a pointer
to a freed device while a layer was still allocated.

### Check the panel list

A panel without m_ePanelTiming, or with an interface or timing number out
of range, was entered past the end of its row in the panel table. A
picture file shorter than when its size was read made the read loop run
for ever, and the settings were not freed when the list had no panel.

### Keep the colour matrix when a test pattern is set

The number of the pattern was stored as the colour matrix, so switching
the matrix back on afterwards selected the wrong one.

### Stop the device before its layers are freed

MI_DISP_Disable freed the channels and layers first and unregistered the
device last. The device's thread and the /proc readers still used them in
between, and the kernel stopped with "Semaphore may not initialized before
use".

Close the regions, free the interrupts and unregister the device first.
Release a layer that is still bound before its instance is destroyed, which
otherwise failed and leaked it. Report regions that could not be closed
instead of stopping the kernel.

## Frame buffer (`mi_fb`)

### Check the display layer attributes before using them

Setting the position took X from the Y value. An unsupported colour
format was stored in the device before it was rejected, and the next
call then returned with the device semaphore held. A buffer size of zero
or one larger than the frame buffer was accepted.

### Check the variable screen info

A virtual width of zero gave a line length of zero, which was then used
as a divisor, and a width smaller than the visible one gave a line too
short for the picture. The sums of offset and size could wrap. Panning
is checked against the sizes of the device, not those the caller sends.
After a change of the colour depth the horizontal offset was still
computed with the old one.

### Set the whole range of a colour map

The palette loop compared the index with the length, so a map that does
not start at 0 was set partly or not at all. A length or start outside
the 256 entries is now refused: a large length made the copy to the
device's map read past the end of the allocated one.

### Clean up when init or open fails

If the configuration could not be parsed the devices already created
stayed in the list, and the next client added more behind the end of the
array. A failed open left the colour map and the device registration
behind. Every open replaced one global parameter block for the proc
files and every close freed it, also for the other devices; it is static
now.

On exit all devices are closed before the first one is freed, since they
share state. With b_keep_bootlogo only the first device to pan was
initialised, now each one is. Suspend, resume and the colour map are
optional for a device type, the video path does not have them.

### GOP path: keep shared state valid until the last user

The table of GOP instances was freed with the first device, the others
could then not be shut down and their timing thread went on with a freed
device. When the init of a device fails its interrupt handler and thread
are released as well, and they are only stopped if they were started.
The thread is stopped before the GOP instance it uses goes away. A
window outside the screen is refused, its width became negative.

### Video path: handle a missing capability and early calls

If the target module has no capability yet, the alignments stayed zero
and were used as divisors. With b_keep_bootlogo a call before the first
pan waited on a queue that was not initialised, and closing the device
gave back a reference to mi_rgn it had never taken.

### Do not return MI error codes from open

fb_open and fb_release passed the MI error on, for example 0xa00a2008
when a layer has no hardware. That is not an errno: the kernel took it
for a file pointer, and open("/dev/fb0") crashed in do_sys_open.
SigmaStar's module does the same.

### Map only the frame buffer

mmap took any size, so a program with access to /dev/fb0 could map the
memory behind the frame buffer, the kernel's included. It also ignored
the offset and gave the first page instead. Both now follow the length
of the frame buffer.

### Report a bad ioctl pointer as an error

A failed copy_to_user returned the number of bytes left, which looks like
success to a caller that checks for a negative value.

## Audio modules (`mi_aio`, `mi_ai`, `mi_ao`)

### Fix the vendor's mistakes

- the attach call copied up to 1020 bytes from the application into an array of 32
- SetMute used the group number as an index before it was checked and returned with both locks held when a check failed
- the output task callbacks unlocked a mutex they had not taken while the device was stopped
- a failed attach left the DMA open, a failed configuration file left the device open and leaked the parsed file, and a channel stayed enabled when its port could not be enabled
- setting the same I2S configuration again was refused as busy when the slot count was not filled in
- the size of TriggerIntervalMs was given in bytes, so a longer list overwrote the variables behind it
- resume lost the use count of the I2S inputs
- dump files were closed twice after an error
- messages printed strings and numbers that were never passed, and the names of two interfaces were missing

### Fix the vendor's mistakes

- the byte count of a write was not compared with the size of the shared buffer, so the driver read past its end
- a start that kept failing during a write was repeated forever with the locks held; it gives up after three tries
- GetIfMute used the interface bit as an index and SetIfMute an index that was not checked
- GetLatency divided by zero on a closed device
- setting the same I2S configuration again was refused as busy when the slot count was not filled in
- the slot count of the configuration file was read from bSyncClock
- a failed open left the DMA open, a failed configuration file left the device open
- after a resume the pause flag was still set, mutes were lost and an I2S output behind the sample rate converter was not configured again
- a configuration file path without an end was read past its buffer

### Fix the vendor's mistakes

- a failed DMA open kept its memory and its interrupt, and closing a DMA
  that never opened freed an interrupt nobody had requested
- pausing or resuming a DMA without private data (direct or closed) used
  a NULL pointer
- clearing the interrupt of the input DMA waited for the bit of the output
  DMA
- the rate adjustment of the input DMA used the rate of the output DMA
- muting ECHO_A always failed because its second channel was not known
- a device tree without amp-pad made the driver switch pad 0 as amplifier
- a device tree without hpf-adc1-level turned the high-pass filter on at
  its highest cut-off and its /proc setting had no effect
- setting a device tree value from /proc overwrote the pointer of the keys
  that are arrays

### Start the timer when bUsedDmaInterrupt is off

With bUsedDmaInterrupt=false in modparam.json nothing woke the capture:
the DMA callbacks were not registered and no timer was started, only
stopped at close. Infinity6c, Mercury6 and Ifado start a sys timer of half
a period per channel group there.

Do the same in AttachIf, and stop and start it over suspend and resume.

### Keep a pause that comes during an underrun

MI_AO_Pause during an underrun returned success and did nothing, so the
next write restarted the device and played while it was paused.

Remember the pause: the hardware is already stopped, a write fills the
buffer without starting it, and MI_AO_Resume starts it when a period is
there or leaves the start to the next write. MI_AO_Start on a paused
device still returns BUSY, but no longer marks the device as not started.

### Refuse an I2S width other than 16 bit at once

The hardware layer has 16 bit only. A width of 32 (or 24) passed the
check, became -1 and was refused after the channel, format, clock and rate
registers had been written, which are partly shared by the receiver and
the transmitter: a refused MI_AO_SetI2sConfig changed a running capture.

Refuse it in the parameter check, and stop DRV_AUDIO_ConfigI2s before the
first register when the wire mode, master mode or width is not supported.

### Count a failed audio shutdown as done

When DRV_AUDIO_DeInit failed, the use count and the state of mi_ai and
mi_ao stayed as if the hardware was still set up. All its steps had run by
then, clocks and interrupts were off, and the next start skipped the
set-up. Drop the count and the state before the result is looked at, and
do not count below zero.

### Apply the high pass setting of the digital microphone

set_mic_hpf reported success for DMIC_A and ADC_CD but the setting was
dropped. The chip has one high pass filter, in front of the capture DMA,
and HAL_AUDIO_AiSetIfSampleRate already programs it from the ADC1 setting
for the digital microphone too, as Infinity6c names it (ADC1_DMIC_2CH).

Use that setting for DMIC_A_0_1. Return an error for ADC_CD and the other
digital microphone pairs, which the chip does not have.

### Check the ids in the debug queries

The DMA and I2S status queries used the given id as an array index. The
I2S page of mi_ao asks for transmitters 0 and 1 while the chip has one, and
read past the end of the I2S table; the page of mi_ai showed the
transmitter as receiver 1. A passthrough device is marked as running
without buffer data, which the DMA query followed.

Report an unknown id, or a DMA without buffer data, as not active.

### Print the function name in the messages

MI_SYS_PROC_FuncName returns a code address for %ps. These messages gave
it to %s and copied machine code into the kernel log.

## Debug module and the test module

### Check user input, free the right resources

Module, device, channel and port numbers from user space indexed arrays
unchecked; the exit path called DestroyChn with shifted arguments and lost
the module number, so a killed test left its channels behind; failed inits
leaked the device or asserted; the proc test printed an unterminated string.

### Sys part: common tables, allocator and cmdq files, commands

### Stop the monitor thread before the module is unloaded

A callback that is still registered when the module goes away kept the
debug_moniter thread and its timer running in freed code. Stop the timer,
wait for the thread and free the callbacks before the list is released.

### Wait for running proc commands before unloading

The kernel waits for callers of proc files that a module removes itself,
but the files under /proc/mi_modules belong to mi_sys and stay. A read or
write that is inside mi_debug during rmmod returned into freed module text.
Count the calls that mi_sys makes into mi_debug and let the exit path wait
until they are over.

## Libraries

### Report a thread that was not created, keep waiting after a signal, trylock busy is EBUSY

### Do not touch a channel destroyed while GetStream waits, DestroyDev reports its own result

### Do not hold the channel lock while MI_AI_Read waits, enabling twice keeps the buffers

### Input sizes of additional graphs from their own tensors

### Honour the stride everywhere and resize by area

### Report the tamper detector's status, check channels and attributes

- MI_OD: the result of the detector run is stored in s8OdStatus, a failed run
  drops the frame; the same for a failed MD run in foreground mode
- a started or stopped channel is not created a second time, invalid work modes
  are refused, the algorithm handle is released when creating a channel fails
- MI_VDF_SetChnAttr checks new MI_VG attributes before replacing the old ones and
  keeps the result buffer size
- frames per second are computed from the time that has really passed
- the /proc text cannot run past its buffer, the dump path is terminated
- MI_VDF_Uninit cannot hang when the proc thread has not mapped its memory yet

### Return the AI WDR model id and the error of the 3A call

### MI_VIF_DestroyDevGroup reports its own failure

### Add the 24 kHz modes and the JSON reader

SigmaStar's buffer size for 24 to 48 kHz is that of a conversion without
upsampling, so its channels overwrite each other. Ours is large enough.

### Refuse a stride that cannot work

A stride below the width made the library read past the picture, and one
above 65535 was cut to 16 bits.

### Make the limiter come back and honour the step size

The gain for a peak was computed from the already lowered signal as if
nothing had been lowered yet, so in a loud passage it jumped back to full
volume and clipped again. In the frame mode the way back was cut down to a
whole number, always 0: one loud frame lowered the mix until the next
Reset. The limit of a frame is now applied to that frame.

### Report howling of either stereo channel

The report for the second channel replaced the one for the first, so
howling in the left channel alone never lowered the volume. Say "howling"
when either channel starts and "clear" when no channel is left howling, and
always write the report, also while the suppressor is switched off.

### Fix the use of the beamformer gains and mode 5 settings

The gains were counted apart from the frames, so gains which start later or
a new delay left them at a wrong place of the ring, or past its end.

In filter mode 5 each IaaApc_Config multiplied the high-pass once more with
the gains of the last one, and neither the equaliser nor the high-pass could
be turned off again.

### Stop at the end of a frame when a stream is released

`MI_VENC_GetStream` stops at the end of a frame, also when the application has
room for more packs. `MI_VENC_ReleaseStream` went through all of them and gave
back old entries once more.

### Refuse a model that is cut off or points outside itself

A model file that ended too early was loaded as if it were complete. Of a model
in memory, two offsets were followed without comparing them with its size.

### Mute whole samples of 24 and 32 bits

With interleaved channels only the first two bytes of a sample were cleared.

### Refuse an exposure table with an F-number of 0

A table for the long, short or very short exposure with an F-number of 0
divided by zero and ended the program. It is an error now, as a sensor gain
of 0 already was.

### Keep running when the tuning tool disconnects

`libmi_iqserver` sent without `MSG_NOSIGNAL`. A tool that disconnected during an
answer ended the whole program with SIGPIPE.

### Give pictures back when they are not sent

If the tuning tool was gone before the answer, `libmi_iqserver` never returned
the pictures: a few times, and the camera had no frames or no memory left.
After a series that failed, its first picture stayed in the answer buffer.

### Do not let a tuning tool choose where the ISP writes

A client could send an address and then ask for the value of
`ID_API_CUS_ENABLE_ISP_OUT_IMAGE`: the ISP wrote its picture there. The server
refuses this id. It also refuses a custom command that is shorter than its
header, and lets the shell that it stopped for the serial port go on.

### Start the exposure again when a focus search is cut short

The autofocus stops the auto exposure while it searches. When the program paused
the autofocus or chose the one-shot algorithm during a search, the exposure stayed
frozen.

## Known and left unchanged

- The autofocus starts with a search range of 320 to 700, whatever range the lens
  driver gives, and scales one threshold again for every window. Both are
  SigmaStar's tuning.
- A tuning part without entries still divides by zero in a few places.
- `bAllFrameRateCtl` and the encoder's preload parameters have no effect.
- A JPEG picture that is stuck resets the whole JPEG device.
- The same sensor input is accepted in two groups.
- `FBIOSET_DISPLAYLAYER_ATTRIBUTES` returns 0 also for a value that it ignores.
- Loading a module reports success when its start has failed.
- In the overlay module a failed allocation of a few bytes still stops the
  kernel in some places.
