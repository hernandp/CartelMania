# Right Pennant verification

From the repository root in a Visual Studio Native Tools command prompt
with ATL installed, run the following once for x64 and once for x86.

```bat
tests\shapes\check.cmd obj\shapes\right-pennant.png
```

Omit the PNG argument for geometry checks without a font dependency.
The executable uses the production shape table and GDI+ path transformation.
It resolves all 16 original XML identifiers and checks five heights at
101 horizontal positions on an offset grid. After fitting, the expected
vertical coordinate is `x/2 + y*(1-x)`. The center stays at half height
and the two edges meet at the right.

For visual comparisons, run the command before and after a change using
different output filenames on the same machine. The fixture uses Impact,
256-unit text, black fill and an 816 by 355 fitted area. It reproduces the
solid path fit without launching the editor. Compare the taper and tip
against the local DOS reference in `docs/dos-shapes/right-pennant.png`.
Ignore glyph design, page guides and rasterization. Keep images untracked.

## Manual editor checklist

- [ ] Select Right Pennant with Cartelmania in Impact and Scale to Fit.
      Check the center tip, straight taper and unclipped edges against DOS.
- [ ] Try ABC, abc, and a long mixed-case line on short and wide banners.
- [ ] Check Solid, outline and shadow rendering in the editor and print preview.
- [ ] Open an existing Right Pennant document, save a copy and reopen it.
      Verify the selection, appearance and XML attribute `Shape="Right Pennant"`.
- [ ] Switch to Rectangle and Left Pennant and compare with their prior appearance.
