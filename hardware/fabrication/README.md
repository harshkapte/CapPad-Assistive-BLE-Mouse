# PCB fabrication export

`FAB_GERBERS_FINAL.zip` is the Gerber and drill package supplied for the CapPad PCB used in the assembled prototype, according to the project builder. The original archive has been inspected and is now uploaded here as [`FAB_GERBERS_FINAL.zip`](FAB_GERBERS_FINAL.zip). The inventory below documents the supplied export.

## Archive contents

The ZIP was checked for extraction errors and contains ten files inside a `FAB_GERBERS_FINAL/` folder:

| File | Purpose |
| --- | --- |
| `CapPad-BoardOutLine.gm1` | Board profile |
| `CapPad-TopLayer.gtl` | Top copper |
| `CapPad-BottomLayer.gbl` | Bottom copper |
| `CapPad-TopSolderMaskLayer.gts` | Top solder mask |
| `CapPad-BottomSolderMaskLayer.gbs` | Bottom solder mask |
| `CapPad-TopSilkLayer.gto` | Top silkscreen |
| `CapPad-BottomSilkLayer.gbo` | Bottom silkscreen |
| `CapPad-TopPasteMaskLayer.gtp` | Top paste |
| `CapPad.drl` | Excellon drill file |
| `CapPad-job.gbrjob` | Gerber job and stack-up metadata |

The `.gbrjob` metadata identifies **KiCad Pcbnew 10.0.8**, creation timestamp **2026-11-11 01:37:11 +05:30**, a **two-copper-layer** board, and nominal job-file dimensions **22.352 × 17.645 mm** with **1.6 mm** overall thickness. These values come from the exported job metadata, not from caliper measurement of the manufactured PCB. Material stack-up in the job file specifies FR4.

Archive SHA-256 (for reproducible identification):

```text
bed9c1ec9e1c7773030571efdbc190c13da8e5b19ab74878903c41be1203be14
```

## What this does and doesn't verify

The archive opens cleanly, and it contains recognizable top/bottom Gerber layers plus a drill file. The project builder reports this as the PCB export used for the functional prototype. It has **not** independently been compared with the final physical board, editable KiCad layout, manufacturer stack-up, hole sizes, or design-rule checks.

There is no BOM, assembly drawing, pick-and-place file, or editable schematic/PCB project in this archive. Some manufacturing services require additional data. The CAD-to-assembly correspondence, current revisions, ERC/DRC, and fabrication requirements must be reviewed before re-ordering.

**Safety:** Fabrication files and a successful cursor-control demonstration do not establish safe intraoral enclosure, battery isolation, or biocompatibility.
