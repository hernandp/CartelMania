# CartelMania shape verification

From the repository root in a Visual Studio Native Tools command prompt
with ATL installed, run the following once for x64 and once for x86.

```bat
tests\shapes\check.cmd obj\shapes\right-pennant.png obj\shapes\left-pennant.png obj\shapes\right-flag.png obj\shapes\left-flag.png obj\shapes\slash-up.png obj\shapes\slash-down.png obj\shapes\taper-up.png obj\shapes\taper-down.png obj\shapes\taper-left.png obj\shapes\taper-right.png obj\shapes\arch-down.png obj\shapes\arch-up.png obj\shapes\advancing-wave.png obj\shapes\receding-wave.png obj\shapes\ribbon.png obj\shapes\rectangle.png obj\shapes\concave-up.png obj\shapes\concave-down.png obj\shapes\convex-up.png obj\shapes\convex-down.png obj\shapes\double-concave.png obj\shapes\double-convex.png obj\shapes\eye.png obj\shapes\over-paisley.png obj\shapes\under-paisley.png obj\shapes\teardrop.png obj\shapes\kinky-ribbon.png
```

Omit PNG arguments for geometry checks without a font dependency.
Trailing filenames are optional. All 27 shapes are always tested.
The executable uses the production shape table and GDI+ path transformation.
It resolves all 27 XML identifiers and checks five heights at
101 horizontal positions on an offset grid. After fitting, the expected
vertical coordinate is `x/2 + y*(1-x)` for Right Pennant and
`(1-x)/2 + y*x` for Left Pennant. The center stays at half height
and the two edges meet at the named end. Text reads left to right in both.

Right Flag keeps a centered vertical span of `1 - 0.75*x`. In the DOS
reference the C spans about 707 pixels at x=442 and the i spans 258
including its dot at x=1768. Extrapolating linearly across the text
from x=351 to x=1982 gives about 738 and 186 pixels at the ends.
This suggests a 1/4 height ratio, with the right edge from 37.5% to 62.5%.

Left Flag keeps a centered vertical span of `0.25 + 0.75*x`. Its DOS
reference shows a 223-pixel C at x=460 and a 677-pixel i at x=1819.
Extrapolating across x=351 to x=1982 gives about 187 and 731 pixels,
consistent with a quarter-height left edge centered at 50%.

Slash Up preserves vertical spans. In the DOS reference the l at x=1104
spans y=175..634 and the i at x=1819 spans y=52..511 including its dot.
Both rise by 123 pixels over 715 horizontal pixels. Across the 1632-pixel
text width this gives a rise of about 281 pixels, or 61% of the 460-pixel
letter height. After fitting the grid, the expected vertical coordinate
is `(y + 0.61*(1-x)) / 1.61`.

In Slash Down the l at x=1158 spans y=164..621 and the i at x=1819
spans y=279..735. The baseline drops 114 pixels over 661 horizontal
pixels, or about 281 pixels across the 1632-pixel text width. This is
approximately 61% of the letter height. The fitted grid follows
`(y + 0.61*x) / 1.61`.

Taper Up holds the top edge fixed. The DOS text spans x=397..1938.
The rightmost full-height stem spans y=23..391, giving a 369-pixel
height at the narrow end. The fitted lower displacement starts at one
such height and approaches zero at the right. The test checks seven
measured baseline positions within three pixels to allow for DOS pixel steps.

Taper Down mirrors that curve horizontally. The DOS reference has the
same text width and a narrow-end baseline at y=394. Nine stem samples
check the gradual drop on the left and the steeper drop on the right
with the same three-pixel tolerance.

Taper Left expands symmetrically about y=393 across x=528..1803.
The C is about 280 pixels tall. Extrapolating the curved edges to the
right gives an estimated full height of 728 pixels, so the narrow end
retains about 38.5%. Six columns through the C, l and i check both
edges within five DOS pixels, allowing for glyph curvature and pixel steps.

Taper Right mirrors the curve about the horizontal midpoint of the text.
Its DOS reference spans x=531..1806 with a centerline near y=395.
Five columns through the C, l and i check both edges within five pixels.

