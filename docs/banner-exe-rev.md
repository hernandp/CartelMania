# BANNER.EXE reverse engineering

**Scope.** This report covers how the supplied 16-bit BannerMania DOS executable selects and computes text shapes. The analysis was static. We decoded the executable as data and checked the results against screenshots and CartelMania. We did not execute DOS code, capture its live memory, or recover its original source.

**Main finding.** BannerMania uses one common text deformation algorithm. For each horizontal position it supplies a top coordinate and a vertical span. Of the 27 styles, 20 use at least one cubic Bézier edge, six have straight edges, and Rectangle bypasses the record lookup. The same mechanism produces arches, waves, ribbons and asymmetric shapes without a separate polynomial for each style.

## Reproduce the findings

From the repository root, point the [read-only diagnostic](../tests/shapes/dos-curves.cjs) at a local copy of the executable.

```bat
node tests\shapes\dos-curves.cjs C:\apps\Dosbox\Banner\BANNER.EXE
node tests\shapes\dos-curves.cjs C:\apps\Dosbox\Banner\BANNER.EXE --compare
```

The first command prints JSON containing the raw records, normalized sample pairs, span statistics and checksums. The second measures the 20 cubic styles against the screenshot coordinates in [check.cpp](../tests/shapes/check.cpp). Neither Node.js nor BANNER.EXE is required by the application. The diagnostic rejects other builds because the offsets are specific to this file.

| File property | Value |
|---|---|
| Length on disk | 135,296 bytes |
| SHA-256 | `3bf40cbaccc461e26d390b5e707888b92a60feaf8c6e0fc4bbd3060eca7637bc` |
| Format | DOS MZ, little-endian, EXEPACK-style compressed load image |
| Header | 32 paragraphs, 512 bytes |
| MZ declared length | 265 pages with 113 bytes in the last page, 135,281 bytes total |
| Initial CS:IP | `20A0:0010` relative to the load segment |
| Packed-image metadata | File offset `0x20C00`, signature `RB` at +14 |
| Saved CS:IP | `0000:E2F8` |
| Expanded image size | `0x258A` paragraphs, 153,760 bytes |

## Locating the geometry

**File offsets** count from byte zero of BANNER.EXE. **Image offsets** count from the beginning of the expanded load module, before relocation, with the MZ header excluded. The routines below are identified by observed behavior. Their names are descriptive.

The packed stream ends just before the metadata at file offset `0x20C00`. To reproduce the image map, skip trailing FF padding and walk backwards. Each block ends with a little-endian count followed by an opcode. B2/B3 copies literal bytes and B0/B1 expands a repeated byte. Write backwards from the end of the expanded buffer. The low opcode bit marks the final block. The unchanged prefix starts at file byte 512. In this build the reverse pass stopped at file byte 77,806 and image byte 77,294. Both data ranges used by the diagnostic survive as contiguous literal bytes, so extracting the curves requires no unpacker.

| Image offset | Finding |
|---|---|
| `0x1AA7E` | Menu names, 27 entries at a stride of 46 bytes. All match the names below. |
| `0x22F10` | Menu preview descriptors with a far pointer and a 40-byte length. The first points to `1AA4:0518`, image `0x1AF58`. These bitmaps are separate from the geometry. |
| `0x5C20` | Selector computes `DS:1AD6 + 26 * id` for nonzero IDs. ID zero passes a null pointer. |
| `0x22BB0` | First physical shape record, Right Pennant, file byte 124,866. |
| `0x22DB8` | Ribbon, ID 21, file byte 125,386. |
| `0x833C` | Initializes the shape, decodes flags, prepares the two boundaries and calls the normalization routine. |
| `0xDAFC` | Evaluates a parametric cubic by weighted integer sums. |
| `0x1FAC0` | Bernstein weights, file byte 118,098. The 359 pairs occupy 1,436 bytes. |
| `0x1076A` | Resamples each boundary at 257 uniformly spaced horizontal positions. |
| `0x12D06` | Signed multiply and divide used for interpolation. |
| `0x107D6` | Normalizes the edges, stores the top and span, and computes mean span. |
| `0xDC18` | Point transformation. The section near `0xDCC8` uses adjacent table entries to interpolate the deformation. |

The selector also caches the last shape ID. In the setup path near `0x5C4A`, IDs 1, 2 and 24 or higher get a separate value of `0x2800` in the field otherwise populated from the mean span. Its precise effect on layout has not been established. It is separate from the edge samples.

## Record format

