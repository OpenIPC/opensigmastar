# mhal: audio (infinity2m)

The audio part of `open_mhal.ko` (`MHAL_AUDIO_*`, below `mi_ai` and `mi_ao`) is
built from `kernel/infinity2m/mhal/aio`: DMA rings and their interrupt, I2S,
ADC/DAC, digital microphones, gains and pad selection. `drv_audio*.c` and
`mhal_audio.c` are the common layer, `hal_audio*.c` the infinity2m registers.
It does what the aio directory of the 2020-03 NVR SDK's `mhal.ko` does.

## How it was checked

- Before the bugs below were fixed: compiled with SigmaStar's compiler (GCC
  8.2.1) and options, 146 of the 154
  functions give the same machine code as the SDK's module. The other eight do
  the same with other registers or another order of blocks:
  `_AudDmaRdCopyN16` and `_AudDmaWrCopyN16` were shown equal instruction by
  instruction, `HalAudSetPadMux`, `HalAudOsApiPreSetAllPadmux`,
  `HalAudAtopSetAdcGain`, `HalAudAtopMicAmpGain` and `HalAudDmaWrConfigMch` gave
  the same register accesses and results in a CPU emulator with random inputs,
  and `_AudDmaRdCopyI16` differs in the operand order of one comparison.
- The tables (`hal_audio_config.c`: devices, muxes, device tree names) and the
  other data have the same content; the 31 exports are the same.
- In QEMU, with the release compiler, playback and capture (mono, stereo, all
  devices, gains, resampling, a known signal at the input) give the same files
  with both modules, and every register of the audio engine gets the same values
  in the same order. The I2S and digital microphone paths need other hardware
  and were not run there.
- With the fixes, the other functions still give the same machine code, and the
  tests in QEMU the same results.

## Bugs of the original

Worth fixing:

- `drv_audio.c`, `DrvAudOpenDma`: a failure after the allocation (interrupt
  refused, unknown sample rate) returns without freeing the memory or the
  interrupt, and the state stays "set up": the next open allocates and requests
  them a second time. Reached with a rate the table does not have.
  After one close a handler without data was left, a null read at the next
  interrupt. **Fixed**.
- `drv_audio.c`, `DrvAudGetBufCurrDataLen`: uses the channel's data without
  asking whether the channel is open; on a closed one it reads through a null
  pointer. **Fixed**: an error is returned.
- `hal_audio.c`, `HalAudDigMicEnable`: ignores its argument and always writes 0
  to the same bit: closing the device does not stop the digital microphones.
  Kept, because the value for "off" is not known, two input devices share the
  bit, and closing takes the pads away from the microphones already.
- `drv_audio.c`, `_AudDmaRdCopyI32`, `_AudDmaRdCopyN32`, `_AudDmaWrCopyN32`: empty
  functions that report success. 32 bit playback, which
  `MHAL_AUDIO_ConfigPcmOut` accepts, plays what is in the buffer: silence.
  **Fixed**: 32 bit playback is refused with the error for a wrong bit width, as
  recording was. No register for the width of the playback DMA is known. `mi_ao`
  offers 16 bits only.

Harmless in practice, kept unless marked:

- `drv_audio.c`, `DrvAudReadPcm`: the time of the waiting data is computed in 32
  bits and wrong above 4294 frames; the only caller drops the time stamp.
- `hal_audio.c`, `HalAudDmaSetPhyAddr`, `HalAudDmaClearInt`, `HalAudDmaReset` and
  others: an unknown channel is printed, then success is returned.
  `HalAudDmaSetPhyAddr` prints the buffer size where the text says channel.
- `hal_audio.c`, `HalAudDpgaSetGain`: a wrong channel number is printed and the
  register written back unchanged.
- `hal_audio.c`, `HalAudI2sSetWireMode`: says that 6 wires are not supported and
  returns success. The TDM settings from the device tree are stored, or not even
  that, and never written to a register.
- `hal_audio.c`, `_HalAudSysInit`: register 0x15031D is written twice, the
  second time surely in place of 0x15032D.
- `mhal_audio.c`: negative device numbers are not refused.
  `MHAL_AUDIO_IsPcmInXrun` and `MHAL_AUDIO_IsPcmOutXrun` return 255, which reads as
  true, for an unknown device.

## Newer SigmaStar versions

Compared with the SDK of 2020-12 and with SigmaStar's modules of 2022/2023.

Taken:

- `MHAL_AUDIO_SetGainOutFading(dev, gain, channel, fading)`, 2020-12: how fast a
  new gain is reached. There it is a fourth argument of `MHAL_AUDIO_SetGainOut`,
  which keeps its three here.
- the DMA interrupt of 2022/2023: a boundary flag counts only when its interrupt
  is enabled (before, a writer could sleep for five seconds after an underrun),
  an interrupt that fits no state is switched off and the waiting program woken,
  both interrupts are off after the load, flags of the run before are cleared at
  the first read too.
- the analog part stays off while it is set up. The registers after the set-up
  are the same.

Not taken:

- register 0x103410 = 3 at the start: nothing clears it later, its meaning is not
  known, all other SigmaStar sources write 0. It may belong to one board.
- no I2S TDM settings from the device tree, no pads through the GPIO driver: both
  are newer in ours.
- 32 bit playback: accepted there, but the copy function is empty. Ours refuses it.
- asking a closed channel for its data, and a failed open: theirs stops or leaves
  the channel half open.

The interrupt was run in the CPU emulator with 350 random states and flags next to
the module of 2022/2023: same registers, states and wake-ups.
