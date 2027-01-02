# CartelMania: existing architecture

This document describes the working-tree implementation inspected on 2026-09-07, based on commit `b4cec00`. The checkout already contained local changes to `src/TextFx.cxx`, `src/CartelMania.vcxproj`, and `src/Version.h`; the description includes that code. It is a reverse-engineered account, not a redesign or a claim that every exposed command is complete. Source comments are treated as intent when they disagree with executable code. No GitHub issue claims are used below; technical-debt findings are grounded in the repository.

## 1. System overview and source map

CartelMania is one native Windows executable using ATL/WTL for windows and controls, GDI+ for banner graphics, and pugixml for document files. There is one application object, one main window, and one in-memory banner. The banner always contains two line objects, even when the selected layout displays only the first. Application code runs through a conventional Windows message loop; printing is explicitly started synchronously.

The model is coupled to the UI and application services. `App()` is a global accessor used by windows, document objects, geometry/effects, and printing. In particular, `Banner` queries printer dimensions and invalidates the main window; `BannerLine` uses the application's effect table; effects consult application colors, settings, shapes, and the banner's scale policy. These are logical responsibilities within one executable, not isolated layers or independent libraries.

| Source / class | Current responsibility |
| --- | --- |
| [CartelMania.cxx](../src/CartelMania.cxx), `WinMain` | Initialize GDI+, common controls, and the application; enter `Run`. |
| [CartelManiaApp.h](../src/CartelManiaApp.h), [implementation](../src/CartelManiaApp.cxx), `CartelManiaApp` | Own document, main window, catalogs, settings, printer, printer DC, and device mode; run the message loop. |
| [MainWindow.h](../src/MainWindow.h), [implementation](../src/MainWindow.cxx), `CManiaMainWnd` | Main frame, commands, selection, document display, toolbox coordination, file dialogs, printing and preview entry points. There is no class literally named `MainWindow`. |
| [banner.h](../src/banner.h), [implementation](../src/banner.cxx), `Banner` | Two lines, line/page layout, banner extent and alignment, screen/print rendering entry point, XML persistence. |
| [bannerline.h](../src/bannerline.h), [implementation](../src/bannerline.cxx), `BannerLine` | Text/font/style, shape and effect names, owned effect instance, cached glyph path. |
| [TextFx.h](../src/TextFx.h), [implementation](../src/TextFx.cxx), `TextFx` subclasses | Color-property schemas, path arrangement, backgrounds, faces, outlines, shadows, and block rendering. |
| [NamedTable.h](../src/NamedTable.h), `NamedTable<Derived_T, ObjectT>` | Ordered name/object catalog, initialization through `Derived_T::Init`, indexed enumeration and exact-name lookup. Missing names throw `std::runtime_error`. |
| [EffectTable.cxx](../src/EffectTable.cxx), [ShapeTable.cxx](../src/ShapeTable.cxx), [ColorTable.cxx](../src/ColorTable.cxx) | Effect factories, deformation-function pairs, and owned named GDI+ brushes. |
| [Geometry.cxx](../src/Geometry.cxx) | Flattened-path subdivision, deformation, fitting helpers, and debug vertex drawing. |
| [PrintJobInfo.cxx](../src/PrintJobInfo.cxx), `CmPrintJobInfo` | Adapt WTL print-page callbacks to banner page coordinates and rendering. |
| [AppSettings.cxx](../src/AppSettings.cxx), `AppSettings` | Registry-backed toolbox positions/sizes and `debugLog`; additional runtime settings and diagnostic switches. |
| [CartelMania.rc](../src/CartelMania.rc), [resource.h](../src/resource.h), `res/` | Menus, dialog templates, control/command IDs, icons and version resources. |

## 2. Startup, lifecycle, and ownership

`WinMain` constructs `GdiPlusEngine` before `CartelManiaApp`. The wrapper calls `GdiplusStartup` and later `GdiplusShutdown` ([GdiPEngWrapper.cxx](../src/GdiPEngWrapper.cxx)). Its lifetime encloses the application's lifetime, including catalog brushes. `AtlInitCommonControls(ICC_WIN95_CLASSES)` initializes common controls. Command-line arguments and `nShowCmd` are not used to open a document or select startup behavior.

Application member catalogs initialize during object construction. The constructor then assigns `s_appPtr`, creates the `Banner`, and creates the `CManiaMainWnd` C++ object. This ordering lets line constructors call `App()->GetEffectTable()`. Constructing the window object does not yet create its HWND.

