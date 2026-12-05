# PCB fabrication export

[FAB_GERBERS_FINAL.zip](FAB_GERBERS_FINAL.zip) is the reported fabrication package used for the assembled prototype. The archive was checked for extraction errors and contains the following files in the FAB_GERBERS_FINAL folder:

| File | Purpose |
| --- | --- |
| CapPad-BoardOutLine.gm1 | Board profile |
| CapPad-TopLayer.gtl | Top copper |
| CapPad-BottomLayer.gbl | Bottom copper |
| CapPad-TopSolderMaskLayer.gts | Top solder mask |
| CapPad-BottomSolderMaskLayer.gbs | Bottom solder mask |
| CapPad-TopSilkLayer.gto | Top silkscreen |
| CapPad-BottomSilkLayer.gbo | Bottom silkscreen |
| CapPad-TopPasteMaskLayer.gtp | Top paste |
| CapPad.drl | Excellon drill |
| CapPad-job.gbrjob | Gerber job metadata |

Job metadata: KiCad Pcbnew 10.0.8, exported 2026-11-11 01:37:11 +05:30; two copper layers, FR4, nominal dimensions 22.352 × 17.645 mm, nominal thickness 1.6 mm. These are export values, not physical measurements.

SHA-256:

```text
bed9c1ec9e1c7773030571efdbc190c13da8e5b19ab74878903c41be1203be14
```

Editable KiCad sources, BOM, assembly drawings and pick-and-place data are not included. The archive has not been independently matched to the physical board or manufacturer specifications. Check the design revision, ERC/DRC, stack-up, hole sizes and fabrication requirements before ordering again.

Fabrication outputs do not establish the safety of an intraoral enclosure, battery isolation or biocompatibility.
