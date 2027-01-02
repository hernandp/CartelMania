# BannerMania Color Sets for CartelMania 0.8

The DOS program stores **134 named Color Sets**. A set number selects a row
in one of eight tables. The active effect determines the table and the
meaning of each position in the row. A single value per named property
would lose information. For example, 54 of the 134 sets give Plain and
Balloon different Face colors.

## Menu order

These are descriptive ranges in the ordered list. The ranges alone do
not establish a submenu hierarchy. Numbers here start at 1.

| Entries | Contents |
| --- | --- |
| 1–6 | White through Black, including four gray choices |
| 7–15 | Nine combinations of White, Gray and Black |
| 16–18 | Horizontals, Slashes, Verticals |
| 19–25 | Purple, Blue, Green, Yellow, Orange, Magenta, Red |
| 26–32 | The same seven hues in the Wow series |
| 33–102 | Seven variations each of Striking, Natural, Exciting, Tranquil, Cool, Warm, Dynamic, Serene, Young and Surprise |
| 103–134 | 32 occasion sets from Valentine's Day through New Year's, including New Baby and Christmas |

The menu also has a custom state. The executable contains both 18-entry
and 134-entry search paths. The first 18 use only grayscale and pattern
indices. The exact device settings that select each path need a DOS check.

## How effects share tables

Each row begins with Background and Background Outline. The width includes
those two positions. Offsets below are hexadecimal file offsets in the
examined BANNER.EXE. Table letters are labels for this report.

| Table | Start | Width | Effects | Remaining positions in order |
| --- | --- | ---: | --- | --- |
| A | 14EE6 | 4 | Plain, Thick Outline, Italic, Blended, all three Traced effects, Wacky, Rolling, Staggered, Vertical | Face, Face Outline or Trace |
| B | 150FE | 5 | All three Two Outline effects | Face, Outer Outline, Inner Outline |
| C | 1539C | 8 | Vibes | Face, Outermost Outline, Outlines 2–4, Innermost Outline |
| D | 157CC | 8 | Three Layer | Front, Middle, Back, each followed by its outline |
| E | 15BFC | 6 | Two Layer, Deep Layer, four directional blocks, all three shadows, Accordion | Two pairs of fill and outline. The first pair is Front Face or Face. The second is Back Face, Sides, Shadow or Accordion |
| F | 15F20 | 11 | Shaded Block | Face, Face Outline, Shades 1–6, Side Outlines |
| G | 164E2 | 5 | Vanishing, Perspective and Zoom in both directions | Face, Face Outline, Receding Lines/Surfaces |
| H | 16780 | 11 | Balloon | Face, Face Outline, Balloons 1–3, Balloon Outline, String, Highlight, Highlight Outline |

Every table has 134 distinct rows. All 7,772 entries are one-byte
indices into a 72-color list (0–71). The widths total 58 positions per
set across the eight tables. These include repeated roles.

### Examples

| Set | Effect | Background | Face | Other colors |
| --- | --- | --- | --- | --- |
| Purple (19) | Plain | White | Purple 5 pure | Black face outline |
| Purple (19) | Balloon | White | Black | Purple 5 pure, Violet and Night Sky balloons |
| Christmas 1 (129) | Plain | Red | Green 5 pure | White face outline |
| Christmas 1 (129) | Balloon | White | Green 5 pure | Three red balloons |

## Per-line behavior

The built-in help describes F3 for selecting line 1, line 2 or both.
F4 applies the highlighted set to the other line. In the individual
color menu, F4 instead copies one surface. F7 toggles undo/redo within
the menu. These shortcuts are documented in the original help.

The code compares the active colors with table records to recover a
set index. A match carries the index into the new effect. A failed search
returns −1. The effect-change path then seeds the destination with
zero-based row 4 and calls a separate routine that transfers colors
between layouts. The two lines have separate buffers and search results.

## Custom colors when switching effects

For 0.8, follow the DOS transfer rules. The table below records the
results of simulating the instructions at image offsets 0x1022A–0x1039D
for all 64 layout pairs. This is an isolated instruction simulation.
In DOSBox-X, selecting Purple on Plain produced a purple face. Switching
to Balloon kept Purple selected and produced a black face. Changing the
background to 12.5% Gray put the custom entry first. Switching to Shaded
Block retained the custom state and produced three visible color bands.
The other transitions were checked by simulation.

Read down the left for the **destination** and across the top for the
**source**. Each letter means copy that source slot in order, with a
for the first slot through k for the eleventh. Digits are literal DOS
color indices, including 0 for white and 6 for black. The first four
slots always transfer. Their meanings can change between effects.

