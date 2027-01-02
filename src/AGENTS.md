# Repository Guidelines

## Project Structure & Module Organization
- `src/`: main Windows application code (`*.cxx`, `*.h`, `.rc`, `.vcxproj`). Most features are organized as paired files, for example `MainWindow.h` + `MainWindow.cxx`.
- `res/`: application icons and UI resources used by `src/CartelMania.rc`.
- `pugixml/`: vendored XML parser sources/headers.
- `wtl/`: vendored WTL headers.
- `README.res/`: screenshots used in documentation.
- `CartelMania.sln`: top-level Visual Studio solution.

## Build, Test, and Development Commands
- `msbuild CartelMania.sln /p:Configuration=Debug /p:Platform=x64`: build debug binary.
- `msbuild CartelMania.sln /p:Configuration=Release /p:Platform=x64`: build optimized release binary.
- `msbuild src\\CartelMania.vcxproj /t:Clean;Build /p:Configuration=Debug /p:Platform=Win32`: clean rebuild specific project/config.
- `devenv CartelMania.sln`: open in Visual Studio for interactive debugging.

Build outputs go to `bin/<Platform>/<Configuration>/` and intermediates to `obj/<Platform>/<Configuration>/`.

## Coding Style & Naming Conventions
- Follow existing C++ style in `src/`: tabs for indentation, braces on new lines, and WTL/Win32 idioms.
- Keep header/source pairs together (`FeatureName.h` and `FeatureName.cxx`).
- Class names commonly use `C` prefixes (`CManiaMainWnd`); constants/macros follow Win32 uppercase style.
- Include `stdafx.h` first in implementation files that use precompiled headers.

## Testing Guidelines
- There is currently no automated test project in the solution.
- Validate changes with a full Debug build plus manual UI checks for affected tools (text, color, shape, layout, print preview).
- For bug fixes, document the repro steps and expected behavior in the PR description.

## Commit & Pull Request Guidelines
- Use short, imperative commit subjects similar to history: `Fix issue #4`, `Update README`, `Add missing PNG`.
- Keep commits focused (one logical change per commit).
- PRs should include: purpose, impacted areas (`src/...`, `res/...`), manual test evidence, and screenshots for UI changes.
- Link related issues and note compatibility impact (Win32/x64, Debug/Release) when relevant.
