# CartelMania changelog

## 0.8 — Unreleased

### Added

- Added all 134 DOS BannerMania Color Sets to the Colors tool. Apply a set
  to the selected line or both lines of a two-line banner.

### Changed

- New banners start with the Blue Color Set. When you switch text effects,
  CartelMania uses the selected set's colors for the new effect or transfers
  custom colors according to BannerMania's rules.
- **File compatibility:** CartelMania 0.8 reads and writes only version 3
  of the `.cmania` XML format. It cannot open banners saved by earlier versions.

## 0.7 — Unreleased

### Added

- Implemented all 34 DOS BannerMania text effects in their original menu
  order, including per-letter effects, projections, folded panels and balloons.
- Added rendering, picker and XML round-trip checks in
  [tests/effects](tests/effects/README.md).

### Changed

- Removed the seven legacy renderers. Older banners using them load with
  DOS effects and may look different. Saving these banners writes version 2
  files that earlier releases cannot open. Save a copy to keep the original.
  Migrated blocks retain their direction and all six shade colors.
  Plain continues to use the saved name `Solid`.

### Fixed

- Saving and reopening a banner preserves bold separately for each line.
- Blended now joins diagonal and overhanging letter pairs such as AV and
  To while keeping spaces between words.

## 0.6 — Unreleased

### Added

- Implemented 27 shapes based on DOS BannerMania Bézier logic.
  The shape selector now includes all 27 original styles, up from 16 in
  version 0.5. The new choices are Concave Up, Concave Down, Convex Up,
  Convex Down, Double Concave, Double Convex, Eye, Kinky Ribbon, Over Paisley,
  Under Paisley and Teardrop. [Pull request #7](https://github.com/hernandp/CartelMania/pull/7)

### Changed

- Updated the existing shapes to follow the DOS geometry while keeping
  their saved names. The renderer uses cubic Bézier curves for 20 styles,
  straight edges for six and unmodified text for Rectangle.

### Fixed

- Updated the tool windows when the selected banner line changes.
  [Commit 76f23ac](https://github.com/hernandp/CartelMania/commit/76f23ac)
- Fixed document loading and printer error handling.
  [Commit b4cec00](https://github.com/hernandp/CartelMania/commit/b4cec00)

## [0.5](https://github.com/hernandp/CartelMania/tree/0.5) — 2017-07-18

This is the earliest tagged version in the repository. The date comes
from the tagged commit. Earlier commits document development beginning
in March 2017, without separate version tags.

- Designed banners with editable text, font selection, a vintage color
  palette and single-line or two-line layouts.
- Selected effects and shapes independently for each line, with 16
  available shapes.
- Saved banner properties in XML and printed multi-page banners with
  optional EasyGlue margins.
- Displayed the application version in the About dialog and added
  automatic revision and build numbering for Release builds.
