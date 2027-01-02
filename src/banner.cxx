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
#include "stdafx.h"
#include "banner.h"
#include "bannerline.h"
#include "TextFx.h"
#include "Geometry.h"
#include "MainWindow.h"
#include "CartelManiaApp.h"

using namespace Gdiplus;
using namespace std;

//
// Default banner values
//

const BannerLayout g_defaultBannerLayout = BannerLayout::SingleLine;
const int g_defaultNumPagesWide = 2;
const int g_defaultNumPagesTall = 1;
const wchar_t* g_defaultFxName = L"Solid";
const wchar_t* g_defaultShapeName = L"Rectangle";
const wchar_t* g_defaultTopLineText =  L"CartelMania";
const wchar_t* g_defaultBottomLineText = L"Line 2";
const wchar_t* g_defaultFontFamilyName = L"Arial";
const wchar_t* g_defaultColorSchemeName = L"Default";
const int g_defaultVerticalFill = 50;
const int g_defaultHorizontalFill = 100;
const auto g_defaultVAlign = BannerVerticalAlignment::Center;
const auto g_defaultHAlign = BannerHorizontalAlignment::Center;
const int  g_defaultEasyGlueMarginMm = 15;

Banner::Banner() :
m_layout(g_defaultBannerLayout),
m_pageCountXAxis(g_defaultNumPagesWide),
m_pageCountYAxis(g_defaultNumPagesTall),
m_topLine(make_unique<BannerLine>(g_defaultTopLineText, g_defaultTopLineText, g_defaultFontFamilyName, FontStyleRegular, g_defaultFxName)),
m_bottomLine(make_unique<BannerLine>(g_defaultBottomLineText, g_defaultBottomLineText, g_defaultFontFamilyName, FontStyleRegular, g_defaultFxName)),
m_scalePolicy(ScalePolicy::ScaleToFit),
m_verticalFill(g_defaultVerticalFill),
m_horizontalFill(g_defaultHorizontalFill),
m_verticalAlign(g_defaultVAlign),
m_horizontalAlign(g_defaultHAlign),
m_easyGluePrintActive(true),
m_easyGlueMarginVisible(true),
m_easyGlueMarginMm(g_defaultEasyGlueMarginMm),
m_colorSchemeName(g_defaultColorSchemeName)
{	
	
}

Banner::~Banner()
{
}

Gdiplus::RectF Banner::CalcRect(const Gdiplus::RectF& rcClientArea) const
{
	REAL topMargin = 0.0f;
	REAL leftMargin = 0.0f;
	REAL height = rcClientArea.Height * (m_verticalFill / 100.0f);
	REAL width = rcClientArea.Width  * (m_horizontalFill / 100.0f);
	
	switch (m_horizontalAlign)
	{
		case BannerHorizontalAlignment::Center:
			leftMargin = rcClientArea.Width / 2.0f - width / 2.0f;
			break;
		case BannerHorizontalAlignment::Left:
			leftMargin = 0.0f;
			break;
		case BannerHorizontalAlignment::Right:
			leftMargin = rcClientArea.Width - width;
			break;
	}

	switch (m_verticalAlign)
	{
		case BannerVerticalAlignment::Center:
			topMargin = rcClientArea.Height / 2.0f - height / 2.0f;
			break;
		case BannerVerticalAlignment::Top: 
			topMargin = 0.0f;
			break;
		case BannerVerticalAlignment::Bottom: 
			topMargin = rcClientArea.Height - height;
			break;
	}
	
	return RectF(rcClientArea.X + leftMargin, rcClientArea.Y + topMargin, width, height);
}

Gdiplus::RectF Banner::CalcRect(const LPRECT rcClient) const
{
	const RectF rcClientArea((REAL) rcClient->left,
		(REAL) rcClient->top,
		(REAL) (rcClient->right - rcClient->left),
		(REAL) (rcClient->bottom - rcClient->top));

	return CalcRect(rcClientArea);
}

void Banner::SetPageCount(int xAxisPageCount, int yAxisPageCount)
{
	m_pageCountXAxis = xAxisPageCount;
	m_pageCountYAxis = yAxisPageCount;
}

Gdiplus::Size Banner::GetSizeMm() const
{	
	const int printW = App()->GetPrintableAreaMm().Width;
	const int printH = App()->GetPrintableAreaMm().Height;
	const int easyGlueMargin = m_easyGluePrintActive ? m_easyGlueMarginMm : 0;
	return (Gdiplus::Size(
		((m_pageCountXAxis - 1)  * (printW - easyGlueMargin)) +  printW,
		((m_pageCountYAxis - 1)  * (printH - easyGlueMargin)) +  printH));
}