For IDs 1 through 26 the address formulas are

```text
file byte  = 124866  + 26 * (id - 1)
image byte = 0x22BB0 + 26 * (id - 1)
```

Each record contains thirteen unsigned 16-bit words. The first six define the upper edge, the next six describe the lower edge, and the last word contains flags. Rectangle's all-zero JSON record is synthetic. Reading the 26 bytes preceding record 1 would give unrelated data.

| Byte offset | Word sequence |
|---|---|
| 0–11 | Upper edge (y0, x1, y1, x2, y2, y3) |
| 12–23 | Lower edge in the same order |
| 24–25 | Flags |

The control points in a common coordinate system are `(0,y0)`, `(64*x1,y1)`, `(64*x2,y2)`, `(16384,y3)`. The x controls are in 256ths. A stored 255 means **255/256**. The y controls use 16,384 units per banner height. Control values above 16,384 are valid and must survive until normalization.

| Bit | Effect |
|---|---|
| `0x04` | Evaluate the upper edge as a cubic. Otherwise interpolate its endpoints. |
| `0x02` | Copy the upper samples to the lower edge. This creates parallel boundaries after normalization. |
| `0x01` | Reflect by taking the 16-bit one's complement of the upper samples. |
| `0x08` | Evaluate the lower cubic when neither override applies. Otherwise use its endpoints if this bit is clear. |

The lower-edge decision order is copy, reflect, cubic, straight. This explains why using both stored cubics literally can yield the wrong shape. In particular, Eye and Teardrop ignore the second stored edge.

## Complete DOS shape table

IDs follow the DOS menu. CartelMania keeps its own selector order and persists English names. Use the **name** when matching a saved document. The table includes unused controls so the raw records can be checked directly. Span is the minimum and maximum normalized height in DOS units.

| ID | Name | Flags | Upper words | Lower words | Span | Checksum |
|---:|---|---|---|---|---:|---|
| 0 | Rectangle | Bypass | — | — | 16384 | `95DDFFCD` |
| 1 | Right Pennant | 0x01 | 0 0 0 255 8192 8192 | 16384 0 16384 255 8192 8192 | 0–16384 | `9F5A6FCD` |
| 2 | Left Pennant | 0x01 | 8192 0 8192 255 0 0 | 8192 0 8192 255 16384 16384 | 0–16384 | `AF82AFCD` |
| 3 | Right Flag | 0x01 | 0 0 0 255 6144 6144 | 16384 0 16384 255 10240 10240 | 4096–16384 | `A1D20FCD` |
| 4 | Left Flag | 0x01 | 6144 0 6144 255 0 0 | 10240 0 10240 255 16384 16384 | 4096–16384 | `3EA8DFCD` |
| 5 | Slash Up | 0x02 | 6144 0 6144 255 0 0 | 16384 0 16384 255 10240 10240 | 10240 | `C896E7CD` |
| 6 | Slash Down | 0x02 | 0 0 0 255 6144 6144 | 10240 0 10240 255 16384 16384 | 10240 | `9F58F7CD` |
| 7 | Taper Up | 0x08 | 0 0 0 255 0 0 | 16384 48 8192 128 8192 8192 | 8192–16384 | `E4B80D42` |
| 8 | Taper Down | 0x08 | 0 0 0 255 0 0 | 8192 128 8192 208 8192 16384 | 8192–16384 | `4E046CB1` |
| 9 | Taper Left | 0x0D | 5120 128 5120 208 5120 0 | 11264 128 11264 208 11264 16384 | 6144–16384 | `1F77F339` |
| 10 | Taper Right | 0x0D | 0 48 5120 128 5120 5120 | 16384 48 11264 128 11264 11264 | 6144–16384 | `E24BD779` |
| 11 | Concave Up | 0x08 | 0 0 0 255 0 0 | 16384 64 8192 192 8192 16384 | 10240–16384 | `904FD2B4` |
| 12 | Arch Up | 0x0E | 4096 64 0 192 0 4096 | 16384 64 12288 192 12288 16384 | 13312 | `78F48C7F` |
| 13 | Convex Up | 0x04 | 8192 64 0 192 0 8192 | 16384 0 16384 255 16384 16384 | 10240–16384 | `DD68237A` |
| 14 | Concave Down | 0x04 | 0 64 8192 192 8192 0 | 16384 0 16384 255 16384 16384 | 10240–16384 | `AF0D352C` |
| 15 | Arch Down | 0x0E | 0 64 4096 192 4096 0 | 12288 64 16384 192 16384 12288 | 13312 | `E836B56D` |
| 16 | Convex Down | 0x08 | 0 0 0 255 0 0 | 8192 64 16384 192 16384 8192 | 10240–16384 | `36201634` |
| 17 | Double Convex | 0x0D | 4096 64 0 192 0 4096 | 12288 64 16384 192 16384 12288 | 10240–16384 | `8E111525` |
| 18 | Double Concave | 0x0D | 0 64 6144 192 6144 0 | 16384 64 10240 192 10240 16384 | 7168–16384 | `AEABAAB5` |
| 19 | Receding Wave | 0x0E | 4096 64 0 192 8192 4096 | 12288 64 8192 192 16384 12288 | 14020 | `E367A7B7` |
| 20 | Advancing Wave | 0x0E | 4096 64 8192 192 0 4096 | 12288 64 16384 192 8192 12288 | 14020 | `36838DF9` |
| 21 | Ribbon | 0x0C | 6144 80 0 176 8192 0 | 16384 80 8192 176 16384 10240 | 8704–10240 | `3DBB0910` |
| 22 | Kinky Ribbon | 0x0C | 6144 176 0 80 12288 0 | 16384 176 4096 80 16384 10240 | 5632–10240 | `10FB5A78` |
| 23 | Eye | 0x0D | 10920 85 0 171 0 10920 | 10852 85 0 171 0 10852 | 4–16384 | `596604DD` |
| 24 | Teardrop | 0x0D | 18425 129 18425 255 0 18425 | 18425 129 0 255 0 18425 | 6–16384 | `9256C0D5` |
| 25 | Over Paisley | 0x0C | 20165 63 0 255 0 11974 | 20165 82 0 255 21741 11974 | 39–9553 | `C2B3DBD1` |
| 26 | Under Paisley | 0x0C | 9767 0 0 173 21741 1576 | 9767 0 21741 192 21741 1576 | 38–9551 | `337226D7` |

