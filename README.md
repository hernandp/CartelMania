# CartelMania for Windows

Design a banner in a Windows font, bend the lettering into a wave or ribbon,
and print it across several sheets of paper. CartelMania brings the **34 text
effects**, **27 shapes** and **134 Color Sets** of DOS BannerMania to Windows.

![CartelMania showing a two-line banner with arched blue block lettering above an orange slogan](README.res/main.png)

**0.8 · In development** · [Changelog](Changelog.md) · [Build from source](#build-from-source)

> [!IMPORTANT]
> CartelMania 0.8 reads and writes only version 3 of the `.cmania` XML format.
> It cannot open banners saved by earlier versions. The format may change
> again before 1.0. Keep the matching application version with your files.

## Make your first banner

CartelMania uses the default printer to calculate the printable area.
Configure a default printer in Windows before starting the application.

1. Open **Text** to enter your message and choose a font.
2. For a second line, open **Line Layout** and choose a split such as
   **Equal Lines**. Click a line on the canvas to select it.
3. Choose an **Effect** and a **Shape** for each line. Try **Shaded Block**
   with **Arch Up** for the headline and **Thick Outline** for the second line.
4. Open **Color** to choose a Color Set or adjust individual colors.
5. Set the number of sheets in **Page Layout**. Check the page breaks in
   **Print Preview**, then save your banner and print.

## Explore the lettering

### Text effects

Each effect pairs the same word and font with a different Color Set. Compare how
**Shaded Block** adds depth, **Rear Shadow** casts the letters back across
the page and **Accordion** folds them into panels.

![Twelve effects on the word Fiesta, from Thick Outline to Balloon](README.res/effects.png)

### Shapes

A shape bends the entire line. These examples use **Plain** lettering so you
can see how the top and bottom edges change independently.

![Nine shapes applied to BANNER, including Arch Up, Eye, Kinky Ribbon and Teardrop](README.res/shapes.png)

### Color Sets

New banners start with **Blue**. Choose a named set and CartelMania supplies
the colors for the active effect, including outlines, shadows and individual
shades. Here is **Shaded Block** with six different sets.

![Fiesta in Blue Wow, Orange Wow, Red Wow, Cool 3, Warm 4 and Green Wow](README.res/color-sets.png)

On a two-line banner, select **Apply to both lines** before choosing a set
to coordinate the headline and subtitle. Each line can still use a different
effect. For custom colors, CartelMania follows BannerMania's
[color transfer rules](docs/dos-color-sets.md) when switching effects.

![Color Selection with Blue Wow selected and the Apply to both lines option](README.res/colortool.png)

### Printing across sheets

The dotted line marks the page break. This banner uses **New Year's 1** and
spans two sheets. Enable **EasyGlue** to leave room to join the sheets.

![Two-line banner across two sheets with 2027 above Happy New Year!](README.res/printing.png)

## Build from source

CartelMania is a native Win32 C++ application using GDI+ for rendering.
The repository includes WTL and pugixml.

Open [CartelMania.sln](CartelMania.sln) in Visual Studio with the C++ desktop
tools installed. The checked-in project targets the Windows 8.1 SDK and
uses the following MSVC toolsets.

| Platform | Debug | Release |
| --- | --- | --- |
| x64 | v140 | v140 |
| Win32 (x86) | v140 | v140_xp |

With the matching tools installed, run this from a Visual Studio Developer
Command Prompt in the repository root.

```bat
msbuild CartelMania.sln /m /p:Configuration=Release /p:Platform=x64
```

Development builds have also been tested locally with v143 and the Windows
10 SDK after retargeting x64 Debug, x64 Release and Win32 Debug. Win32
Release still requires the separate XP toolset.

## Development and history

The name comes from *cartel*, a word for a sign or poster in Argentine
Spanish. The project began in 2017 with the goal of recreating the creative
tools of BannerMania for Windows.

| Version | Milestone |
| --- | --- |
| 0.5 | Original 2017 editor, layouts and multi-page printing |
| 0.6 | All 27 DOS shapes, including curved outlines built with Bézier paths |
| 0.7 | All 34 DOS text effects in their original menu order |
| 0.8 | All 134 DOS Color Sets and custom color transfers |

See the [architecture notes](docs/architecture.md) for a tour of the code.
The [effect tests](tests/effects/README.md) and [shape tests](tests/shapes/README.md)
explain how to reproduce the rendering checks.

## License

[GNU General Public License, version 3](LICENSE)