`CartelManiaApp::Run`:

1. Loads settings from the registry.
2. Opens/configures the default printer, requests landscape orientation in a copied `DEVMODE`, reopens the printer, and creates a printer DC. A reported setup error displays a message and exits before creating the main HWND. A configured printer is therefore a startup dependency, including for editing.
3. Loads the menu and creates the main HWND. `OnCreate` builds its toolbar, icon list, and status bar.
4. Shows the window and runs `GetMessage`, `IsDialogMessage` against the main window, then `TranslateMessage`/`DispatchMessage`. This is a hand-written loop, not a WTL `CMessageLoop` with registered filters/idle handlers.
5. Saves settings after the loop finishes and returns the message exit code.

`WM_CLOSE` destroys the main window; `WM_DESTROY` posts `WM_QUIT`. File > Exit has a separate confirmation dialog before destruction. Neither path checks a document dirty flag or prompts to save changes. Stack destruction releases the application and then GDI+. `s_appPtr` is not cleared by the application destructor.

```text
WinMain stack
  GdiPlusEngine
  CartelManiaApp
    unique_ptr<CManiaMainWnd>
      tool-window objects by value (six)
      toolbar/status bar/image-list wrappers
      CmPrintJobInfo by value
    unique_ptr<Banner>
      unique_ptr<BannerLine> top
        unique_ptr<TextFx>
        unique_ptr<Gdiplus::GraphicsPath> cached glyph geometry
      unique_ptr<BannerLine> bottom
        unique_ptr<TextFx>
        unique_ptr<Gdiplus::GraphicsPath> cached glyph geometry
    ColorTable -> unique_ptr<Brush> entries
    ShapeTable -> function pairs
    EffectTable -> factories returning unique_ptr<TextFx>
    ColorSchemeTable, AppSettings, CPrinter, CDC, CDevMode
```

The main window does **not** own the banner. `App()` and getters expose borrowed raw pointers to the application-owned objects. Each line owns its effect; the effect table owns factories, not shared renderers. An effect replacement destroys the previous instance and its color choices. The bottom line remains alive in `SingleLine` layout and is still saved.

C++ ownership and HWND lifetime differ. The main window contains toolbox objects by value and creates their HWNDs lazily, passing its HWND as owner/parent. Text and page-layout dialogs hide on close; the custom color, shape, effect, and line-layout windows notify the main window and call default close processing, which destroys their HWNDs. Toolbar toggles hide already-visible tools; subsequent commands can recreate destroyed HWNDs. None of those operations transfers ownership of the C++ members. Print preview is an exception to this ownership pattern; see section 8.

## 3. Document and rendering pipeline

The constructor defaults in `banner.cxx` are a single visible line, a 2-by-1 page grid, Arial regular, `Solid` effect, `Rectangle` shape, 100% horizontal fill, 50% vertical fill, centered alignment, and enabled/visible EasyGlue with a 15 mm margin. Text defaults are `CartelMania` and `Line 2`. `ScalePolicy` starts at `ScaleToFit`.

The main screen path is:

```text
WM_PAINT -> WTL CDoubleBufferImpl -> CManiaMainWnd::DoPaint
  DrawClientArea / GetPageDisplayAreaRect
  Banner::PaintOn(HDC, page-display rectangle)
    CalcRect -> GetLineRects
    BannerLine::DrawOn -> TextFx::DrawLine (virtual)
      GetPath/GetPathCopy -> BuildPath if invalid
      ShapePath -> effect-specific geometry -> AlignScalePath
      Graphics::FillRectangle / FillPath / DrawPath
  main-window page dividers and selection brackets
```

`GetPageDisplayAreaRect` fits the physical banner aspect ratio into the effective client area (excluding toolbar/status bar) and caches the result. `m_pageDADirty` invalidates that rectangle cache on resize, successful file load, and page-layout edits that change banner extent. `DrawClientArea` paints the gradient workspace and white page area.

`Banner::GetSizeMm` derives the banner size from the application's printable area and page counts. Per axis, it uses `(count - 1) * (printableSize - overlap) + printableSize`, with overlap zero when EasyGlue is disabled. `CalcRect` applies percentage fill and horizontal/vertical placement within the destination rectangle.

`Banner::PaintOn` creates a GDI+ `Graphics` from the supplied HDC, uses pixel units and high-quality smoothing, and translates to the banner origin. It gets line-local rectangles, draws the top line, then translates down by the top-line height to draw the bottom line when applicable. Main-window page dividers and selection brackets are outside this method, so they are not document print output. The line background and its outline are drawn by each effect.

