# Right and Left Pennant verification

From the repository root in a Visual Studio Native Tools command prompt
with ATL installed, run the following once for x64 and once for x86.

```bat
tests\shapes\check.cmd obj\shapes\right-pennant.png obj\shapes\left-pennant.png
```

Omit both PNG arguments for geometry checks without a font dependency.
With one filename, only Right Pennant is rendered. Both shapes are always tested.
The executable uses the production shape table and GDI+ path transformation.
It resolves all 16 original XML identifiers and checks five heights at
101 horizontal positions on an offset grid. After fitting, the expected
vertical coordinate is `x/2 + y*(1-x)` for Right Pennant and
`(1-x)/2 + y*x` for Left Pennant. The center stays at half height
and the two edges meet at the named end. Text reads left to right in both.

For visual comparisons, run the command before and after a change using
different output filenames on the same machine. The fixture uses Impact,
256-unit text, black fill and an 816 by 355 fitted area. It reproduces the
solid path fit without launching the editor. Compare the taper and tip
against the corresponding local DOS reference under `docs/dos-shapes/`.
Ignore glyph design, page guides and rasterization. Keep images untracked.

## Manual editor checklist

- [ ] Select each pennant with Cartelmania in Impact and Scale to Fit.
      Check the center tip, straight taper and unclipped edges against DOS.
- [ ] Try ABC, abc, and a long mixed-case line on short and wide banners.
- [ ] Check Solid, outline and shadow rendering in the editor and print preview.
- [ ] Open an existing document for each pennant, save a copy and reopen it.
      Verify selection, appearance and `Shape="Left Pennant"` or `Shape="Right Pennant"`.
- [ ] Switch to Rectangle and compare with its prior appearance.