Arch Down spans x=106..2227 in the DOS reference. The baseline drops
from y=617 at the right to y=757 at the center. The i including its dot
spans y=96..690 at x=1945, approximately 596 pixels. A symmetric quartic
curve fits the 140-pixel drop while preserving vertical spans. The test
checks 16 baseline samples with a three-pixel tolerance.

Arch Up reverses that displacement. Its DOS reference spans x=108..2229.
The baseline rises from y=758 near the right edge to y=621 near the center.
The fitted curve uses y=760 at the ends and y=620 at the center. The test
checks 16 independent Arch Up samples with the same three-pixel tolerance.

Advancing Wave spans x=60..2294 in the DOS reference. The baseline
swings from y=758 to y=650 around y=704. The i spans y=26..653 at
x=1997, giving a reference height of 627 pixels. The fitted curve
displaces both edges equally and crosses the neutral line at the ends
and midpoint. The test checks 20 baseline samples within three pixels.

Receding Wave reverses the vertical displacement. Its DOS reference
spans x=49..2283 with a crest at y=650 and a dip at y=758. The test
checks 20 independent baseline samples within three pixels.

Ribbon uses two cubic edges from DOS record 21. The test checks a checksum
of all 257 upper/lower pairs from [the DOS reconstruction](dos-curves.md)
and checks interpolation between samples. The DOS text spans x=430..1897.
The last enlarged pixel occupies x=1894..1897, so the fixture measures
between column starts at 430 and 1894. Using a fitted vertical range of
y=31..763, nine upper and 27 lower samples must agree within three pixels.

Rectangle keeps every normalized grid point in place after Scale to Fit.
The DOS text spans x=29..2304. The test checks 17 straight-stem baseline
samples at y=710, with the cap line at y=72. Rounded letters can overshoot.
The raw path doubles the source height before fitting. KeepAspect would
retain that stretch, but the application currently uses ScaleToFit.

Concave Up holds the top at y=27 across x=205..2132 in the DOS reference.
The baseline rises from y=755 at the ends to y=483 in the middle. The
test checks 21 baseline samples within three pixels and verifies that
the selector lists Concave Up immediately after the original 16 shapes.

Concave Down keeps the baseline level and mirrors the curve on the top.
The DOS text spans x=205..2132. The central stem starts at y=301..304,
so the test uses y=301.5 as the approximate center cap line and checks
13 samples across the t, l and i within three pixels.

Convex Up keeps the baseline level near y=753. The DOS text spans
x=30..2305. A symmetric curve fitted to the t, l and i rises from
an estimated y=292 at the ends to y=32 in the middle. The test checks
15 upper-edge samples within three pixels.

Convex Down keeps the top level at y=31. Across x=32..2307 the DOS
baseline drops from about y=482 at the ends to y=752 at the center.
The drop is 10 pixels deeper than the fitted Convex Up rise. The test
checks 23 baseline samples within three pixels.

Double Concave spans x=368..1955 in the DOS reference. Its center runs
from y=234 to y=555. Both edges expand outward by about 200 pixels at
the ends, keeping the centerline level. The test checks 10 upper-edge
samples within five pixels and 25 baseline samples within three pixels.

Double Convex spans x=27..2302 in the DOS reference. The fitted edges
extend 132 pixels above and below the end span of 456 pixels, reaching
720 pixels at the center. The test checks 13 upper-edge samples and
22 baseline samples within three pixels.

Eye spans x=303..2036 in the DOS reference. Two parabolas meet at
y=398 at both tips and open to y=26..757 at the center. The test
checks 12 upper and 20 lower edge samples within four DOS pixels.

Over Paisley spans x=351..1982. The left tip starts at y=769 and the
right tip is estimated at y=409, halfway up the final vertical stroke.
Both edges use a line between those tips plus x*sqrt(1-x) times a
polynomial fitted to the DOS silhouette. The upper curve between caps
is estimated from lowercase heights. The 400-pixel scale converts DOS
offsets to path units before fitting. The test checks 16 upper and 32
lower samples within six pixels, closed ends and ordered edges.