### Cached text geometry and redraw rules

`BannerLine::BuildPath` adds the text to a `GraphicsPath` using the chosen font family/style, a fixed em size of 256, no trimming, and no wrapping. It flattens curves and always calls `SubdividePath`. The resulting unshaped glyph path is cached until `InvalidatePath` sets `m_needRegen`. `GetPathCopy` clones it; drawing generally shapes and transforms temporary copies, leaving the cache independent of destination size and effect geometry.

The cache is not an automatic observer of property changes. `SetText`, `SetFontName`, and `SetFontStyleBold` assign fields without invalidating it. Their UI callers explicitly invalidate a line or call `Banner::RegenPathAndRedraw`. `Banner::Redraw` merely invalidates the main HWND; `RegenPathAndRedraw` also invalidates both glyph caches. Some callers regenerate more than necessary: color changes regenerate both paths even though colors are not part of glyph construction. Loading explicitly invalidates the newly loaded lines.

## 4. Text effects and colors

`TextFx` is an abstract renderer with virtual `DrawLine(BannerLine&, Graphics&, const RectF&)`. It supplies an ordered `ColorPropertyList`, background painting, and `AlignScalePath`, which arranges a group of paths together using their union bounds. This allows a face and its shadow or extrusion to fit as one visual object.

The active factory catalog in `EffectTable::Init` is:

| Stable name(s) | Class / behavior |
| --- | --- |
| `Solid` | `TextFxSolid`: shaped face, face outline, line background. |
| `Two Outlines` | `TextFxTwoOutlines`: shaped face and two inset-aligned outline strokes; widths are hard-coded to 8 and 4. |
| `Rear Shadow`, `Fore Shadow` | `TextFxShadow`: separate shaped face/shadow paths; warp shadow using a three-point destination, fit both, draw shadow before face. |
| `Block Top-Left`, `Block Top-Right`, `Block Bottom-Left`, `Block Bottom-Right` | `TextFxBlock`: offset rear path, fit face/rear together, repeatedly draw translated copies through six shade bands, then draw the face. |

`TextFxPerspective` has partial drawing code, but its two table registrations are commented out. `TextFxBlend::DrawLine` is empty and is not registered. `ShadowType::Baseline` is declared but has no factory entry. A declaration or enum value therefore does not establish a selectable feature.

`EffectToolWnd` fills its list from `EffectTable`. On `LBN_SELCHANGE`, it obtains the selected line from the main window, calls `SetTextFx(name)`, redraws, and refreshes the other line-oriented tools. `SetTextFx` performs exact-name lookup and invokes the factory. It creates a fresh renderer with constructor defaults; it does not migrate colors from the previous effect. Rendering later dispatches through `BannerLine::DrawOn` to that instance.

Colors are named brushes, not serialized RGB values. `ColorTable` owns solid and hatch brushes and returns borrowed brush pointers for rendering. In [ColorProps.h](../src/ColorProps.h), each `ColorProperty` pairs a `ColorPropertyClass` with a color-name string. The base effect adds `Background=White`, `Background Outline=Black`, and `Face=Violet`; subclasses append their own outline/shadow/shade properties or change defaults. `GetColorPropertyValue` throws for an unsupported class; `SetColorPropertyValue` silently does nothing if the class is absent.

`ColorSelectToolWnd` enumerates the current effect's property list to create labels and `CmColorComboBox` controls. Each combo carries the property class in a tag and displays named brush swatches through WTL owner drawing and GDI+. Refresh destroys/rebuilds these controls because different effects expose different properties. A color selection writes the combo values into the selected effect and requests regeneration/redraw.

`ColorScheme` and `ColorSchemeTable` are scaffolding: `ColorSchemeTable::Init` constructs a local `Default` scheme but inserts no entries. `Banner` stores a scheme-name field, but no implemented scheme application or XML serialization of that field was found. Current coloring is per-effect property data.

## 5. Shapes, line layouts, and transformations

These are separate concerns in the existing code:

