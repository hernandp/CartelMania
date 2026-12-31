# Text effect verification

Build Release x64, then run `tests\effects\check.cmd` from an x64 Visual
Studio Native Tools prompt. Set FXOBJ to the intermediate directory if
you used a custom IntDir. The harness links the application objects,
uses Arial and writes its results to `obj\effects`.

Run the harness with the argument `before` against the original Release
objects to capture `before.png` before rebuilding with the changes.
Run without arguments for `after.png`. The 34 rows show Plain,
Thick Outline, Italic, Blended, then Traced and Two Outline in Letters,
Words and Blended order, followed by Vibes, Two Layer, Three Layer and
Deep Layer, then Upper Left, Upper Right, Lower Right, Lower Left and
Shaded Block. The next six rows show Vanishing, Perspective and Zoom,
each in Up and Down order. Baseline Shadow, Rear Shadow and Fore Shadow
are followed by Wacky, Rolling, Staggered, Vertical, Accordion and
Balloon. Each row uses Arial Bold at 600 by 120 pixels.
Separate previews use Trace in traces.png and Outlines in outlines.png.

The checks round-trip the effect names and colors through version 1 XML. Two horizontal scans across
II verify stroke width, slant and merging. The contour tests repeat with
Tr below the crossbar. Two Outline checks use independent outer and inner
colors to distinguish the outer boundary from internal separators.

The layers.png preview uses the sample words and approximate bounding boxes
from the DOS recording. The tests sample both axes of a capital I to check
the five Vibes bands, the background gap and the layer offsets and order.
They also verify the saved color properties after reloading.

The blocks.png preview uses Block in Arial Bold. The block entries are checked at 198 and 396 pixels with a capital I. The checks
sample both axes for extrusion direction, proportional depth, face
position and shade order, then verify the saved names and colors.

The projections.png comparison uses Vanish, Perspective and Zoom. Up is
on the left and Down is on the right. A capital I at 400 by 200 and
800 by 400 checks direction, rear span near the top or bottom edge,
filled sides, open wireframes and color round trips.

The shadows.png preview uses Baseline, Rear and Fore.
The checks use a capital I at 800 by 300 and 1600 by 600 to test contact,
projection direction, overlap and separation after XML round trips.

The characters.png preview uses the four sample words from DOS. The tests
compare the original rendering with its XML round trip pixel by pixel.
They check tilt, alternating height, spacing and rotation with II III and LL.

The decorations.png preview uses ACCORDION and Balloon. The tests sample
alternating fold directions, face positions, balloon color order, highlights,
staggered strings and an empty word space at two sizes after XML reload.
They also check the Eye envelope and a whitespace-only line.

The picker check creates a hidden Effect window, captures picker.png and
checks all 34 DOS labels, positions and renderer mappings. The registry
and picker both contain exactly 34 entries.

The font weight test swaps bold and regular between lines in both file
versions and checks that older files without a Bold attribute load as
regular. The blended-pairs.png fixture uses Arial regular and bold.
It counts connected face regions in AV WA TA To. Each pair should form
one region, with four separate words overall.

## Version 1 migration

The four version1-*.cmania fixtures were saved by the previous renderers.
The harness opens both lines, saves as version 2, reopens and verifies the
new effects, directions and every saved color. migrated.png shows the
eight lines in fixture order, ending with an unchanged Solid line.
Two Outlines maps to Two Outline Letters. Rear Shadow and Fore Shadow map
to their DOS variants. Each old block maps to Shaded Block with a Direction
attribute. Files that need no conversion continue to use version 1.
Version 2 files require this loader. Keep the original if it is still
needed in an older release.

## Manual checks

- Set one line to bold and the other to regular. Save and reopen, check
  both Bold controls and compare the preview. Swap the weights and repeat.
- Apply Blended to AV WA TA To. Check that diagonal strokes touch without
  inner seams, that spaces remain open and that switching to Plain restores
  normal letter spacing. Compare both weights in print preview.

- Compare ACCORDION and Balloon at 26.5 and 29.5 seconds in the DOS clip.
  Check that each letter follows its panel slope. Look for alternating
  balloon heights, three repeating colors, knots, strings and highlights.
- Try wide letters, spaces and accents on Rectangle and Eye. Check the
  folds and the placement of letters inside balloons in print preview.