void Banner::PaintOn(HDC hdc, const LPRECT rcClient, int printPageX, int printPageY)
{
	Graphics gr(hdc);
	gr.SetPageUnit(Gdiplus::Unit::UnitPixel);
	gr.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);

	bool isPrinting = (printPageX != -1) && (printPageY != -1);

	const RectF rcClientArea((REAL) rcClient->left,
		(REAL) rcClient->top,
		(REAL) (rcClient->right - rcClient->left),
		(REAL) (rcClient->bottom - rcClient->top));

	if (App()->GetSettings()->debugDrawBoundingRects)
		gr.DrawRectangle(&Pen(Color::Blue), rcClientArea);
	
	const RectF bannerRect = CalcRect(rcClientArea);
	REAL leftMargin = bannerRect.X - rcClientArea.X;
	REAL topMargin = bannerRect.Y - rcClientArea.Y;

	// Zoom on the banner area matching the page to print if necessary
	//

	gr.TranslateTransform(bannerRect.X, bannerRect.Y);

	const REAL cpxEasyGlueMargin = m_easyGlueMarginMm / MM_PER_INCH * gr.GetDpiX();
	const REAL cpyEasyGlueMargin = m_easyGlueMarginMm / MM_PER_INCH * gr.GetDpiY();

	if (isPrinting)
	{
		// To do zoom, let p = center of rectangle delimiting the graphics
		// area targeted for the current page.
		// p' = translate p to center of physical page
		// scale to sx/sy factors matching the number of printout pages		
	
		// Calculate the desired view area to focus on

		float offsetEasyGlueX = ((printPageX > 0) ? cpxEasyGlueMargin : 0.0f);
		float offsetEasyGlueY = ((printPageY > 0) ? cpxEasyGlueMargin : 0.0f);
		float pctX = ((float) printPageX / m_pageCountXAxis);
		float pctY = ((float) printPageY / m_pageCountYAxis);

		const float sx = (float) GetSizeMm().Width / (App()->GetPrintableAreaMm().Width * m_pageCountXAxis);
		const float sy = (float) GetSizeMm().Height / (App()->GetPrintableAreaMm().Height * m_pageCountYAxis);		
		const float tx = printPageX * (-rcClientArea.Width + cpxEasyGlueMargin);
		const float ty = printPageY * (-rcClientArea.Height + cpyEasyGlueMargin);

		gr.TranslateTransform(-leftMargin, -topMargin);
		gr.TranslateTransform(tx, ty);
		gr.ScaleTransform(m_pageCountXAxis * sx, m_pageCountYAxis * sy);
		gr.TranslateTransform(leftMargin, topMargin);
	}

	// The banner coordinate space is divided by number of lines, considering the current layout.
	// Each line has it's own local space with x+/y+ pointing left and down in display.

	RectF line1Rect, line2Rect;
	GetLineRects(bannerRect, line1Rect, line2Rect);
	
	m_topLine->DrawOn(gr, line1Rect);

	if (m_layout != BannerLayout::SingleLine)
	{	
		gr.TranslateTransform(0, line1Rect.Height);
		m_bottomLine->DrawOn(gr, line2Rect);
	}

	// Draw EasyGlue Margin, if visible and active

	if (isPrinting && m_easyGluePrintActive && m_easyGlueMarginVisible)
	{
		gr.ResetTransform();

		Pen pen(Color::Black, 0.25f / MM_PER_INCH * gr.GetDpiY());
		pen.SetDashStyle(DashStyleDashDotDot);

		if (printPageX < m_pageCountXAxis - 1)
		{
			gr.DrawLine(&pen, rcClientArea.Width - cpxEasyGlueMargin, 0.0f, rcClientArea.Width - cpxEasyGlueMargin, rcClientArea.Height);
		}

		if (printPageY < m_pageCountYAxis - 1)
		{
			gr.DrawLine(&pen, 0.0f, rcClientArea.Height - cpyEasyGlueMargin, rcClientArea.Width, rcClientArea.Height - cpyEasyGlueMargin);
		}
	}
}