* **Line layout** divides the banner vertically between up to two lines. `BannerLayout` and `g_proportionTable` in `banner.h` define eight layouts. Numeric enum values 0 through 7 correspond to `SingleLine`, `SmallOverLarge3`, `SmallOverLarge2`, `SmallOverLarge1`, `MediumMedium`, `LargeOverSmall1`, `LargeOverSmall2`, and `LargeOverSmall3`. The two-line top/bottom proportions are approximately 25/75, 33/67, 40/60, 50/50, 60/40, 67/33, and 75/25. The line-layout list explicitly follows enum order.
* **Page layout** determines page counts, percentage fill, banner alignment, and EasyGlue settings. It is edited by `LayoutSetupToolWnd`, not `LineLayoutToolWnd`.
* **Shape** deforms glyph geometry within a line before final fitting. Each `BannerLine` stores its own shape name. `ShapeTable` maps names to `ShapeFunc`, containing two `std::function<float(float)>` functions.

The 16 shape identifiers are `Rectangle`, `Right Pennant`, `Left Pennant`, `Right Flag`, `Left Flag`, `Slash Up`, `Slash Down`, `Taper Up`, `Taper Down`, `Taper Left`, `Taper Right`, `Arch Down`, `Arch Up`, `Advancing Wave`, `Receding Wave`, and `Ribbon`. The shape tool enumerates the table; selecting a name updates the selected line and regenerates/redraws the banner.

`SubdividePath` in `Geometry.cxx` subdivides flattened segments according to length, using interval 8 for ordinary segments and 16 for closing segments. It reconstructs figures, markers, and closure. Extra vertices allow the nonlinear shape functions to affect points along formerly straight edges.

The actual `ShapePath` transformation, for input bounds `(bx, by, width, height)`, is:

```text
u = (x - bx) / width
v = (y - by) / height
x' = u * width
y' = (v + Lerp(topFunc(u), bottomFunc(u), v)) * height
```

It returns a newly allocated path preserving point types; effect callers immediately take it into a `unique_ptr`. It does not use its `lineRect` parameter. Contrary to its comment, the returned path is not in normalized 0..1 coordinates, interpolation is added to the existing normalized y, and catalog functions can return negative values. Those distinctions matter when extending shapes; do not substitute the comment's formula for current behavior.

`TextFx::AlignScalePath` computes union bounds, centers paths, and under `ScaleToFit` scales width and height independently to the line rectangle. `KeepAspect` has an empty scaling branch; a computed aspect-fit factor is unused. `AlignMode::TopLeft` and `BottomRight` also have empty branches. These enum names do not establish fully implemented alternative fitting policies. Additional transforms are effect-specific (shadow warp, block translation) or banner-wide (line placement and print-page tiling).

## 6. UI state and communication

`CManiaMainWnd` derives from `CWindowImpl<..., CFrameWinTraits>` and `CDoubleBufferImpl`. Its message map chains double-buffer painting, handles lifecycle/resize/mouse/activation messages, maps resource command IDs to handlers, and reflects notifications. It creates the toolbar/status bar programmatically. Dialog controls and menus are defined in the resource file.

| Tool class / source | WTL base and editing scope |
| --- | --- |
| [TextEditToolWnd](../src/TextEditToolWnd.cxx) | `CDialogImpl`; selected-line text, printer-DC-enumerated font family, regular/bold. Empty edit text substitutes the line's default text; edit length defaults to 256. |
| [ColorSelectToolWnd](../src/ColorSelToolWnd.cxx) | `CWindowImpl`; selected effect's dynamic property/brush controls. |
| [EffectToolWnd](../src/EffectToolWnd.cxx) | `CWindowImpl`; selected-line effect factory name. |
| [ShapeSelectToolWnd](../src/ShapeSelToolWnd.cxx) | `CWindowImpl`; selected-line deformation name. |
| [LineLayoutToolWnd](../src/LineLayoutToolWnd.cxx) | `CWindowImpl`; document-wide one/two-line proportions. |
| [LayoutSetupToolWnd](../src/LayoutSetupToolWnd.cxx) | `CDialogImpl`; document-wide page grid, fills, alignments, and overlap. |

Tools use WTL message maps (`BEGIN_MSG_MAP` / `BEGIN_MSG_MAP_EX`), command notifications such as `EN_CHANGE`, `CBN_SELCHANGE`, and `LBN_SELCHANGE`, and scroll notifications for sliders/spinners. Text/page-layout dialogs are modeless. The custom palette windows use popup/caption/system-menu styles and `WS_EX_PALETTEWINDOW`; the resizable list tools also use `WS_SIZEBOX`. Activation handlers keep palette/main captions visually active together.

Selection belongs to `CManiaMainWnd::m_lineSelState`, a `pair<bool,bool>` initially `{true,false}`. Mouse clicks hit-test rectangular line areas, not individual glyphs. Existing handlers set one line selected at a time. `GetBannerLineFromSelState` prefers top if its flag is true, otherwise bottom, otherwise returns null. `FixupSelectionByLayout` forces top selection for `SingleLine`; there is no implemented multi-selection editing path despite the pair representation.

