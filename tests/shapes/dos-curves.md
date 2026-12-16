# BannerMania DOS curve investigation

Run these optional diagnostics from the repository root with Node.js and a
local copy of the DOS executable. The script checks the file hash and reads
two data ranges. It never runs the executable. Neither Node.js nor the DOS
file is required for CartelMania or the existing shape tests.

```bat
node tests\shapes\dos-curves.cjs C:\apps\Dosbox\Banner\BANNER.EXE --compare
node tests\shapes\dos-curves.cjs C:\apps\Dosbox\Banner\BANNER.EXE
```

The second command prints JSON. Each of the 257 sample pairs is an
absolute [top, bottom] in units of 1/16384 of the banner height.

## How the curves are stored

The following offsets refer to the expanded MZ load image before relocation,
excluding the header. The two ranges used by the script are contiguous in
the original file as well. These offsets apply only to the checked build.

* At 0x5C20 the selector multiplies a nonzero DOS shape number by 26
  and adds 0x1AD6 in the data segment. Rectangle takes a separate path.
  Ribbon is record 21 at image offset 0x22DB8, file byte 125386.
* At 0x833C the program reads two six-word edges and a flag word.
  Each edge is (y0, x1, y1, x2, y2, y3). Divide y by 16384 and x by
  **256**, including when the stored value is 255. The outer x values
  are implicitly 0 and 1. Bits 0x04 and 0x08 select cubic upper
  and lower edges respectively. Otherwise the edge is linear between
  its endpoints. Bit 0x02 copies the upper edge to the lower one.
  Bit 0x01 uses its one's complement instead. Either override takes
  precedence over the lower control points. Normalization turns the
  complement into a negated displacement.
* At 0xDAFC the evaluator generates 361 points per cubic, including the
  endpoints. At file byte 118098 (image 0x1FAC0), all 359 interior
  weight pairs equal the rounded values of 65536 times (1-t)^3 and
  3t(1-t)^2 for t=i/360. Reading the same table backwards provides
  the remaining two terms. Sum the four products, add 32768 and take
  the high word for each coordinate.
* At 0x1076A the program samples the polyline at x=0,64,...,16384
  by linear interpolation with signed division truncated toward zero.
  Evaluating the cubic with t=x would miss the horizontal deformation.
* At 0x107D6 it subtracts the minimum upper ordinate from the upper
  samples and shifts the maximum lower ordinate to 16384. It stores
  the adjusted upper edge and the difference between the adjusted
  edges. The corresponding normalized mapping is top + y*(bottom-top).
  For CartelMania's additive ShapePath convention the offsets would be
  top and bottom-1, after dividing both edges by 16384.

## Findings

Ribbon uses x controls 80/256 and 176/256 on both edges. Kinky Ribbon
reverses them and moves the upper second and lower first y controls
from 1/2 to 3/4 and 1/4 respectively. Teardrop uses 129/256 and
255/256 with a reflected lower curve. Its endpoint span is 6/16384.

Over Paisley uses different first x controls (63 and 82). Under Paisley
uses different second controls (173 and 192). Rotating the sampled Over
outline by 180 degrees misses Under by up to 79/16384 of the height.
The minimum spans are 39 and 38 units respectively. Forcing closed
tips or mirroring one table changes the DOS result.

## Screenshot comparison

The diagnostic reads the measured samples for all 20 cubic styles from check.cpp.
It uses the existing horizontal bounds, interpolates the reconstructed
samples and fits one vertical scale and translation per screenshot by
least squares. The five initial styles are shown below in screenshot pixels.

| Shape | Points | Mean | Maximum |
|---|---:|---:|---:|
| Ribbon | 36 | 1.09 | 3.36 |
| Kinky Ribbon | 54 | 0.48 | 1.83 |
| Teardrop | 60 | 2.27 | 5.70 |
| Over Paisley | 48 | 2.41 | 5.43 |
| Under Paisley | 56 | 1.72 | 5.82 |

Over Paisley uses x=353..1982 and the visible upper edge of the last
stroke at y=395. The earlier midpoint estimate was y=409.
Teardrop uses the inclusive width of 1632 pixels from x=346 to 1977.
Ribbon uses the leading edge of the final enlarged pixel at x=1894.
The least-squares fit here minimizes squared error. The C++ screenshot
test uses fixed bounds of y=31..763 to keep every error within three
pixels. Its separate table checksum is independent of screenshot bounds.

This checks the reconstructed envelope against visible text. It does
not reproduce DOS font outlines, layout or rasterization. The C++ tests use fixed screenshot bounds and check the exact DOS table checksums separately.