void Banner::GetLineRects(const RectF& bannerRect, RectF& rcLine1, RectF& rcLine2, 
						  bool useClientWindowCoordinates) const
{
	const REAL line1Height = g_proportionTable.at(m_layout).first * bannerRect.Height;
	const REAL line2Height = g_proportionTable.at(m_layout).second * bannerRect.Height;
	
	if (useClientWindowCoordinates)
	{
		rcLine1 = RectF(bannerRect.X, 
			bannerRect.Y, 
			bannerRect.Width, 
			line1Height);
		rcLine2 = RectF(bannerRect.X, 
			bannerRect.Y + line1Height + 1, 
			bannerRect.Width, 
			line2Height);
	}
	else
	{
		rcLine1 = RectF(0, 0, bannerRect.Width, line1Height);
		rcLine2 = RectF(0, 0, bannerRect.Width, line2Height);
	}
}

void Banner::Redraw()
{
	InvalidateRect(*App()->GetMainWindow(), NULL, FALSE);
}

void Banner::RegenPathAndRedraw()
{
	m_topLine->InvalidatePath();
	m_bottomLine->InvalidatePath();
	InvalidateRect(*App()->GetMainWindow(), NULL, FALSE);
}

// Version 2 stores the extrusion direction independently of the shaded face.
static const pair<BlockDirection, const wchar_t*> blockDirections[] = {
	{ BlockDirection::TopLeft, L"Top-Left" },
	{ BlockDirection::TopRight, L"Top-Right" },
	{ BlockDirection::BottomLeft, L"Bottom-Left" },
	{ BlockDirection::BottomRight, L"Bottom-Right" }
};

// A version 1 file can omit colors. Prepend the original defaults so
// explicitly saved properties still take precedence during loading.
static void AddDefaultColor(pugi::xml_node effect, ColorPropertyClass id, const wchar_t* value)
{
	auto color = effect.prepend_child(L"ColorProperty");
	color.append_attribute(L"class").set_value(ColorPropertyClassToW(id));
	color.append_attribute(L"value").set_value(value);
}

static bool MigrateEffect(pugi::xml_node effect)
{
	auto name = effect.attribute(L"Name");
	const wstring original = name.value();
	if (original == L"Two Outlines")
		return name.set_value(L"Two Outline Letters");
	if (original == L"Rear Shadow" || original == L"Fore Shadow")
	{
		AddDefaultColor(effect, ColorPropertyClass::Face, L"Violet");
		AddDefaultColor(effect, ColorPropertyClass::Shadow, L"Black");
		AddDefaultColor(effect, ColorPropertyClass::Shadow_Outline, L"Black");
		return name.set_value((original + L" (DOS)").c_str());
	}

	for (const auto& direction : blockDirections)
	{
		if (original == wstring(L"Block ") + direction.second)
		{
			AddDefaultColor(effect, ColorPropertyClass::Face, L"Violet");
			AddDefaultColor(effect, ColorPropertyClass::Face_Outline, L"Black");
			AddDefaultColor(effect, ColorPropertyClass::Shade_1, L"Orange 1");
			AddDefaultColor(effect, ColorPropertyClass::Shade_2, L"Orange 2");
			AddDefaultColor(effect, ColorPropertyClass::Shade_3, L"Orange 3");
			AddDefaultColor(effect, ColorPropertyClass::Shade_4, L"Orange 4");
			AddDefaultColor(effect, ColorPropertyClass::Shade_5, L"Orange 5 Pure");
			AddDefaultColor(effect, ColorPropertyClass::Shade_6, L"Orange 6");
			effect.append_attribute(L"Direction").set_value(direction.second);
			return name.set_value(L"Shaded Block");
		}
	}
	return false;
}

bool Banner::Serialize(const std::wstring & file) const
{
	//
	// I18N Warning: We always store English names from shape and other tables
	//

	pugi::xml_document doc;
	auto root = doc.append_child(L"CartelManiaFile");
	root.append_attribute(L"version").set_value(m_documentVersion);

	auto lineLayoutNode = root.append_child(L"LineLayout");
	lineLayoutNode.append_attribute(L"type").set_value((int) m_layout);

	auto pageLayoutNode = root.append_child(L"PageLayout");
	pageLayoutNode.append_attribute(L"PageCountX").set_value(m_pageCountXAxis);
	pageLayoutNode.append_attribute(L"PageCountY").set_value(m_pageCountYAxis);
	pageLayoutNode.append_attribute(L"VFill").set_value(m_verticalFill);
	pageLayoutNode.append_attribute(L"HFill").set_value(m_horizontalFill);
	pageLayoutNode.append_attribute(L"VAlign").set_value((int) m_verticalAlign);
	pageLayoutNode.append_attribute(L"HAlign").set_value((int) m_horizontalAlign);
	pageLayoutNode.append_attribute(L"EasyGlueEnable").set_value(m_easyGluePrintActive);
	pageLayoutNode.append_attribute(L"EasyGlueVisible").set_value(m_easyGlueMarginVisible);
	pageLayoutNode.append_attribute(L"EasyGlueMarginMm").set_value(m_easyGlueMarginMm);

	SerializeBannerLine(root, L"TopLine", *m_topLine);
	SerializeBannerLine(root, L"BottomLine", *m_bottomLine);
	
	if (!doc.save_file(file.c_str()))
	{
		return false;
	}

	return true;
}