Communication is direct C++ calls through `App()`, not a custom event bus. Tools retrieve the selected line when handling an edit, mutate it, then call `Redraw`/`RegenPathAndRedraw` and sometimes `NotifyActiveToolboxes`. The latter calls `UpdateUI` synchronously on existing color, text, shape, and effect HWNDs according to `NOTIFY_*` bits, including hidden HWNDs. `NOTIFY_ALL` includes only these four tools. It excludes the line-layout and page-layout tools; `LineLayoutToolWnd::UpdateUI` is empty. Successful file open fixes selection, dirties page geometry, invalidates the main window, and broadcasts those four flags.

`NotifyToolboxClose(HWND)` unchecks the matching toolbar button. Position/size handlers write to `AppSettings`; `Run` saves those settings on exit. The text dialog's `UpdateUI` sets edit text without temporarily disabling its initialized change handler, so programmatic refresh can also enter the text-change/regeneration path.

## 7. Persistence and compatibility boundaries

Document persistence is implemented directly in `Banner::Serialize`, `Deserialize`, `SerializeBannerLine`, and `DeserializeBannerLine`. Open/Save dialogs use `.cmania`. The app's separate document-name string is initialized to `Untitled.cmdoc`, used for printing, and not updated by those handlers.

### XML version 1

The root is `CartelManiaFile` with `version="1"`. The loader requires that version; there is no migration dispatcher or alternate-version loader.

| Node | Saved contents |
| --- | --- |
| `LineLayout` | Integer `type`, the `BannerLayout` ordinal. |
| `PageLayout` | `PageCountX`, `PageCountY`, `VFill`, `HFill`, integer `VAlign` and `HAlign`, booleans `EasyGlueEnable` and `EasyGlueVisible`, integer `EasyGlueMarginMm`. |
| `TopLine`, `BottomLine` | `Shape` attribute; `Text` and `Font` child text nodes; `Effect` child. Both lines are required and saved even in single-line mode. |
| Each line's `Effect` | `Name` attribute and repeated `ColorProperty` children. |
| `ColorProperty` | `class` is the English property-class string; `value` is the color-table brush name. |

For example, a line's effect is represented as:

```xml
<Effect Name="Solid">
  <ColorProperty class="Background" value="White" />
  <ColorProperty class="Background Outline" value="Black" />
  <ColorProperty class="Face" value="Violet" />
  <ColorProperty class="Face Outline" value="Black" />
</Effect>
```

This is a fragment, not a complete document fixture. Text is written as XML character data using pugixml, which handles escaping. The parser is compiled in `PUGIXML_WCHAR_MODE`; `save_file` uses its default encoding (UTF-8), so wide C++ strings do not imply UTF-16 files.

Deserialization first parses XML and validates the root and layout nodes. Missing page-layout attributes use constructor-style defaults. It validates known layout/alignments, page counts 1–60, fills 10–100, and EasyGlue margin 5–150 mm. It builds temporary regular-font line objects and requires shape, text/font data nodes, effect node/name, and known shape/effect identifiers. For every supplied color property it validates the property-class string, that the selected effect supports it, and that the color name is in `ColorTable`. Missing color-property entries leave the new effect's defaults. Unknown unrelated XML children are not visited or preserved.

Only after both temporary lines succeed does the loader assign banner fields and move their contents into the existing line objects. A returned validation failure therefore leaves the current banner unchanged. Syntax failures provide pugixml's error offset; structural/value failures leave it at zero. The UI displays a generic load error and does not expose that offset. Save returns the `save_file` result, but `OnFileSave` ignores it.

### Stable data versus transient state

Effect/shape tables explicitly warn that English names are saved-file identifiers and that translation belongs at UI level. XML names and attribute spelling, color names, `ColorPropertyClassToW` strings, and numeric layout/alignment values also participate in the existing format. `ColorPropertyClassFromW` reverses the string mapping by enumeration. For example, `Balloon_Outline` currently maps to `Balloon 4`; changing that spelling would affect the mapping contract even though currently registered effects do not use it.

Font style/bold is **not** serialized and loads as regular. `ScalePolicy` and the scheme-name field are not serialized or reassigned by loading. Printer selection, `DEVMODE`, physical paper dimensions, selection flags, window positions, and cached paths are also outside the document format. Consequently, physical banner dimensions depend on the current printer environment even for identical XML. There are no document round-trip fixtures or automated migration tests in the repository.

