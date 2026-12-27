# CartelMania changelog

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