void Banner::SerializeBannerLine(pugi::xml_node &root, const std::wstring nodeName, const BannerLine& bannerLine) const
{
	auto lineNode = root.append_child(nodeName.c_str());
	lineNode.append_child(L"Text").append_child(pugi::node_pcdata).set_value(bannerLine.GetText().c_str());
	auto font = lineNode.append_child(L"Font");
	font.append_child(pugi::node_pcdata).set_value(bannerLine.GetFontName().c_str());
	if (bannerLine.IsFontStyleBold())
		font.append_attribute(L"Bold").set_value(true);
	lineNode.append_attribute(L"Shape").set_value(bannerLine.GetShapeName().c_str());
	auto fxNode = lineNode.append_child(L"Effect");
	fxNode.append_attribute(L"Name").set_value(bannerLine.GetTextFxName().c_str());
	if (m_documentVersion == 2 && bannerLine.GetTextFxName() == L"Shaded Block")
	{
		const auto block = static_cast<const TextFxBlock*>(bannerLine.GetTextFx());
		for (const auto& direction : blockDirections)
		{
			if (direction.first == block->GetDirection())
				fxNode.append_attribute(L"Direction").set_value(direction.second);
		}
	}

	for (int i = 0; i < bannerLine.GetTextFx()->GetColorPropertyCount(); ++i)
	{
		auto colorPropName = bannerLine.GetTextFx()->GetColorPropertyItem(i).GetClassString();
		auto colorValueName = bannerLine.GetTextFx()->GetColorPropertyItem(i).GetValue();
		auto colorPropNode = fxNode.append_child(L"ColorProperty");
		colorPropNode.append_attribute(L"class").set_value(colorPropName);
		colorPropNode.append_attribute(L"value").set_value(colorValueName.c_str());
	}
}

bool Banner::DeserializeBannerLine(pugi::xml_node &root, const std::wstring nodeName, BannerLine& bannerLine)
{
	auto lineNode = root.child(nodeName.c_str());
	if (lineNode.empty())
		return false;

	auto shape = lineNode.attribute(L"Shape");
	auto text = lineNode.child(L"Text").text();
	auto font = lineNode.child(L"Font");
	auto effectNode = lineNode.child(L"Effect");
	auto effectName = effectNode.attribute(L"Name");

	if (shape.empty() || text.empty() || font.text().empty() || effectNode.empty() || effectName.empty())
		return false;

	try
	{
		App()->GetShapeTable()->LookupName(shape.value());
		bannerLine.SetTextFx(effectName.value());
		auto direction = effectNode.attribute(L"Direction");
		if (direction)
		{
			if (bannerLine.GetTextFxName() != L"Shaded Block" || root.attribute(L"version").as_int() != 2)
				return false;
			auto entry = find_if(begin(blockDirections), end(blockDirections),
				[&](const pair<BlockDirection, const wchar_t*>& item)
				{
					return wcscmp(item.second, direction.value()) == 0;
				});
			if (entry == end(blockDirections))
				return false;
			static_cast<TextFxBlock*>(bannerLine.GetTextFx())->SetDirection(entry->first);
		}
	}
	catch (...)
	{
		return false;
	}

	bannerLine.SetText(text.get());
	bannerLine.SetFontName(font.text().get());
	bannerLine.SetFontStyleBold(font.attribute(L"Bold").as_bool(false));
	bannerLine.SetShapeName(shape.value());

	for (auto& fxNode : effectNode.children(L"ColorProperty"))
	{
		ColorPropertyClass fxClass;
		auto fxClassAttr = fxNode.attribute(L"class");
		auto fxValueAttr = fxNode.attribute(L"value");

		if (fxClassAttr.empty() || fxValueAttr.empty() || !ColorPropertyClassFromW(fxClassAttr.value(), fxClass))
			return false;

		try
		{
			bannerLine.GetTextFx()->GetColorPropertyValue(fxClass);
			App()->GetColorTable()->LookupName(fxValueAttr.value());
		}
		catch (...)
		{
			return false;
		}

		bannerLine.GetTextFx()->SetColorPropertyValue(fxClass, fxValueAttr.value());
	}

	bannerLine.InvalidatePath();
	return true;
}