Application settings are separate from document XML: `AppSettings` reads/writes `HKCU\SOFTWARE\CartelMania` using `CRegKey`, storing `debugLog` as a DWORD and tool coordinates/sizes as packed QWORD pairs. Other diagnostic switches and path/text limits keep their in-memory defaults rather than being persisted by these methods.

For future changes, the repository's compatibility rules treat existing serialized names/values as stable API. Renaming, removing, or reinterpreting them requires explicit approval, a document version, backward-compatible loading, and migration tests; save/load changes require round-trip fixtures. This is the change constraint, not functionality already implemented by the loader.

## 8. Printing and print preview

Application-wide printer services are `CPrinter`, `CDevMode`, and `CDC` members on `CartelManiaApp`. They supply printable dimensions and font enumeration as well as rendering layout. `CManiaMainWnd` also declares a printer member, but its print handlers use local printer objects. The main window owns the shared `CmPrintJobInfo` callback object by value.

`OnPrint` creates `CPrintDialogEx` with a copied app device mode, opens a local printer from the dialog data, copies banner page counts into `m_printJobInfo`, and calls WTL `CPrintJob::StartPrintJob(false, ..., 0, totalPages-1)`. In the vendored [atlprint.h](../wtl/Include/atlprint.h), `false` selects synchronous execution. WTL drives job/page setup and callbacks. The application does not inspect the dialog result before attempting to open the printer and does not pass a selected page range to the job.

`CmPrintJobInfo::PrintPage` converts the zero-based page number to `x = nPage % pageCountX`, `y = nPage / pageCountX`, giving row-major page order. It obtains `HORZRES`/`VERTRES` from the supplied HDC and calls `Banner::PaintOn` with that printable rectangle and page coordinates. The callback always returns true; it does not propagate GDI+ rendering status.

With page coordinates supplied, `PaintOn` adds transforms that scale/translate the whole banner to the requested tile. Scale factors account for total banner extent versus the full page grid; translations account for overlap margins. It can reset the transform and draw EasyGlue guide lines at right/bottom boundaries of non-final pages. Actual code computes overlap translation from `m_easyGlueMarginMm` even when EasyGlue is disabled, while `GetSizeMm` removes the overlap when disabled; this is a source-visible inconsistency.

`OnPrintPreview` creates a heap-allocated WTL `CPrintPreviewWindow`, passes the local printer handle, app `DEVMODE`, and the same callback object, sets the range to `0..totalPages-1`, and calls `SetPage(1)` before creating/showing the preview HWND. Thus its initial page is index 1, not index 0. WTL records the page callback into an enhanced metafile using a printer-compatible DC, then fits/replays that metafile in the preview window, adjusting for printer physical offsets. The application wires no controls/commands to WTL's `NextPage`/`PrevPage` methods and supplies no live-refresh notification from document edits.

Preview lifetime is not managed like the six toolboxes. The application retains no pointer and provides no deletion path for the allocated C++ object; the vendored concrete preview class supplies no self-deleting final-message override. WTL stores the printer as a non-owning `CPrinterHandle`, but the owning local `CPrinter` closes on handler return. Initial metafile generation occurs before that return; later page regeneration would require a valid printer handle. The borrowed app device mode and main-window callback have longer application-related lifetimes, but there is no explicit preview ownership/teardown policy in application code.

`OnPageSetup` shows `CPageSetupDialog` and discards its result. The other helper, `DoPageSetupDialog`, also does not apply settings. Neither updates the application's printer/DC/device mode. Print-dialog printer choices likewise do not replace app-wide layout metrics, so agreement between preview, editor dimensions, and a differently selected output printer cannot be assumed.

## 9. Build system and dependencies

[CartelMania.sln](../CartelMania.sln) contains one C++ application project, [src/CartelMania.vcxproj](../src/CartelMania.vcxproj), plus a solution-items folder. There is no CMake build, package-restore manifest, or automated test project. The solution uses Visual Studio solution format 12.00 / VS 14 metadata; the project uses MSBuild `ToolsVersion="14.0"`, standard Microsoft C++ imports, and optional per-user property sheets.

The inspected working-tree configuration is:

| Solution configuration | Project platform | Toolset | Runtime library explicitly set in project |
| --- | --- | --- | --- |
| Debug / x86 | Win32 | `v143` | Not explicitly set; inherited toolchain/property-sheet default. |
| Debug / x64 | x64 | `v143` | Not explicitly set; inherited toolchain/property-sheet default. |
| Release / x86 | Win32 | `v140_xp` | `MultiThreaded` (static release CRT). |
| Release / x64 | x64 | `v143` | `MultiThreaded` (static release CRT). |

