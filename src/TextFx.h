/*****************************************************************************

    CartelMania
	Copyright(C) 2017 Hernán Di Pietro

	This program is free software : you can redistribute it and / or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.If not, see < http://www.gnu.org/licenses/>.

*****************************************************************************/
#pragma once
#include "ColorProps.h"
#include "ColorTable.h"

//----------------------------------------------------------------------------
//
// Forward declarations
//
//----------------------------------------------------------------------------

class Banner;
class BannerLine;
class CmBrush;

namespace  Gdiplus
{
class Graphics;
class RectF;
class GraphicsPath;
}

enum  class AlignMode
{
	Center,
	BottomRight,
	TopLeft
};

enum class OutlineMode { Legacy, Letters, Words, Blended };
enum class ShadowType { Rear, Fore, Baseline, DosRear, DosFore };
enum class BlockDirection { TopLeft, TopRight, BottomLeft, BottomRight };
enum class PerspectiveDirection { Down, Up };
//----------------------------------------------------------------------------
class TextFx
{
public:
	TextFx()
	{
		AddColorPropDefault();
	}

	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr,
		                  const Gdiplus::RectF& rect) = 0;
	virtual ~TextFx() {}

	void			SetColorPropertyValue(ColorPropertyClass id, std::wstring colorName);
	std::wstring	GetColorPropertyValue(ColorPropertyClass id);
	int				GetColorPropertyCount() const { return static_cast<int>(m_colorPropList.size()); }
	ColorProperty	GetColorPropertyItem(int index) const { return m_colorPropList[index]; }

protected:
	void			AddColorPropDefault();
	void			DrawLineBackground(Gdiplus::Graphics & gr, const Gdiplus::RectF & lineRect);

	void			FitFace(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rect, float width);
	void			DrawContours(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect,
					OutlineMode mode, bool traced);

	void			AlignScalePath(std::vector<Gdiplus::GraphicsPath*> pathList, 
					const Gdiplus::RectF& lineRect,
					AlignMode = AlignMode::Center);

	ColorPropertyList				m_colorPropList;
};

//----------------------------------------------------------------------------
//
// Available text renderers declarations 
//
//----------------------------------------------------------------------------
class TextFxSolid : public TextFx
{
public:
	enum class Style { Plain, ThickOutline, Italic };

	explicit TextFxSolid(Style style = Style::Plain) : m_style(style)
	{
		m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"Black");
	};
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
protected:
	void DrawFace(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect,
		Gdiplus::GraphicsPath& source, bool blended);

private:
	Style m_style;
};
//----------------------------------------------------------------------------

class TextFxCharacters : public TextFxSolid
{
public:
	enum class Mode { Wacky, Rolling, Staggered, Vertical };

	explicit TextFxCharacters(Mode mode);
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;

private:
	Mode m_mode;
};
//----------------------------------------------------------------------------

class TextFxBlock : public TextFx
{
public:
	enum class Style { Legacy, Solid, Shaded };

	TextFxBlock(BlockDirection blockDir, Style style);
	explicit TextFxBlock(BlockDirection blockDir) : m_blockDir(blockDir),TextFx() 
	{
		m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_1, L"Orange 1");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_2, L"Orange 2");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_3, L"Orange 3");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_4, L"Orange 4");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_5, L"Orange 5 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_6, L"Orange 6");	
	}
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
private:
	void DrawBlock(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect);
	BlockDirection m_blockDir;
	Style m_style = Style::Legacy;
};
//----------------------------------------------------------------------------

class TextFxShadow : public TextFx
{
public:
	explicit TextFxShadow(ShadowType shType);
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;

private:
	void ProjectShadow(Gdiplus::GraphicsPath& face, Gdiplus::GraphicsPath& shadow,
		const Gdiplus::RectF& rect, float width);
	ShadowType m_shadowType;
};
//----------------------------------------------------------------------------

class TextFxPerspective : public TextFx
{
public:
	enum class Mode { Vanishing, Perspective, Zoom };

	explicit TextFxPerspective(PerspectiveDirection dir, Mode mode = Mode::Perspective);
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
private:
	PerspectiveDirection m_direction;
	Mode m_mode;
};

//----------------------------------------------------------------------------

class TextFxBlend : public TextFxSolid
{
public:
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
};

//----------------------------------------------------------------------------

class TextFxTrace : public TextFxSolid
{
public:
	explicit TextFxTrace(OutlineMode mode) : m_mode(mode) {}
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;

private:
	OutlineMode m_mode;
};

//----------------------------------------------------------------------------

class TextFxTwoOutlines : public TextFx
{
public:
	explicit TextFxTwoOutlines(OutlineMode mode = OutlineMode::Legacy) : m_mode(mode)
	{
		m_colorPropList.emplace_back(ColorPropertyClass::Outer_Outline, L"Aqua");
		m_colorPropList.emplace_back(ColorPropertyClass::Inner_Outline, L"Yellow 2");
		SetColorPropertyValue(ColorPropertyClass::Face, L"Orange 2");
	}
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
	void SetOutline2Width(float f) { m_outlineWidth2 = f; }
private:
	OutlineMode m_mode;
	float		m_outlineWidth2 = 1.0f;
};

//----------------------------------------------------------------------------

class TextFxVibes : public TextFx
{
public:
	TextFxVibes()
	{
		SetColorPropertyValue(ColorPropertyClass::Face, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Outermost_Outline, L"Blue 5 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Outline_2, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Outline_3, L"Blue 5 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Outline_4, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Innermost_Outline, L"Blue 5 Pure");
	}
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;
};

//----------------------------------------------------------------------------

class TextFxLayer : public TextFx
{
public:
	enum class Mode { Two, Three, Deep };

	explicit TextFxLayer(Mode mode);
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;

private:
	Mode m_mode;
};

//----------------------------------------------------------------------------

class TextFxDecorated : public TextFx
{
public:
	enum class Mode { Accordion, Balloon };

	explicit TextFxDecorated(Mode mode);
	virtual void DrawLine(BannerLine& line, Gdiplus::Graphics& gr, const Gdiplus::RectF& rect) override;

private:
	Mode m_mode;
};

//----------------------------------------------------------------------------