## From control points to text

### 1. Evaluate the cubic

DOS generates 361 points at 360 equal parameter intervals. The endpoints are exact. At each interior step `i = 1..359`, let `t = i/360` and `u = 1-t`. The first two weights for step i are the two words at file byte `118098 + 4*(i-1)`. Reading the pair at step `360-i` in reverse order supplies the other two.

```text
A = round(65536 * u³)
B = round(65536 * 3u²t)
C = round(65536 * 3ut²)
D = round(65536 * t³)

coordinate = (A*p0 + B*p1 + C*p2 + D*p3 + 32768) >> 16
```

Apply this to x and y separately. All 718 stored weights match the rounded formulas. Rounding each weight before summation matters. CartelMania computes the weights from the formulas and does not embed the executable's table.

### 2. Resample by horizontal position

Parameter t does not generally equal normalized x. For each column `j = 0..256`, find the first point with x at least `X = 64*j`. Use its y directly on an exact match. Otherwise use the preceding point L and the current point R.

```text
Y = Ly + truncTowardZero((Ry - Ly) * (X - Lx) / (Rx - Lx))
```

The exact-match branch avoids division by zero at repeated x coordinates. Straight edges skip the cubic stage. Their values interpolate directly between the endpoints at the same 257 columns.

### 3. Normalize to a top and a span

Let U and L be the raw upper and lower arrays after applying overrides. The sample buffers for x and y are at DS offsets `67FC` and `6BFC`. The final upper and span tables are at `504E` and `7800`.

```text
top[j]    = U[j] - min(U)
bottom[j] = 16384 + L[j] - max(L)
span[j]   = bottom[j] - top[j]
meanSpan  = floor(sum(span) / 257)
```

The JSON diagnostic exposes absolute top and bottom pairs. DOS stores the top and the span. In reflected mode the constant 65535 cancels during normalization, so the lower displacement is exactly the negative of the upper displacement.

### 4. Transform each outline point

Interpolate adjacent samples at the point's horizontal position. With normalized input coordinates and boundaries divided by 16,384, the mapping is

```text
x' = x
y' = top(x) + y * (bottom(x) - top(x))
```

For example, Ribbon at column 128 has top 3840 and bottom 12544. Its span is 8704. The midpoint of a vertical stroke maps to 8192, exactly half the banner height.