`WindowsTargetPlatformVersion` is `10.0`, and character sets are Unicode. Release enables optimization, whole-program optimization, and fast floating-point behavior. Outputs are `bin/<project-platform>/<configuration>/`; intermediates are `obj/<project-platform>/<configuration>/`. `stdafx.cxx` creates the precompiled header used by application implementation files.

Dependencies are vendored WTL 9.10 headers in `wtl/Include`, vendored pugixml 1.8 sources/headers in `pugixml`, Microsoft ATL from the Visual C++ installation, and Windows SDK APIs/libraries including GDI+, common controls, common dialogs, registry and printing. `CartelMania.cxx` explicitly links `gdiplus.lib` and `comctl32.lib` and requests the Common Controls 6 manifest. `pugixml.cpp` is compiled directly with wide-character mode. Visual Leak Detector include paths remain in several configurations, but its source include is commented out; it is not an active required dependency in the inspected code.

Both Release configurations invoke [build/verstamp.ps1](../build/verstamp.ps1) as a pre-build event. It rewrites revision/build placeholders in `src/Version.h` from the date/time. This is a source-writing build step; a build used for documentation verification must suppress it if source edits are prohibited.

Example commands from a shell with MSBuild available:

```powershell
msbuild CartelMania.sln /t:Build /p:Configuration=Debug /p:Platform=x64
msbuild CartelMania.sln /t:Build /p:Configuration=Debug /p:Platform=x86
# Suppress source-writing version stamping for inspection-only validation:
msbuild CartelMania.sln /t:Build /p:Configuration=Release /p:Platform=x64 /p:PreBuildEventUseInBuild=false
```

Use `x86` at solution level and `Win32` when addressing the project platform directly. The README's XP-through-Windows-10 and VS 2015/17 statements describe its historical configuration; they do not establish the minimum runtime OS for every configuration in this mixed-toolset working tree. No toolset, SDK, runtime, architecture, or dependency changes are implied by this document.

## 10. Existing extension points

These are integration locations in the current code, not a proposed plugin system. Each addition remains subject to the repository's scope and compatibility rules.

| Addition | Current integration path |
| --- | --- |
| Text effect | Define/implement a `TextFx` subclass (or a parameterized variant) in `TextFx.h/.cxx`; declare its supported/default colors; register a stable English name and `unique_ptr` factory in `EffectTable::Init`. The effect list and color tool enumerate those tables/properties automatically. Use the existing path, shape and fitting helpers as appropriate, and preserve the cached base path. A new property class also needs the string mapping in `ColorProps.h`; serialization already iterates supported color properties. New source files require explicit project entries. |
| Shape | Add a stable English name and `ShapeFunc` pair in `ShapeTable::Init`. The selector and loader use the catalog automatically. Verify against the actual `ShapePath` formula, including its bounds normalization and additive y displacement. No virtual shape class is required by the existing mechanism. |
| Tool window | Follow the existing WTL window/dialog patterns and make the owning relationship explicit in `CManiaMainWnd`. Wire resource/toolbar command IDs, lazy creation/toggling, close notification and activation handling. Add refresh flags/calls if it follows selection or document changes; add `AppSettings` fields and registry persistence only when needed. Dialog templates and new compilation units have separate resource/project integration points. |
| Serialized property | Add the model field/accessors/default, writer entry, and validated reader handling in `Banner` or the line helpers. Preserve the loader's temporary-line validation before committing document state, and explicitly handle absent data. Colors supported by an effect already use generic property serialization. Existing format values must not be reinterpreted; versioning/migration and round-trip fixtures are required under the repository rules when compatibility is affected. |

For rendering additions, repository rules require deterministic fixtures and before/after images, relevant manual verification, and affected-configuration builds. Existing compilation success alone does not establish visual correctness.

## 11. Technical debt established from source

The following observations describe current implementation gaps; they are not changes made by this documentation task.