Under Paisley spans x=346..1977. Its rounded left end and upper-right
tip follow the Over Paisley outline rotated 180 degrees. The paired
edge heights sum to approximately 788 DOS pixels. The test checks the
rotation across the grid and compares 14 upper and 42 lower samples
within seven pixels. The curved C obscures the exact left endpoint.

Teardrop uses the upper cubic from DOS record 24 and reflects its
normalized displacement for the lower edge. The 257-pair checksum
includes the small span of 6/16384 at both tips. The screenshot spans
x=346..1977 inclusive (1632 pixels). With fitted bounds y=27..757,
the test checks 15 upper samples within six pixels and 45 lower
samples within nine. The final lowercase a obscures the exact endpoint.

Kinky Ribbon uses DOS record 22. Its horizontal controls are reversed
relative to Ribbon. Both shapes use the same 257-pair checksum and
interpolation checks, with a separate expected checksum for each.
The corrected screenshot spans x=5..611. With the envelope fitted to
y=5..187, all 12 upper and 42 lower samples must agree within three pixels.

For visual comparisons, run the command before and after a change using
different output filenames on the same machine. The fixture uses Impact,
256-unit text and black fill. The fitted area is 816 by 355 except for
Taper Left (712 by 355), Taper Right (725 by 355), Arch Down
(1072 by 355), Arch Up (1028 by 355), Advancing Wave (1070 by 355)
Receding Wave (1091 by 355), Ribbon (875 by 355), Rectangle
(1247 by 355), Concave Up (939 by 355), Concave Down (1015 by 355)
Convex Up (1104 by 355), Convex Down (1119 by 355), Double Concave (833 by 355),
Double Convex (1114 by 355), Eye (841 by 355), Over Paisley (822 by 355),
Under Paisley (787 by 355), Teardrop (793 by 355) and Kinky Ribbon
(1388 by 355), matching their
DOS text proportions. It reproduces the solid path fit without launching
the editor. Compare the taper and tip
against the corresponding local DOS reference under `docs/dos-shapes/`.
Ignore glyph design, page guides and rasterization. Keep images untracked.

## Manual editor checklist