| To / From | A | B | C | D | E | F | G | H |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A | abcd | abcd | abcd | abcd | abcd | abcd | abcd | abcd |
| B | abcd1 | abcde | abcde | abcde | abcde | abcde | abcde | abcde |
| C | abcd0660 | abcde6e6 | abcdefgh | abcdefef | abcdefef | abcdekek | abcde6e6 | abcdeheh |
| D | abcd5060 | abcde660 | abcdef60 | abcdefgh | abcdef60 | abcdekhk | abcde660 | abcdehfh |
| E | abcd66 | abcde6 | abcdef | abcdef | abcdef | abcdek | abcde6 | abcdeh |
| F | abcd6543210 | abcdeeeeee6 | abcdeeeeeef | abcdeeegggf | abcdeeeeeef | abcdefghijk | abcdeeeeee6 | abcdeeffggh |
| G | abcd6 | abcde | abcde | abcde | abcde | abcde | abcde | abcde |
| H | abcd4236606 | abcdeee6606 | abcdeeef606 | abcdeg3f606 | abcdeeef606 | abcdegik606 | abcdeee6606 | abcdefghijk |

Apply these branches only after excluding same-layout copies and
transfers involving A. Both cases return early.

- Into B, replace a white fourth slot with black.
- Into G, leave the fifth slot at black if source slot e is white.
- Into H, change the seeded black string to white if the background is black.

For example, Shaded Block to Balloon uses shades 1, 3 and 5 for the
three balloons and the side outline for the balloon outline. Returning
to Shaded Block repeats each balloon color twice. The original shades
2, 4 and 6 can be lost. Plain to Balloon takes the early return, so a
black background can still have a black string. Test this separately.

For a DOS comparison, start with a named set and check that switching
effects selects the same row. Then change one surface to make a custom
combination. Check the two transitions above, the white-slot exceptions,
and a same-layout change such as a directional block to Accordion.
Repeat with two different lines and inspect the unselected line.

## Evidence and reproducibility

Examined the 135,296-byte DOS executable with SHA-256
`3bf40cbaccc461e26d390b5e707888b92a60feaf8c6e0fc4bbd3060eca7637bc`.
The results come from static analysis. The original files were read
in place. No executable or palette dump is included.

- File offsets 0x13817–0x13F55 contain surface labels. The 34 words at
  0x13F61 give surface counts in effect order. The custom label starts
  at 0x14351. The first and last preset names start at 0x14375 and 0x14ECE.
- Reconstruct the EXEPACK load image in memory using the backward literal
  and fill runs, excluding the 0x200-byte MZ header. The following offsets
  are relative to that image before relocation.
- At 0x2184C, eight six-byte descriptors each hold a 16-bit offset,
  segment and row width. The common segment is 0x1520. The first row
  starts at 0x16A42. The bytes through 0x1889D match file offsets
  0x14EE6 through 0x16D41 exactly.
- At 0x21906, 34 little-endian words point to descriptors relative to
  the data segment. Subtract 0x078C and divide by six for the zero-based
  table number. Equal widths alone cannot distinguish B from G or F from H.
- Around 0x103E3 the program multiplies the row number by the width,
  copies the selected bytes into word slots and clears unused slots up
  to 11. At 0x10450 it searches by comparing those slots with rows.
  See 0x1001A and 0x104CC for the old and new effect handling.
- ELENCO.SIG and MOT.SIG contain banner text. Neither is needed to
  reconstruct the built-in tables. BANNER.PRL contains printer names,
  BANNER.PRD contains printer commands and BANNER.CFG names a printer.
  The SIG serialization format remains unverified.

## CartelMania 0.8 verification

The picker matches each line's saved color properties against its effect
layout. The existing XML stores those colors. An exact match restores
the preset name. Other combinations show Custom.

Run `tests/effects/check.cmd` after building Release x64. It checks all
4,556 preset applications, the 64 layout pairs, picker controls and a
mixed named/custom XML round trip. In `obj/effects/color-sets.png`, the
left column shows the default Blue set and the right shows Purple for Plain, Vibes,
Shaded Block and Balloon.

Manual checks for the Color Selection window:

1. Choose Purple on Plain. Switch to Shaded Block and check that
   Shade 1 through Shade 6 show Purple 1 through Purple 6.
2. Select Equal Lines, enable Apply to both lines and choose Green Wow.
   Check the green extrusion on Shaded Block and green letters on a
   black background on Plain in Print Preview.
3. Edit one line's face. Check that the other line keeps its colors.
   Restore the original value and confirm the preset name returns.
4. Switch to Single Line. Check that the checkbox disappears and all
   eleven Balloon properties fit in the window.