| Area | Evidence and implication |
| --- | --- |
| Document commands | `OnFileNew` is empty. Save failure is ignored, there is no document dirty/save-on-close logic, and open/save never update the print document-name field (`MainWindow.cxx`, `CartelManiaApp.cxx`). |
| Incomplete persistence | Font style is lost on load; scale policy and scheme name are outside the XML format (`banner.cxx`). No round-trip tests are present. |
| Incomplete rendering options | `KeepAspect`, two alternate `AlignMode` branches, and `TextFxBlend` are empty; perspective registration is disabled. `TextFxTwoOutlines::SetOutline2Width` changes a field that drawing does not read (`TextFx.h/.cxx`, `EffectTable.cxx`). |
| Geometry comments and diagnostics | `ShapePath` comments disagree with its formula/output units. `debugDisableSubdiv` and `pathSubDivInterval` do not control the actual unconditional, hard-coded subdivision path (`Geometry.cxx`, `bannerline.cxx`, `AppSettings.h`). |
| Degenerate geometry | Path shaping/fitting divide by bounds width/height without guards, and `BuildPath` does not check GDI+ status. Missing fonts, whitespace-only text, or empty geometry require runtime investigation; a precise visual failure is not asserted here. The text editor explicitly has a whitespace-handling TODO. |
| Incomplete toolbox synchronization | `NOTIFY_ALL` excludes both layout tools; line-layout `UpdateUI` is empty and page-layout controls initialize on dialog creation. Those controls can retain old values after a load (`MainWindow.cxx`, layout tool implementations). |
| Toolbox settings mistakes | `EffectToolWnd::OnWindowPosChanged` writes shape-tool position/size fields, despite effect-specific settings existing. `LayoutSetupToolWnd::OnInitDialog` initializes enable/visible EasyGlue checkboxes from the opposite flags. |
| Printer dimension precision | `GetPrintableAreaMm` divides integer device pixel counts by integer DPI before multiplying by 25.4; fractional inches are discarded. It also swaps axes for landscape based on app `DEVMODE`. Driver-specific consequences need verification (`CartelManiaApp.cxx`). |
| Units | `UpdateBannerSizeUI` displays values from `GetSizeMm` with the locale's unit label, including `in`, without converting those values to inches (`LayoutSetupToolWnd.cxx`). |
| Print state and preview | Page setup is not applied, print-dialog outcome/ranges are not honored explicitly, preview begins at index 1, and its C++ object/printer-handle lifetime is not managed. The renderer's overlap handling is inconsistent when EasyGlue is off (section 8). |
| Failure reporting and test coverage | Many GDI+ return values are unchecked; `PrintPage` always reports success. `XASSERT` displays a message and calls `DebugBreak` even outside Debug builds; it is not a recovery mechanism (`debug.h`). The solution supplies no automated test target or render fixtures. |

## 12. Architectural uncertainties and verification limits

* **Supported runtime environment:** a historical README and mixed current toolsets are insufficient to establish actual XP compatibility, supported printer-driver behavior, or equivalence across x86/x64. No runtime compatibility matrix was exercised for this document.
* **Font/render behavior:** source establishes path construction and transformations, but not exact fallback glyphs, output under unavailable fonts, DPI-specific appearance, or physical printer fidelity. No graphical or printing behavior was changed or accepted through visual testing here.
* **Shape intent:** the implementation is explicit; whether its differences from comments are intentional cannot be established confidently. The document does not infer the intended historical BannerMania behavior.
* **Preview cleanup/control intent:** missing ownership/deletion and navigation wiring can be established from the application and vendored WTL code. The intended future owner or user navigation flow cannot. A retained metafile can paint without regenerating through the closed local printer handle; that does not resolve later regeneration lifetime concerns.
* **Unavailable history of file compatibility:** version 1 and its current loader are documented, but there are no checked-in historical document fixtures demonstrating every previously produced file or schema variation.
* **Design intent of scaffolding:** schemes, inactive effects, unused options, and the unused main-window printer member exist, but the source does not establish a committed plan for completing them.

### Validation of this documentation task

Source tracing covered the application, document/line model, all six tools, effects/catalogs, geometry, XML, registry settings, build inputs, and the vendored WTL print/preview implementation. Debug `Build` targets completed for x64 and x86 using the installed MSBuild; these were incremental build checks. Release x64 was blocked by an MSBuild/CL process-environment error reporting duplicate `Path`/`PATH` keys, including after a process-local normalization attempt. Release x86 was blocked by missing `v140_xp` build tools. Release version stamping was disabled through a command-line property to preserve source files; no project settings were changed.

There is no repository automated test suite to run. Documentation checks verify source-link targets and that tracked file contents remain unchanged. Runtime UI/print checks were not performed for this documentation-only task; future graphical or printing changes should manually verify the applicable flows described above, using deterministic documents and before/after images as required by the repository rules.