- [ ] Open `kinky-ribbon.cmania`. Confirm Kinky Ribbon follows Teardrop.
      Compare with the corrected DOS capture and switch to Ribbon to
      check the difference in bend and letter height. Try repeated Hs
      and short and long mixed-case text at different widths. Check both
      ends for clipping. Save a copy and reopen it. Verify
      `Shape="Kinky Ribbon"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `teardrop.cmania` and select Teardrop after Under Paisley.
      Compare the thin left tail and rounded right end with DOS. Try short
      and long mixed-case text and repeated Hs at different widths. Check
      that the letters expand smoothly without inversion or clipping.
      Save a copy and reopen it. Verify `Shape="Teardrop"` on TopLine
      and `Shape="Rectangle"` on BottomLine.

- [ ] Open `under-paisley.cmania` and select Under Paisley after Over Paisley.
      Compare the rounded left end, low middle and thin upper-right tip
      against DOS. Try short and long mixed-case text and repeated Hs at
      different widths. Check for clipping and confirm letters stay upright.
      Save a copy and reopen it. Verify `Shape="Under Paisley"` on TopLine
      and `Shape="Rectangle"` on BottomLine.

- [ ] Open `over-paisley.cmania` and select Over Paisley after Eye.
      Compare the narrow lower-left tip, rising arch and rounded right
      end with the DOS capture. Try short and long mixed-case text and
      repeated Hs at different widths. Check for clipping or crossed edges.
      Save a copy and reopen it. Verify `Shape="Over Paisley"` on TopLine
      and `Shape="Rectangle"` on BottomLine.

- [ ] Open `eye.cmania`. Confirm Eye follows Double Convex in the selector.
      Compare with the DOS reference and try repeated Hs at different widths.
      Check that both ends taper to points without clipping or inversion.
      Save a copy and reopen it. Verify `Shape="Eye"` on TopLine and
      `Shape="Rectangle"` on BottomLine.

- [ ] Open `double-convex.cmania`. Confirm Double Convex follows Double Concave.
      With HHHHH, check that the middle H grows equally above and below the
      centerline and both ends are about 63% as tall. Save a copy and reopen
      it. Verify `Shape="Double Convex"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `double-concave.cmania`. Confirm Double Concave follows Convex Down.
      With HHHHH, check for equal end heights, a level centerline and a middle
      H about 45% as tall as the ends. Save a copy and reopen it. Check for
      `Shape="Double Concave"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `convex-down.cmania`. Confirm Convex Down follows Convex Up.
      With HHHHH, check for level tops and equal end heights about 63% of
      the center height. Save a copy and reopen it. Check for
      `Shape="Convex Down"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `convex-up.cmania`. Confirm Convex Up appears after Concave Down.
      With HHHHH, check for a level baseline and equal end heights about
      64% of the center height. Save a copy and reopen it. Check for
      `Shape="Convex Up"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `concave-down.cmania`. Confirm Concave Down appears after Concave Up.
      With HHHHH, check that the baseline stays level, both ends match and
      the middle H is about 63% as tall. Save a copy and reopen it. Check
      for `Shape="Concave Down"` on TopLine and `Shape="Rectangle"` on BottomLine.

- [ ] Open `concave-up.cmania`. Confirm Concave Up is selected after Ribbon.
      Switch between Rectangle and Concave Up using HHHHH. Check that the
      tops stay level and the middle H is about 63% as tall as the end Hs.
      Save a copy and reopen it. Verify `Shape="Concave Up"` on TopLine
      and `Shape="Rectangle"` on BottomLine.

- [ ] Select both pennants and both flags with Cartelmania in Impact and Scale to Fit.
      Check straight tapers and unclipped edges against DOS. Only pennants end
      in a point. Try HHHHH to see each flag's quarter-height edge on its named side.
- [ ] Try ABC, abc, and a long mixed-case line on short and wide banners.
- [ ] Compare Taper Up with the DOS reference using Cartelmania. With HHHHH,
      check that the tops align and the baseline rises quickly then levels
      off near half the original height on the right.
- [ ] Repeat with Taper Down. Check that the tops stay aligned, the left
      baseline starts nearly level and the rightmost letters grow downward.
- [ ] Select Taper Left. Check that the C stays open and readable and that
      HHHHH expands in both directions toward the right. Compare with Left
      Pennant, which should still end in a point on the left.
- [ ] Select Taper Right. Check that HHHHH narrows symmetrically toward
      the right and the final letters stay level and readable in Cartelmania.
- [ ] Compare Slash Up and Slash Down with their DOS references using Cartelmania.
      Check HHHHH for equal heights, vertical stems and parallel edges that
      rise for Slash Up and descend for Slash Down.
- [ ] Compare Arch Down with the DOS reference using Cartelmania. With HHHHH,
      check that both ends align, the center drops about 23.5% of a letter
      height and vertical strokes retain their height.
- [ ] Repeat with Arch Up. Check that the center rises by the same amount,
      both ends stay level with each other and the middle letters are unclipped.
- [ ] Compare Advancing Wave with the DOS reference using Cartelmania.
      With repeated Hs, check for a shallow dip near 18% of the width,
      a crest near 82%, level ends and equal stem heights.
- [ ] Repeat with Receding Wave. Check for a crest near 18% and a dip
      near 82%, with both ends aligned at the same height as the midpoint.
- [ ] Open `ribbon.cmania` and compare Ribbon with the DOS reference.
      Try short and long mixed-case text at different widths. With repeated
      Hs, check for taller letters at both ends, a slight dip across the
      middle and a smooth rise toward the right without clipping.
- [ ] Check Solid, outline and shadow rendering in the editor and print preview.
- [ ] Open an existing document for each shape, save a copy and reopen it.
      Verify selection, appearance and the exact English XML name (e.g. `Shape="Right Flag"`).
- [ ] Switch from Ribbon to Rectangle. Check that repeated Hs have level
      tops and bottoms, vertical stems and equal heights. Compare Cartelmania
      with the DOS reference and check for clipping on both ends.