bool Banner::Deserialize(const std::wstring& file, ptrdiff_t& error_offset)
{
	error_offset = 0;

	pugi::xml_document doc;
	auto result = doc.load_file(file.c_str());

	if (result.status != pugi::status_ok)
	{
		error_offset = result.offset;
		return false;
	}

	auto root = doc.child(L"CartelManiaFile");
	const int version = root.attribute(L"version").as_int();
	if (version != 1 && version != 2)
		return false;

	if (version == 1)
	{
		auto topEffect = root.child(L"TopLine").child(L"Effect");
		auto bottomEffect = root.child(L"BottomLine").child(L"Effect");
		if (topEffect.attribute(L"Direction") || bottomEffect.attribute(L"Direction"))
			return false;
		const bool top = MigrateEffect(topEffect);
		const bool bottom = MigrateEffect(bottomEffect);
		if (top || bottom)
			root.attribute(L"version").set_value(2);
	}

	auto lineLayoutNode = root.child(L"LineLayout");
	auto pageLayoutNode = root.child(L"PageLayout");
	if (lineLayoutNode.empty() || pageLayoutNode.empty())
	{
		return false;
	}

	auto layout = lineLayoutNode.attribute(L"type").as_int(static_cast<int>(g_defaultBannerLayout));
	auto pageCountX = pageLayoutNode.attribute(L"PageCountX").as_int(g_defaultNumPagesWide);
	auto pageCountY = pageLayoutNode.attribute(L"PageCountY").as_int(g_defaultNumPagesTall);
	auto vFill = pageLayoutNode.attribute(L"VFill").as_int(g_defaultVerticalFill);
	auto hFill = pageLayoutNode.attribute(L"HFill").as_int(g_defaultHorizontalFill);
	auto vAlign = pageLayoutNode.attribute(L"VAlign").as_int(static_cast<int>(g_defaultVAlign));
	auto hAlign = pageLayoutNode.attribute(L"HAlign").as_int(static_cast<int>(g_defaultHAlign));
	auto easyGlueActive = pageLayoutNode.attribute(L"EasyGlueEnable").as_bool(true);
	auto easyGlueVisible = pageLayoutNode.attribute(L"EasyGlueVisible").as_bool(true);
	auto easyGlueMarginMm = pageLayoutNode.attribute(L"EasyGlueMarginMm").as_int(g_defaultEasyGlueMarginMm);

	if (g_proportionTable.find(static_cast<BannerLayout>(layout)) == g_proportionTable.end() ||
		vAlign < static_cast<int>(BannerVerticalAlignment::Top) || vAlign > static_cast<int>(BannerVerticalAlignment::Bottom) ||
		hAlign < static_cast<int>(BannerHorizontalAlignment::Left) || hAlign > static_cast<int>(BannerHorizontalAlignment::Right) ||
		pageCountX < 1 || pageCountX > 60 || pageCountY < 1 || pageCountY > 60 ||
		vFill < 10 || vFill > 100 || hFill < 10 || hFill > 100 ||
		easyGlueMarginMm < 5 || easyGlueMarginMm > 150)
	{
		return false;
	}

	BannerLine topLine(g_defaultTopLineText, g_defaultTopLineText, g_defaultFontFamilyName, FontStyleRegular, g_defaultFxName);
	BannerLine bottomLine(g_defaultBottomLineText, g_defaultBottomLineText, g_defaultFontFamilyName, FontStyleRegular, g_defaultFxName);

	if (!DeserializeBannerLine(root, L"TopLine", topLine) ||
		!DeserializeBannerLine(root, L"BottomLine", bottomLine))
	{
		return false;
	}

	m_documentVersion = root.attribute(L"version").as_int();
	m_layout = static_cast<BannerLayout>(layout);
	m_pageCountXAxis = pageCountX;
	m_pageCountYAxis = pageCountY;
	m_verticalFill = vFill;
	m_horizontalFill = hFill;
	m_verticalAlign = static_cast<BannerVerticalAlignment>(vAlign);
	m_horizontalAlign = static_cast<BannerHorizontalAlignment>(hAlign);
	m_easyGluePrintActive = easyGlueActive;
	m_easyGlueMarginVisible = easyGlueVisible;
	m_easyGlueMarginMm = easyGlueMarginMm;
	*m_topLine = std::move(topLine);
	*m_bottomLine = std::move(bottomLine);

	return true;
}