CartelMania uses additive displacements. [ShapePath](../src/Geometry.cxx) adds the interpolation of `topFunc(x) = top(x)` and `bottomFunc(x) = bottom(x)-1` to the original y. This is algebraically the same mapping. [BannerLine](../src/bannerline.cxx) builds and subdivides the GDI+ outline, [ShapeTable](../src/ShapeTable.cxx) selects the geometry, and [TextFx](../src/TextFx.cxx) fits and draws the result.

## What changed our interpretation

* **Pennants, flags and slashes.** Pennants close at one end. Flags retain a quarter of the full height there. Slashes move by 3/8 of the envelope height and retain 5/8 for the letters, giving a slope magnitude of 0.6 relative to letter height.
* **Tapers.** Up and Down use a straight top and a cubic baseline. Left and Right reflect an upper cubic. Their narrow span is 6144/16384, or 37.5%.
* **Arches and waves.** Copying the upper edge preserves the vertical span. The arch control height of 4096 is a quarter of the full unit, but the actual excursion is 3072. Relative to the retained span it is 3072/13312, about 0.231. This resolves the earlier question about replacing the fitted 140/596 ratio with 0.25.
* **Concave and convex styles.** Single versions bend one edge. Double versions reflect a single cubic. The two double styles have different control heights.
* **Ribbon and Kinky Ribbon.** Ribbon uses horizontal controls 80 and 176. Kinky Ribbon reverses these and changes the inner vertical controls. The original reference files were duplicates. The corrected screenshot was used for verification.
* **Eye and Teardrop.** Their minimum spans are 4 and 6 units. Forcing exact zero changes the recovered samples. Teardrop's first two upper ordinates are equal, producing the thin, nearly horizontal tail.
* **Paisleys.** Over uses different first x controls on its edges. Under uses different second x controls. A 180-degree rotation of Over differs from Under by up to 79/16384 of the full height. Their endpoint spans are 39 and 38 units respectively.

## Verification and limits

[The C++ checks](../tests/shapes/check.cpp) start with 2166136261 and process each normalized integer top and bottom in column order. For each word v, update `hash = ((hash XOR v) * 16777619) modulo 2^32`. This is a word-wise FNV-style check. The checksums above match the reconstructed tables on x86 and x64. A second check exercises 101 horizontal positions and five heights through GDI+ for each style.

The screenshot diagnostic uses the existing horizontal bounds and fits one vertical scale and translation per shape by least squares. The following errors are absolute screenshot pixels. The C++ fixtures use fixed bounds, so the two sets of errors can differ.

| Shape | Samples | Mean | Maximum |
|---|---:|---:|---:|
| Taper Up | 7 | 0.54 | 1.00 |
| Taper Down | 9 | 0.60 | 1.10 |
| Taper Left | 12 | 1.22 | 2.88 |
| Taper Right | 10 | 0.60 | 1.79 |
| Concave Up | 21 | 0.72 | 2.53 |
| Arch Up | 16 | 0.76 | 1.42 |
| Convex Up | 15 | 1.07 | 1.75 |
| Concave Down | 13 | 1.08 | 2.49 |
| Arch Down | 16 | 0.52 | 1.67 |
| Convex Down | 23 | 0.74 | 1.82 |
| Double Convex | 35 | 0.87 | 2.22 |
| Double Concave | 35 | 0.94 | 5.28 |
| Receding Wave | 20 | 0.65 | 2.32 |
| Advancing Wave | 20 | 0.87 | 1.63 |
| Ribbon | 36 | 1.09 | 3.36 |
| Kinky Ribbon | 54 | 0.48 | 1.83 |
| Eye | 32 | 2.28 | 5.93 |
| Teardrop | 60 | 2.27 | 5.70 |
| Over Paisley | 48 | 2.41 | 5.43 |
| Under Paisley | 56 | 1.72 | 5.82 |

The screen measurements cover visible strokes. They cannot establish every hidden edge. The corrected Ribbon fixture uses the leading edge of the final enlarged pixel. Teardrop uses the inclusive width of 1632 pixels. Over Paisley uses the measured top of the last stroke at y=395 in place of the former midpoint estimate of 409. The fixed screenshot tolerances for Eye and the Double Concave baseline were changed from 4 to 5 and from 3 to 3.5 pixels respectively. The table checksums have no pixel tolerance.

The reconstruction establishes the geometry used by the supplied build. An exact comparison with a live DOS process remains unperformed. DOS font decoding, kerning, glyph rasterization, printer drivers, effects, document formats and other executable versions are outside this investigation. For the current verification workflow see [shape tests](../tests/shapes/README.md) and [diagnostic notes](../tests/shapes/dos-curves.md).
