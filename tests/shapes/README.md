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

All 27 styles have a checksum of the 257 normalized edge pairs from
[the DOS diagnostic](dos-curves.md). Rectangle bypasses the table and
uses zero displacement. Pennants, flags and slashes have straight edges.
Slash Up and Down use a rise or drop of 3/8 of the full envelope height,
leaving 5/8 for the letters. Only the pennants close completely.

The four tapers, arches, waves, concave and convex styles and Eye use
the DOS cubic control points. Taper Up and Down bend the baseline.
Taper Left and Right reflect the top edge. Arches and waves use the
same curve on both edges to preserve vertical spans. The test checks
the interpolation of the table independently of the screenshot fit.

The screenshot tests retain the measured columns and fit a vertical
scale and offset to the new envelopes. For Double Concave the upper
limit is five pixels and the baseline limit is 3.5 (previously three).
Eye uses five pixels (previously four). These allow for the differences
between the recovered curves and the previous screenshot approximations.
The table checksum has no tolerance.

Ribbon uses two cubic edges from DOS record 21. The test checks a checksum
of all 257 upper/lower pairs from [the DOS reconstruction](dos-curves.md)
and checks interpolation between samples. The DOS text spans x=430..1897.
The last enlarged pixel occupies x=1894..1897, so the fixture measures
between column starts at 430 and 1894. Using a fitted vertical range of
y=31..763, nine upper and 27 lower samples must agree within three pixels.

Over Paisley uses both cubic edges of DOS record 25. The checksum
covers 257 sample pairs, including a span of 39/16384 at each tip.
The screenshot fixture uses x=353 within the first pixel block
(351..354) and x=1982 at the right edge. Their visible tops are
y=767 and y=395. With fitted bounds y=21..765 the test checks
16 upper and 32 lower samples within six pixels.

Under Paisley uses the two cubic edges of DOS record 26. The checksum
covers 257 pairs, including a span of 38/16384 at both tips. The second
x controls are 173/256 on top and 192/256 on the bottom. With screenshot
bounds x=346..1977 and fitted y=27..762, the test checks 14 upper and
42 lower samples within seven pixels.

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
