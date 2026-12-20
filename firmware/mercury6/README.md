# Mercury6 vendor data

Files SigmaStar's Mercury6 media stack reads at run time, taken from the
vendor firmware of an Anjoy MC-D80 (SSC359G, two GC5623). None of them can
be built from source here. Nothing in them belongs to one camera or its owner.

| File | What it is | Read by |
|------|------------|---------|
| `chagall.bin` | WAVE5 (CODEC40) encoder firmware, `CODEC40.23090516.I7a94b9e.03`, md5 `eb269c37…` | `mi_venc.ko fw_path=` (default `/config/venc_fw/chagall.bin`) |
| `isp_api.xml` | the Mercury6 (`Tiramisu`) ISP API description, version 1.2, for SigmaStar's IQ tool and `libmi_iqserver` | IQ tuning |
| `iqfile/imx307_api.bin`, `imx307_api_hdr.bin`, `imx415_api.bin`, `gc4023_day.bin`, `gc4023_night.bin` | ISP tuning in the Mercury6 API format (`23 03 65 6d`) | `MI_ISP_API_CmdLoadBinFile` |
| `iqfile/imx307_iqfile.bin`, `imx415_iqfile.bin` | the 3A/ISP base files (`01 39 64 db`); `imx307_iqfile.bin` is byte for byte the default IQ built into `mhal` (`drv_cam_iq.c`) | `mhal` (`iqfile<N>.bin` under its `isproot`) and `libcus3a`, whose AE dereferences NULL when the file is missing |
| `stitch/mc-d80/multi_ldc_bin_32.bin`, `mesh_table.bin` | the MC-D80's factory stitch and mesh tables (StarStitchTool), the same on every unit | `MI_LDC` stitching of the two sensors |

## Encoder firmware version

The 2021 encoder driver in this tree was built for firmware `21110510`
and refuses this build (`23090516`), and no Mercury6 firmware of that
build is published. Accepting this one is not enough: on an SSC359G the
firmware's own init then fails (`VPU init ... REASON CODE(00000010)`), so
the 2023 firmware needs the newer driver it was released with. Until the
driver here speaks it, `chagall.bin` is here for that work and for
SigmaStar's 2024 modules, not for this tree's `mi_venc`.

## Not here

- **No GC5623 tuning.** The MC-D80's firmware has none: its
  `/config/iqfile/iqfile0.bin`-`iqfile3.bin` link to `imx307_iqfile.bin`
  (SigmaStar's default), and the application loads no API file for the
  GC5623. Until one is made, the IMX307 pair is what a GC5623 board runs.
- **Per-unit stitch calibration.** Each MC-D80 also has its own
  calibrated tables on its data partition, which stitch better than the
  factory ones. They belong to that camera and are not published.
- The IPU firmware and detection models, and the audio echo canceller
  library, which nothing in this tree uses yet.