- Change each decoration color and reopen the saved document. Confirm
  Balloon Outline changes the body border. Its existing XML name is
  Balloon 4. Check both lines of a two-line layout.

- Compare Wacky, ROLLING, STAGGERED and VERTICAL at approximately 23.5,
  24, 24.5 and 25.5 seconds. Wacky repeats its five-letter pattern.
  Rolling starts upright and turns clockwise by 22.5 degrees per visible
  character. Staggered starts low. Vertical turns each character left
  while keeping the line horizontal and in reading order.
- Try mixed case, accented letters, multiple words and a line longer than
  16 letters. Spaces leave a gap without advancing the effect sequence.
  Switch between Rectangle and Eye and then return to Plain. Check that
  the original upright text is restored. Compare a saved and reopened
  banner with print preview, especially the placement of Wacky letters.

- Compare shadows.png with the DOS recording at 20.5, 21.5 and 22.5 seconds.
  Baseline touches the bottom of the face. Rear projects up-left with a
  small offset. Fore reflects down-right with a visible gap. Try gyp on
  Rectangle and Eye and check for clipping in the editor and print preview.
- Change face, shadow and both outline colors independently. Save and
  reopen all three. Check that the picker selects the original choice.
  New XML names are Baseline Shadow, Rear Shadow (DOS) and Fore Shadow (DOS).
  Older shadow documents should select the corresponding DOS row.
  Save as a copy and verify both lines again after reopening.
  Confirm the picker has exactly 34 entries from Plain through Balloon.
  Check that Two Outlines and the four Block Top/Bottom entries are absent.

- Open an older Solid document. Confirm Plain is selected, save a copy
  and verify the XML effect name remains Solid.
- Use Blend AaO8 in Arial Bold on a rectangle. Compare the four rows.
  Look for open counters, clear word spacing and no seams in Blended.
- Switch from Italic or Blended back to Plain. Check that the original
  spacing and upright letters return. Repeat on Eye and a two-line banner.
- Compare Trace and Trace Trace with the DOS previews at 5.0, 5.7 and
  6.2 seconds. Check for individual outlines in Letters, shared contours
  with distinct faces in Words and overlapping faces in Blended. Confirm
  that the background shows through the gap and words remain separate.
- Compare Outlines with the DOS previews at 6.9, 7.6 and 8.4 seconds.
  Use black outside, Yellow 4 Pure inside and a red face. Check separate
  borders in Letters, a shared border with yellow separators in Words
  and merged red faces in Blended. Check the hole in O and the dot on i.
- Open version1-0.cmania and check that Two Outline Letters is selected
  with the original face and outline colors.
- Compare Vibes at 9.2 seconds. Change each outline color and check that
  only its band changes. Check the counters and the gap on a dark background.
- Compare Two, Three and Deep at 9.8, 10.5 and 11.5 seconds. Verify the
  copies extend down and right without connecting sides. Check that Deep
  has the largest separation and only Three has a middle face. Change each
  layer and outline color, save and reopen. Repeat on a curved shape.
- Compare Block at 11.9, 12.5, 13.5, 14.0 and 14.5 seconds. Check the
  openings of B and o, the corners of k and the six upper-left bands of
  Shaded Block. Upper Right has a white face on white by default. Change
  its face color to see the full contour. Try a curved shape and verify
  the back edges stay within the banner when resizing.
- Open the remaining version 1 fixtures. Confirm Shaded Block preserves
  the original directions and six colors, including the custom Aqua shade
  in version1-2.cmania. Save copies and compare them in print preview.
- Compare projections to the recording at 15.5, 16.5, 17.5, 18.5,
  19.0 and 19.85 seconds. Check the centered Vanishing point, the
  half-size Perspective rear face and the quarter-size Zoom outline.
  Check that the wires show through the holes in Zoom but stay behind
  the solid faces. Repeat on Eye and a two-line banner.
- Change Sides or Wireframe independently of the face. Save and reopen
  each projection and check the direction and colors in print preview.
- Change the face and outline colors independently. Save, reopen and
  check the selection and colors on each line.
- Compare the editor and print preview at two banner widths. Check for
  clipped outlines and scaling differences at the edges and page joins.
