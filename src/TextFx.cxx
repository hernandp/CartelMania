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
#include "TextFx.h"
#include "bannerline.h"
#include "AppSettings.h"
#include "Geometry.h"
#include "colorTable.h"
#include "CartelManiaApp.h"
#include "debug.h"
#include "vld.h"

using namespace Gdiplus;
using namespace std;

extern AppSettings g_globalSettings;

//-----------------------------------------------------------------------------

void TextFx::SetColorPropertyValue(ColorPropertyClass id, std::wstring colorName)
{
	auto it = std::find_if(m_colorPropList.begin(), m_colorPropList.end(),
		[id](ColorProperty& cp)
	{
		return (cp.GetClass() == id);
	}
	);

	if (it != m_colorPropList.end())
	{
		it->SetValue(colorName);
	}
}

//-----------------------------------------------------------------------------

std::wstring TextFx::GetColorPropertyValue(ColorPropertyClass id)
{
	auto it = std::find_if(m_colorPropList.begin(), m_colorPropList.end(),
		[id](ColorProperty& cp)
	{
		return (cp.GetClass() == id);
	}
	);

	if (it != m_colorPropList.end())
	{
		return it->GetValue();
	}
	else
	{
		throw (invalid_argument("invalid color property class ID"));
	}
}

//-----------------------------------------------------------------------------

void TextFx::AddColorPropDefault()
{
	m_colorPropList.emplace_back(ColorPropertyClass::Background, L"White");
	m_colorPropList.emplace_back(ColorPropertyClass::Background_Outline, L"Black");
	m_colorPropList.emplace_back(ColorPropertyClass::Face, L"Violet");
}

void TextFx::DrawLineBackground(Graphics& gr, const RectF& lineRect)
{
	auto bgColor = GetColorPropertyValue(ColorPropertyClass::Background);
	auto outColor = GetColorPropertyValue(ColorPropertyClass::Background_Outline);
	gr.FillRectangle(App()->GetBrushFromColorTable(bgColor), lineRect);
	gr.DrawRectangle(&Pen(App()->GetBrushFromColorTable(outColor), 1.0f), lineRect);
}

//-----------------------------------------------------------------------------

void TextFx::AlignScalePath(vector<GraphicsPath*> pathList, const RectF& lineRect,
	AlignMode alignMode)
{
	XASSERT(pathList.size() > 0);
	RectF maxBounds;
	pathList[0]->GetBounds(&maxBounds);

	for (const auto& path : pathList)
	{
		RectF bounds;
		path->GetBounds(&bounds);
		RectF::Union(maxBounds, maxBounds, bounds);
	}

	// Set alignment
	//
	Matrix vAlign;
	switch (alignMode)
	{
		case AlignMode::Center:
			vAlign.Translate(
				(lineRect.Width / 2 - maxBounds.Width / 2) - maxBounds.X, 
				(lineRect.Height / 2 - maxBounds.Height / 2) - maxBounds.Y
			);
			break;

		case AlignMode::BottomRight:
			// to-do ? 
			break;

		case AlignMode::TopLeft:
			// to-do ?
			break;
	}
	Matrix mScale;
	switch (App()->GetBanner()->GetScalePolicy())
	{
		case  ScalePolicy::KeepAspect:
		
			break;

		case ScalePolicy::ScaleToFit:
			mScale.Translate(lineRect.Width / 2.0f, lineRect.Height / 2.0f);
			mScale.Scale(lineRect.Width / maxBounds.Width, lineRect.Height / maxBounds.Height);
			mScale.Translate(-lineRect.Width / 2.0f, -lineRect.Height / 2.0f);
			break;
	}

	const REAL s = CalcAspectRatioToFit(maxBounds.Width, maxBounds.Height, lineRect.Width, lineRect.Height);	

	for (const auto& path : pathList)
	{
		path->Transform(&vAlign);
		path->Transform(&mScale);
	}
}

/************************************************************************/
//
// Effect implementations start here                                    
//
/************************************************************************/

//-----------------------------------------------------------------------------
//
// Solid Effect
//
//-----------------------------------------------------------------------------

void TextFxSolid::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	auto source = line.GetPathCopy();
	if (m_style == Style::Italic)
	{
		Matrix slant;
		slant.Shear(-0.35f, 0);
		source->Transform(&slant);
	}
	DrawFace(line, gr, lineRect, *source, false);
}

void TextFx::FitFace(GraphicsPath& path, const RectF& lineRect, float width)
{
	RectF fit = lineRect;
	fit.Inflate(-width / 2, -width / 2);
	AlignScalePath({ &path }, fit);
	Matrix offset;
	offset.Translate(width / 2, width / 2);
	path.Transform(&offset);
}

void TextFxSolid::DrawFace(BannerLine& line, Graphics& gr, const RectF& lineRect,
	GraphicsPath& source, bool blended)
{
	DrawLineBackground(gr, lineRect);
	if (!source.GetPointCount() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	auto path = unique_ptr<GraphicsPath>(ShapePath(source,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	if (blended)
		path->SetFillMode(FillModeWinding);

	// Reserve half a stroke on each edge of the fitted face.
	const REAL stroke = m_style == Style::ThickOutline ? 0.055f : 0.01f;
	const REAL width = (min)(lineRect.Width, lineRect.Height) * stroke * (blended ? 2 : 1);
	FitFace(*path, lineRect, width);

	auto faceColor = GetColorPropertyValue(ColorPropertyClass::Face);
	auto faceOutline = GetColorPropertyValue(ColorPropertyClass::Face_Outline);
	Pen outline(App()->GetBrushFromColorTable(faceOutline), width);
	outline.SetLineJoin(LineJoinRound);

	// The combined winding fill covers strokes inside overlapping letters.
	if (blended)
		gr.DrawPath(&outline, path.get());
	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(faceColor), path.get());
	if (!blended)
		gr.DrawPath(&outline, path.get());

	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);

	if (App()->GetSettings()->debugDrawBoundingRects)
	{
		RectF rcbPath;
		path->GetBounds(&rcbPath);

		gr.DrawRectangle(&Pen(Color::Red, 2), rcbPath);
	}
}

//-----------------------------------------------------------------------------
//
// Two Outline effect
//
//-----------------------------------------------------------------------------

void TextFxTwoOutlines::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	if (m_mode != OutlineMode::Legacy)
	{
		DrawContours(line, gr, lineRect, m_mode, false);
		return;
	}

	// Preserve the original fixed-width strokes for saved Two Outlines banners.
	auto path = line.GetPathCopy();

	path = unique_ptr<GraphicsPath>(ShapePath(*line.GetPath(), 
		App()->GetShapeTable()->LookupName(line.GetShapeName()), 
		lineRect));
	AlignScalePath({ path.get() }, lineRect);

	// Bounding rects

	DrawLineBackground(gr, lineRect);

	auto faceColor = GetColorPropertyValue(ColorPropertyClass::Face);
	auto innerOutline = GetColorPropertyValue(ColorPropertyClass::Inner_Outline);
	auto outerOutline = GetColorPropertyValue(ColorPropertyClass::Outer_Outline);
	
	// TODO: Adjustable outline sizes
	//
	Pen penIn(App()->GetBrushFromColorTable(innerOutline), 8);
	Pen penOut(App()->GetBrushFromColorTable(outerOutline), 4);
	const Brush* brush = App()->GetBrushFromColorTable(faceColor);
	penIn.SetAlignment(PenAlignmentInset);
	penOut.SetAlignment(PenAlignmentInset);
	gr.FillPath(brush, path.get());
	gr.DrawPath(&penIn, path.get());
	gr.DrawPath(&penOut, path.get());
	
}

//-----------------------------------------------------------------------------
// 
// Shadow 
//
//-----------------------------------------------------------------------------

TextFxShadow::TextFxShadow(ShadowType shType) : m_shadowType(shType)
{
	const wchar_t* shadow = L"Black";
	if (shType == ShadowType::Baseline)
		SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	else if (shType == ShadowType::DosFore)
	{
		SetColorPropertyValue(ColorPropertyClass::Face, L"Orange 2");
		shadow = L"Serpentine";
	}
	m_colorPropList.emplace_back(ColorPropertyClass::Shadow, shadow);
	m_colorPropList.emplace_back(ColorPropertyClass::Shadow_Outline, shadow);
	m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"Black");
}

//-----------------------------------------------------------------------------

void TextFxShadow::ProjectShadow(GraphicsPath& face, GraphicsPath& shadow, const RectF& rect, float width)
{
	const bool baseline = m_shadowType == ShadowType::Baseline;
	const bool fore = m_shadowType == ShadowType::DosFore;

	// The baseline projection touches the bottom edge. The other two start
	// slightly below it, with the foreground reflection inverted vertically.
	const REAL rise = baseline ? 0.45f : 0.34f;
	const REAL gap = baseline ? 0.0f : 0.02f;
	const REAL height = (rect.Height - width) / (1 + gap + (fore ? rise : 0));
	const REAL reach = (min)(height * (baseline ? 0.90f : 0.96f), (rect.Width - width) * 0.5f);
	RectF fit = rect;
	fit.Width -= reach;
	fit.Height = height + width;
	FitFace(face, fit, width);
	if (!fore)
	{
		Matrix offset;
		offset.Translate(reach, 0);
		face.Transform(&offset);
	}

	RectF bounds;
	face.GetBounds(&bounds);
	if (bounds.Height <= 0)
		return;
	const REAL bottom = bounds.GetBottom();
	const REAL shift = baseline ? 0 : reach / 48;
	const REAL shear = (fore ? -1 : 1) * (reach - shift) / bounds.Height;
	const REAL scale = fore ? -rise : rise;
	Matrix projection(1, 0, shear, scale, (fore ? shift : -shift) - shear * bottom,
		(1 - scale) * bottom + gap * bounds.Height);
	shadow.AddPath(&face, FALSE);
	shadow.Transform(&projection);
}

//-----------------------------------------------------------------------------

void TextFxShadow::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (!line.GetPath()->GetPointCount() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	auto path = unique_ptr<GraphicsPath>(ShapePath(*line.GetPath(),
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	auto shadowPath = make_unique<GraphicsPath>();
	REAL width = 1;
	if (m_shadowType == ShadowType::Rear || m_shadowType == ShadowType::Fore)
	{
		// Preserve the original warp and joint fitting for existing documents.
		shadowPath.reset(path->Clone());
		RectF bounds;
		path->GetBounds(&bounds);
		const float theta = (m_shadowType == ShadowType::Rear) ? 70.0f : 250.0f;
		const REAL dx = bounds.Height * sinf(Deg2Rad(theta));
		const REAL dy = bounds.Height - (bounds.Height * cosf(Deg2Rad(theta)));
		PointF destPoints[] = {
			{ bounds.X - dx, bounds.Y + dy },
			{ bounds.X + bounds.Width - dx, bounds.Y + dy },
			{ bounds.X, bounds.Y + bounds.Height }
		};
		shadowPath->Warp(destPoints, 3, bounds);
		AlignScalePath({ path.get(), shadowPath.get() }, lineRect);
	}
	else
	{
		width = (min)(lineRect.Width, lineRect.Height) * 0.006f;
		ProjectShadow(*path, *shadowPath, lineRect, width);
	}

	// Shadow

	auto shadowColor = GetColorPropertyValue(ColorPropertyClass::Shadow);
	auto shadowOutline = GetColorPropertyValue(ColorPropertyClass::Shadow_Outline);

	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(shadowColor), shadowPath.get());

	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *shadowPath);

	gr.DrawPath(&Pen(App()->GetBrushFromColorTable(shadowOutline), width), shadowPath.get());

	// Face

	auto faceColor = GetColorPropertyValue(ColorPropertyClass::Face);
	auto faceOutline = GetColorPropertyValue(ColorPropertyClass::Face_Outline);

	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(faceColor), path.get());

	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);

	gr.DrawPath(&Pen(App()->GetBrushFromColorTable(faceOutline), width), path.get());

	// Bounding rects

	if (App()->GetSettings()->debugDrawBoundingRects)
	{
		RectF rcbPath, rcbShadow;
		path->GetBounds(&rcbPath);
		shadowPath->GetBounds(&rcbShadow);

		gr.DrawRectangle(&Pen(Color::Red, 2), rcbPath);
		gr.DrawRectangle(&Pen(Color::Green, 2), rcbShadow);
	}
}

//-----------------------------------------------------------------------------

static void BuildLetterPath(BannerLine& line, GraphicsPath& source, REAL spacing, bool trace);

TextFxBlock::TextFxBlock(BlockDirection blockDir, Style style) : m_blockDir(blockDir), m_style(style)
{
	if (style == Style::Shaded)
	{
		SetColorPropertyValue(ColorPropertyClass::Face, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"White");
		m_colorPropList.emplace_back(ColorPropertyClass::Side_Outline, L"White");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_1, L"Night Sky");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_2, L"Green 6");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_3, L"Blue 6");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_4, L"Purple 5 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_5, L"Dark Red");
		m_colorPropList.emplace_back(ColorPropertyClass::Shade_6, L"Black");
		return;
	}

	const wchar_t* face = L"Aqua";
	const wchar_t* outline = L"Black";
	const wchar_t* sides = L"Blue 2";
	const wchar_t* edge = L"Black";
	switch (blockDir)
	{
		case BlockDirection::TopLeft:
			break;
		case BlockDirection::TopRight:
			face = outline = L"White";
			sides = L"Black";
			break;
		case BlockDirection::BottomRight:
			face = L"Red";
			outline = L"Green 6";
			sides = L"Black";
			edge = L"White";
			break;
		case BlockDirection::BottomLeft:
			face = L"Lime";
			outline = L"Yellow 4 Pure";
			sides = L"Violet";
			edge = L"White";
			break;
	}
	SetColorPropertyValue(ColorPropertyClass::Face, face);
	m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, outline);
	m_colorPropList.emplace_back(ColorPropertyClass::Sides, sides);
	m_colorPropList.emplace_back(ColorPropertyClass::Side_Outline, edge);
}

// Sweep each closed contour separately, including the counters. Give every
// quadrilateral the same winding so overlapping side panels stay filled.
static void BuildBlockSides(const PathData& data, PointF delta, GraphicsPath& sides,
	GraphicsPath& edges, GraphicsPath* face)
{
	int start = 0;
	for (int end = 0; end < data.Count; ++end)
	{
		if (!(data.Types[end] & PathPointTypeCloseSubpath))
			continue;
		for (int i = start; i <= end; ++i)
		{
			const PointF a = data.Points[i];
			const PointF b = data.Points[i == end ? start : i + 1];
			const PointF v = b - a;
			const REAL cross = v.X * delta.Y - v.Y * delta.X;
			if (cross != 0)
			{
				PointF panel[] = { a, b, b + delta, a + delta };
				if (cross < 0)
					swap(panel[1], panel[3]);
				sides.AddPolygon(panel, 4);
			}

			// Mark sharp corners without drawing seams along flattened curves.
			if (face)
			{
				const PointF u = a - data.Points[i == start ? end : i - 1];
				const REAL dot = u.X * v.X + u.Y * v.Y;
				const REAL turn = u.X * v.Y - u.Y * v.X;
				if (fabsf(turn) > dot && !face->IsVisible(a.X + delta.X * 0.04f, a.Y + delta.Y * 0.04f))
				{
					edges.StartFigure();
					edges.AddLine(a, a + delta);
				}
			}
		}
		start = end + 1;
	}
}

//-----------------------------------------------------------------------------

void TextFxBlock::DrawBlock(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (line.GetText().empty() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	const bool shaded = m_style == Style::Shaded;
	const bool left = m_blockDir == BlockDirection::TopLeft || m_blockDir == BlockDirection::BottomLeft;
	const bool up = m_blockDir == BlockDirection::TopLeft || m_blockDir == BlockDirection::TopRight;
	const REAL unit = (min)(lineRect.Width, lineRect.Height) / 198.0f;
	const REAL dx = (shaded ? 38 : 20) * unit;
	const REAL dy = (shaded ? 25 : 20) * unit;
	const PointF delta(left ? -dx : dx, up ? -dy : dy);

	RectF fit = lineRect;
	fit.Width -= dx;
	fit.Height -= dy;
	const REAL spacing = (min)(12 * unit / fit.Width, 0.4f / line.GetText().size());
	GraphicsPath source;
	BuildLetterPath(line, source, spacing, true);
	if (!source.GetPointCount())
		return;
	auto path = unique_ptr<GraphicsPath>(ShapePath(source,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	FitFace(*path, fit, 2 * unit);
	Matrix offset;
	offset.Translate(left ? dx : 0, up ? dy : 0);
	path->Transform(&offset);

	PathData data;
	path->GetPathData(&data);
	GraphicsPath edges;
	Pen edge(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Side_Outline)), 2 * unit);
	edge.SetLineJoin(LineJoinRound);
	const GraphicsState state = gr.Save();
	gr.TranslateTransform(delta.X, delta.Y);
	gr.DrawPath(&edge, path.get());
	gr.Restore(state);

	const ColorPropertyClass shades[] = {
		ColorPropertyClass::Shade_1, ColorPropertyClass::Shade_2, ColorPropertyClass::Shade_3,
		ColorPropertyClass::Shade_4, ColorPropertyClass::Shade_5, ColorPropertyClass::Shade_6
	};
	const int count = shaded ? 6 : 1;
	for (int i = 0; i < count; ++i)
	{
		const REAL depth = static_cast<REAL>(count - i) / count;
		GraphicsPath sides(FillModeWinding);
		BuildBlockSides(data, PointF(delta.X * depth, delta.Y * depth), sides, edges, i == 0 ? path.get() : nullptr);
		auto color = GetColorPropertyValue(shaded ? shades[i] : ColorPropertyClass::Sides);
		gr.FillPath(App()->GetBrushFromColorTable(color), &sides);
	}

	gr.DrawPath(&edge, &edges);
	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face)), path.get());
	Pen outline(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face_Outline)), 2 * unit);
	outline.SetLineJoin(LineJoinRound);
	gr.DrawPath(&outline, path.get());
	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);
}

//-----------------------------------------------------------------------------

void TextFxBlock::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	if (m_style != Style::Legacy)
	{
		DrawBlock(line, gr, lineRect);
		return;
	}

	const int BLOCKDEPTH = 16, NUMBLOCKS = 6;
	auto path = line.GetPathCopy();
	auto backPath = line.GetPathCopy();
	auto faceColor = GetColorPropertyValue(ColorPropertyClass::Face);
	auto faceOutline = GetColorPropertyValue(ColorPropertyClass::Face_Outline);
	
	path = unique_ptr<GraphicsPath>(ShapePath(*line.GetPath(), 
		App()->GetShapeTable()->LookupName(line.GetShapeName()),
		lineRect));

	backPath = unique_ptr<GraphicsPath>(ShapePath(*line.GetPath(), 
		App()->GetShapeTable()->LookupName(line.GetShapeName()), 
		lineRect));

	DrawLineBackground(gr, lineRect);

	Matrix mtx;
	switch (m_blockDir)
	{
		case BlockDirection::TopLeft:
			mtx.Translate(-BLOCKDEPTH * NUMBLOCKS, -BLOCKDEPTH * NUMBLOCKS);
			break;

		case BlockDirection::TopRight:
			mtx.Translate(BLOCKDEPTH * NUMBLOCKS, -BLOCKDEPTH * NUMBLOCKS);
			break;

		case BlockDirection::BottomLeft:
			mtx.Translate(-BLOCKDEPTH * NUMBLOCKS, BLOCKDEPTH * NUMBLOCKS);
			break;

		case BlockDirection::BottomRight:
			mtx.Translate(BLOCKDEPTH * NUMBLOCKS, BLOCKDEPTH * NUMBLOCKS);
			break;
	}
	
	backPath->Transform(&mtx);	
	
	AlignScalePath({ path.get(), backPath.get() }, lineRect);
	
	RectF backPathBounds, pathBounds;
	backPath->GetBounds(&backPathBounds);
	path->GetBounds(&pathBounds);
	
	float slope = (pathBounds.Y - backPathBounds.Y) / (pathBounds.X - backPathBounds.X);

	int xDist = (int) fabs(backPathBounds.X - pathBounds.X);
	std::wstring blockColor;

	for (int cx = 0; cx < xDist; cx++)
	{
		switch (int(NUMBLOCKS * (float(cx) / xDist)))
		{
			case 0: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_1); break;
			case 1: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_2); break;
			case 2: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_3); break;
			case 3: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_4); break;
			case 4: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_5); break;
			case 5: blockColor = GetColorPropertyValue(ColorPropertyClass::Shade_6); break;
		}

		mtx.Reset();
		if (m_blockDir == BlockDirection::TopLeft || m_blockDir == BlockDirection::BottomLeft)
		{
			mtx.Translate((float) cx, slope * (float) cx);
		}
		else // Top-right & bottom-right
		{
			mtx.Translate((float) -cx, -slope * (float) cx);
		}
			
		backPath->Transform(&mtx);
		gr.FillPath(App()->GetBrushFromColorTable(blockColor), backPath.get());
		mtx.Invert();
		backPath->Transform(&mtx);	
	}

	gr.DrawPath(&Pen(App()->GetBrushFromColorTable(faceOutline), 1), path.get());
	gr.FillPath(App()->GetBrushFromColorTable(faceColor), path.get());
}


//-----------------------------------------------------------------------------

TextFxPerspective::TextFxPerspective(PerspectiveDirection dir, Mode mode) :
	m_direction(dir), m_mode(mode)
{
	const bool up = dir == PerspectiveDirection::Up;
	const wchar_t* face;
	const wchar_t* outline;
	const wchar_t* sides;
	switch (mode)
	{
		case Mode::Vanishing:
			face = up ? L"Light Red" : L"Yellow 4 Pure";
			outline = up ? L"Yellow 4 Pure" : L"Black";
			sides = up ? L"Blue 6" : L"Black";
			break;
		case Mode::Zoom:
			face = up ? L"Orange 5 Pure" : L"Green 6";
			outline = up ? face : L"Aqua";
			sides = up ? L"Blue 5 Pure" : L"Brown";
			break;
		default:
			face = up ? L"Red" : L"Blue 5 Pure";
			outline = up ? L"Yellow 4 Pure" : L"White";
			sides = up ? L"Green 5 Pure" : L"Black";
			break;
	}
	SetColorPropertyValue(ColorPropertyClass::Face, face);
	m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, outline);
	m_colorPropList.emplace_back(mode == Mode::Zoom ? ColorPropertyClass::Wireframe : ColorPropertyClass::Sides, sides);
}

//-----------------------------------------------------------------------------

static void BuildProjection(const PathData& front, const PathData& rear, bool wireframe, GraphicsPath& sides)
{
	int start = 0;
	for (int end = 0; end < front.Count; ++end)
	{
		if (!(front.Types[end] & PathPointTypeCloseSubpath))
			continue;

		REAL turn = 0;
		for (int i = start; i <= end; ++i)
		{
			const int next = i == end ? start : i + 1;
			const PointF a = front.Points[i], b = front.Points[next];
			const PointF v = b - a;
			if (wireframe)
			{
				// Connect corners and sample curves by accumulated turning angle.
				// Straight edges may have many subdivision points after shaping.
				const PointF u = a - front.Points[i == start ? end : i - 1];
				turn += atan2f(u.X * v.Y - u.Y * v.X, u.X * v.X + u.Y * v.Y);
				if (i == start || fabsf(turn) >= 0.75f)
				{
					sides.StartFigure();
					sides.AddLine(a, rear.Points[i]);
					turn = 0;
				}
			}
			else
			{
				// Keep overlapping panels wound alike, including inside counters.
				const PointF delta = rear.Points[i] - a;
				PointF panel[] = { a, b, rear.Points[next], rear.Points[i] };
				if (v.X * delta.Y < v.Y * delta.X)
					swap(panel[1], panel[3]);
				sides.AddPolygon(panel, 4);
			}
		}
		start = end + 1;
	}
}

//-----------------------------------------------------------------------------

void TextFxPerspective::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (line.GetText().empty() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	const bool up = m_direction == PerspectiveDirection::Up;
	const bool zoom = m_mode == Mode::Zoom;
	const bool vanish = m_mode == Mode::Vanishing;
	const REAL scale = vanish ? 0.0f : (zoom ? 0.25f : 0.5f);
	const REAL height = lineRect.Height * (vanish ? 0.61f : (zoom ? 0.68f : 0.8f));
	const REAL width = (min)(height, lineRect.Width) * (zoom ? 0.01f : 0.007f);

	GraphicsPath source;
	const REAL spacing = (min)(height * (vanish ? 0.17f : 0.11f) / lineRect.Width, 0.4f / line.GetText().size());
	BuildLetterPath(line, source, spacing, true);
	if (!source.GetPointCount())
		return;
	auto path = unique_ptr<GraphicsPath>(ShapePath(source,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	RectF fit = lineRect;
	fit.Height = height;
	FitFace(*path, fit, width);

	// Project the already shaped face, keeping the two sets of vertices paired.
	const REAL offset = lineRect.Height - height;
	const REAL inset = zoom ? width * (1 - scale) / 2 : 0;
	Matrix projection(scale, 0, 0, scale, lineRect.Width * (1 - scale) / 2,
		up ? inset : lineRect.Height - height * scale - inset);
	auto back = unique_ptr<GraphicsPath>(path->Clone());
	back->Transform(&projection);
	if (up)
	{
		Matrix shift;
		shift.Translate(0, offset);
		path->Transform(&shift);
	}

	PathData front, rear;
	path->GetPathData(&front);
	back->GetPathData(&rear);
	GraphicsPath sides(FillModeWinding);
	BuildProjection(front, rear, zoom, sides);

	const auto color = GetColorPropertyValue(zoom ? ColorPropertyClass::Wireframe : ColorPropertyClass::Sides);
	const auto brush = App()->GetBrushFromColorTable(color);
	if (zoom)
	{
		Pen wire(brush, width);
		wire.SetLineJoin(LineJoinRound);
		gr.DrawPath(&wire, back.get());
		gr.DrawPath(&wire, &sides);
	}
	else
	{
		if (!vanish)
			gr.FillPath(brush, back.get());
		gr.FillPath(brush, &sides);
	}

	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face)), path.get());
	Pen outline(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face_Outline)), width);
	outline.SetLineJoin(LineJoinRound);
	gr.DrawPath(&outline, path.get());
	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);
}

//-----------------------------------------------------------------------------

// Sample both edges at each height so short letters can tuck under a T.
using LetterProfile = map<int, pair<REAL, REAL>>;

static LetterProfile MeasureLetter(GraphicsPath& glyph)
{
	LetterProfile edges;
	glyph.Flatten();
	PathData data;
	glyph.GetPathData(&data);
	int start = 0;
	for (int i = 0; i < data.Count; ++i)
	{
		if ((data.Types[i] & PathPointTypePathTypeMask) == PathPointTypeStart)
			start = i;
		const int next = (data.Types[i] & PathPointTypeCloseSubpath) ? start : i + 1;
		if (next == data.Count)
			break;
		PointF a = data.Points[i], b = data.Points[next];
		if (a.Y > b.Y)
			swap(a, b);
		for (int y = static_cast<int>(ceilf(a.Y)); y < b.Y; ++y)
		{
			const REAL x = a.X + (b.X - a.X) * (y - a.Y) / (b.Y - a.Y);
			auto& edge = edges.emplace(y, make_pair(x, x)).first->second;
			edge.first = (min)(edge.first, x);
			edge.second = (max)(edge.second, x);
		}
	}
	return edges;
}

static REAL LetterOrigin(const LetterProfile& profile, const map<int, REAL>& right,
	const RectF& bounds, REAL x)
{
	REAL origin = x - bounds.Width * 0.7f;
	for (const auto& row : profile)
	{
		auto previous = right.find(row.first);
		if (previous != right.end())
			origin = (max)(origin, previous->second - row.second.first + bounds.X);
	}
	return origin;
}

static void AddLetter(GraphicsPath& glyph, const wstring& text, size_t& i,
	const FontFamily& family, int style, REAL emSize)
{
	// Keep surrogate pairs and combining marks with their base character.
	const size_t start = i;
	if (IS_HIGH_SURROGATE(text[i]) && IS_LOW_SURROGATE(text[i + 1]))
		++i;
	while (i + 1 < text.size() && text[i + 1] >= 0x0300 && text[i + 1] <= 0x036f)
		++i;

	glyph.AddString(text.c_str() + start, static_cast<int>(i - start + 1),
		&family, style, emSize, PointF(0, 0), StringFormat::GenericTypographic());
}

// Positive spacing is a fraction of the fitted width. Zero uses the DOS blend overlap.
static void BuildLetterPath(BannerLine& line, GraphicsPath& source, REAL spacing, bool trace)
{
	const auto& text = line.GetText();
	FontFamily family(line.GetFontName().c_str());
	const int style = line.IsFontStyleBold() ? FontStyleBold : FontStyleRegular;
	const REAL emSize = 256.0f;
	GraphicsPath letters;
	vector<int> breaks;
	map<int, REAL> right;
	REAL x = 0;
	bool first = true;
	for (size_t i = 0; i < text.size(); ++i)
	{
		if (iswspace(text[i]))
		{
			x += emSize * 0.25f;
			first = true;
			continue;
		}

		GraphicsPath glyph;
		AddLetter(glyph, text, i, family, style, emSize);
		if (!glyph.GetPointCount())
			continue;

		LetterProfile profile;
		if (trace)
			profile = MeasureLetter(glyph);
		RectF bounds;
		glyph.GetBounds(&bounds);
		if (!first)
		{
			if (trace)
			{
				x = LetterOrigin(profile, right, bounds, x);
			}
			if (spacing > 0)
				breaks.push_back(letters.GetPointCount());
			else
				x -= (min)(emSize * 0.055f, bounds.Width * 0.35f);
		}
		if (first)
			right.clear();
		for (const auto& row : profile)
		{
			auto& edge = right[row.first];
			edge = (max)(edge, row.second.second + x - bounds.X);
		}
		Matrix position;
		position.Translate(x - bounds.X, 0);
		glyph.Transform(&position);
		letters.AddPath(&glyph, FALSE);
		x += bounds.Width;
		first = false;
	}

	if (!breaks.empty())
	{
		// Solve for the source gap so fitting the whole line preserves the requested spacing.
		RectF bounds;
		letters.GetBounds(&bounds);
		const REAL gap = bounds.Width * spacing / (1 - breaks.size() * spacing);
		PathData data;
		letters.GetPathData(&data);
		breaks.push_back(data.Count);
		for (size_t i = 0; i + 1 < breaks.size(); ++i)
		{
			for (int j = breaks[i]; j < breaks[i + 1]; ++j)
				data.Points[j].X += (i + 1) * gap;
		}
		GraphicsPath spaced(data.Points, data.Types, data.Count);
		spaced.Flatten();
		SubdividePath(spaced, source);
		return;
	}
	letters.Flatten();
	SubdividePath(letters, source);
}

void TextFxBlend::DrawLine(BannerLine& line, Graphics& gr, const RectF& bannerRect)
{
	GraphicsPath source;
	BuildLetterPath(line, source, 0, false);
	DrawFace(line, gr, bannerRect, source, true);
}

//-----------------------------------------------------------------------------

void TextFxTrace::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawContours(line, gr, lineRect, m_mode, true);
}

void TextFx::DrawContours(BannerLine& line, Graphics& gr, const RectF& lineRect,
	OutlineMode mode, bool traced)
{
	DrawLineBackground(gr, lineRect);
	if (line.GetText().empty() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	// Leave room for separate contours even on long, narrow banners.
	const REAL unit = (min)(lineRect.Height * 0.01f, lineRect.Width / (20 * line.GetText().size()));
	const REAL width = (traced ? 6 : 7) * unit;
	const REAL spacing = mode == OutlineMode::Letters ? width + 2 * unit : (traced ? 2.0f : 1.5f) * unit;
	GraphicsPath source;
	BuildLetterPath(line, source, mode == OutlineMode::Blended ? 0 : spacing / (lineRect.Width - width), true);
	if (!source.GetPointCount())
		return;

	auto path = unique_ptr<GraphicsPath>(ShapePath(source,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	path->SetFillMode(FillModeWinding);
	FitFace(*path, lineRect, width);

	// Draw each band across the entire word before filling the faces.
	// Traced effects use the background in place of the inner color.
	const auto outer = traced ? ColorPropertyClass::Face_Outline : ColorPropertyClass::Outer_Outline;
	const auto inner = traced ? ColorPropertyClass::Background : ColorPropertyClass::Inner_Outline;
	Pen outerPen(App()->GetBrushFromColorTable(GetColorPropertyValue(outer)), width);
	Pen innerPen(App()->GetBrushFromColorTable(GetColorPropertyValue(inner)), (traced ? 4 : 3) * unit);
	outerPen.SetLineJoin(LineJoinRound);
	innerPen.SetLineJoin(LineJoinRound);
	gr.DrawPath(&outerPen, path.get());
	gr.DrawPath(&innerPen, path.get());
	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face)), path.get());
	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);
}

//-----------------------------------------------------------------------------

void TextFxVibes::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (line.GetText().empty() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	// DOS Vibes has five concentric bands and a narrow gap around the face.
	const REAL unit = (min)(lineRect.Height / 180, lineRect.Width / (60 * line.GetText().size()));
	const REAL width = 26 * unit;
	GraphicsPath source;
	BuildLetterPath(line, source, 30 * unit / (lineRect.Width - width), true);
	if (!source.GetPointCount())
		return;

	auto path = unique_ptr<GraphicsPath>(ShapePath(source,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	FitFace(*path, lineRect, width);

	const pair<ColorPropertyClass, REAL> bands[] = {
		{ ColorPropertyClass::Outermost_Outline, 13 },
		{ ColorPropertyClass::Outline_2, 11 },
		{ ColorPropertyClass::Outline_3, 8 },
		{ ColorPropertyClass::Outline_4, 7 },
		{ ColorPropertyClass::Innermost_Outline, 4 },
		{ ColorPropertyClass::Background, 2 }
	};
	for (const auto& band : bands)
	{
		auto color = GetColorPropertyValue(band.first);
		Pen pen(App()->GetBrushFromColorTable(color), 2 * unit * band.second);
		pen.SetLineJoin(LineJoinRound);
		gr.DrawPath(&pen, path.get());
	}
	if (!App()->GetSettings()->debugDisableFillPath)
		gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(ColorPropertyClass::Face)), path.get());
	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *path);
}

//-----------------------------------------------------------------------------

TextFxLayer::TextFxLayer(Mode mode) : m_mode(mode)
{
	const wchar_t* front = mode == Mode::Two ? L"Yellow 4 Pure" :
		(mode == Mode::Three ? L"Red" : L"Orange 5 Pure");
	const wchar_t* back = mode == Mode::Two ? L"Blue 5 Pure" :
		(mode == Mode::Three ? L"Aqua" : L"Black");

	// Replace the default Face property with the editable front layer.
	m_colorPropList.back() = ColorProperty(ColorPropertyClass::Front_Face, front);
	m_colorPropList.emplace_back(ColorPropertyClass::Front_Face_Outline, mode == Mode::Two ? front : L"Black");
	if (mode == Mode::Three)
	{
		m_colorPropList.emplace_back(ColorPropertyClass::Middle_Face, L"Violet");
		m_colorPropList.emplace_back(ColorPropertyClass::Middle_Face_Outline, L"Black");
	}
	m_colorPropList.emplace_back(ColorPropertyClass::Back_Face, back);
	m_colorPropList.emplace_back(ColorPropertyClass::Back_Face_Outline, mode == Mode::Two ? back : L"Black");
}

//-----------------------------------------------------------------------------

void TextFxLayer::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (!line.GetPath()->GetPointCount() || lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	auto path = unique_ptr<GraphicsPath>(ShapePath(*line.GetPath(),
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));

	// Reserve the total displacement before fitting the front face.
	const int steps = m_mode == Mode::Three ? 2 : 1;
	const REAL depth = m_mode == Mode::Deep ? 0.34f : 0.10f;
	const REAL height = lineRect.Height / (1 + steps * depth * 0.85f);
	const REAL dx = (min)(height * depth, lineRect.Width * depth);
	const REAL dy = dx * 0.85f;
	RectF fit = lineRect;
	fit.Width -= steps * dx;
	fit.Height -= steps * dy;
	const REAL width = (min)(fit.Width, fit.Height) * 0.005f;
	FitFace(*path, fit, width);

	auto drawLayer = [&](int step, ColorPropertyClass face, ColorPropertyClass outline)
	{
		const GraphicsState state = gr.Save();
		gr.TranslateTransform(step * dx, step * dy);
		if (!App()->GetSettings()->debugDisableFillPath)
			gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(face)), path.get());
		Pen pen(App()->GetBrushFromColorTable(GetColorPropertyValue(outline)), width);
		pen.SetLineJoin(LineJoinRound);
		gr.DrawPath(&pen, path.get());
		if (App()->GetSettings()->debugDrawVertices)
			DrawPathVertices(gr, *path);
		gr.Restore(state);
	};

	drawLayer(steps, ColorPropertyClass::Back_Face, ColorPropertyClass::Back_Face_Outline);
	if (m_mode == Mode::Three)
		drawLayer(1, ColorPropertyClass::Middle_Face, ColorPropertyClass::Middle_Face_Outline);
	drawLayer(0, ColorPropertyClass::Front_Face, ColorPropertyClass::Front_Face_Outline);
}

//-----------------------------------------------------------------------------

TextFxCharacters::TextFxCharacters(Mode mode) : m_mode(mode)
{
	switch (mode)
	{
		case Mode::Wacky:
			SetColorPropertyValue(ColorPropertyClass::Face, L"Orange 5 Pure");
			break;
		case Mode::Rolling:
			SetColorPropertyValue(ColorPropertyClass::Face, L"Purple 2");
			SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"Purple 5 Pure");
			break;
		case Mode::Staggered:
			SetColorPropertyValue(ColorPropertyClass::Face, L"Purple 5 Pure");
			break;
		case Mode::Vertical:
			SetColorPropertyValue(ColorPropertyClass::Face, L"Olive");
			break;
	}
}

void TextFxCharacters::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	const auto& text = line.GetText();
	FontFamily family(line.GetFontName().c_str());
	const int style = line.IsFontStyleBold() ? FontStyleBold : FontStyleRegular;
	const REAL emSize = 256.0f;
	GraphicsPath capital;
	capital.AddString(L"H", 1, &family, style, emSize, PointF(0, 0), StringFormat::GenericTypographic());
	RectF capitalBounds;
	capital.GetBounds(&capitalBounds);
	const REAL capHeight = capitalBounds.Height;
	map<int, REAL> right;
	GraphicsPath letters;
	REAL x = 0;
	size_t index = 0;
	for (size_t i = 0; i < text.size(); ++i)
	{
		if (iswspace(text[i]))
		{
			x += emSize * 0.3f;
			right.clear();
			continue;
		}

		GraphicsPath glyph;
		AddLetter(glyph, text, i, family, style, emSize);
		if (!glyph.GetPointCount())
			continue;

		glyph.Flatten();
		RectF bounds;
		glyph.GetBounds(&bounds);
		PointF center(bounds.X + bounds.Width / 2, bounds.Y + bounds.Height / 2);
		REAL angle = 0;
		REAL dy = 0;
		REAL gap = capHeight * 0.06f;
		switch (m_mode)
		{
			case Mode::Wacky:
			{
				// Repeat the preview pattern so redraws and printing agree.
				const REAL angles[] = { -11, 22, -6, 4, -16 };
				const REAL offsets[] = { 0, -0.07f, 0.06f, 0, 0.08f };
				angle = angles[index % _countof(angles)];
				dy = offsets[index % _countof(offsets)] * capHeight;
				break;
			}
			case Mode::Rolling:
				angle = static_cast<REAL>(index % 16) * 22.5f;
				center.X = bounds.X + capHeight / 2;
				break;
			case Mode::Staggered:
				dy = index % 2 ? 0 : capHeight * 0.19f;
				break;
			case Mode::Vertical:
				angle = -90;
				dy = -center.Y;
				gap = capHeight * 0.16f;
				break;
		}

		Matrix rotation;
		rotation.RotateAt(angle, center);
		glyph.Transform(&rotation);
		glyph.GetBounds(&bounds);
		if (m_mode == Mode::Staggered)
		{
			// Let adjoining letters tuck under overhangs after staggering.
			Matrix shift;
			shift.Translate(0, dy);
			glyph.Transform(&shift);
			dy = 0;
			auto profile = MeasureLetter(glyph);
			if (!right.empty())
				x = LetterOrigin(profile, right, bounds, x);
			for (const auto& row : profile)
			{
				auto& edge = right[row.first];
				edge = (max)(edge, row.second.second + x - bounds.X + gap);
			}
		}
		Matrix position;
		position.Translate(x - bounds.X, dy);
		glyph.Transform(&position);
		letters.AddPath(&glyph, FALSE);
		x += bounds.Width + gap;
		++index;
	}

	GraphicsPath source;
	SubdividePath(letters, source);
	DrawFace(line, gr, lineRect, source, false);
}

//-----------------------------------------------------------------------------

TextFxDecorated::TextFxDecorated(Mode mode) : m_mode(mode)
{
	if (mode == Mode::Accordion)
	{
		SetColorPropertyValue(ColorPropertyClass::Face, L"Light Red");
		m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"Red");
		m_colorPropList.emplace_back(ColorPropertyClass::Accordion, L"Cobalt");
		m_colorPropList.emplace_back(ColorPropertyClass::Accordion_Outline, L"Aqua");
	}
	else
	{
		SetColorPropertyValue(ColorPropertyClass::Face, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Face_Outline, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Balloon_1, L"Yellow 4 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Balloon_2, L"Orange 5 Pure");
		m_colorPropList.emplace_back(ColorPropertyClass::Balloon_3, L"Violet");
		m_colorPropList.emplace_back(ColorPropertyClass::Balloon_Outline, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::String, L"Black");
		m_colorPropList.emplace_back(ColorPropertyClass::Highlight, L"White");
		m_colorPropList.emplace_back(ColorPropertyClass::Highlight_Outline, L"Black");
	}
}

// Keep all parts in one coordinate system while shaping and fitting the line.
// Each range retains its own fill and stroke when drawn back to front.
struct DecorationPath
{
	struct Part
	{
		int start;
		int count;
		ColorPropertyClass fill;
		ColorPropertyClass stroke;
	};

	GraphicsPath path;
	vector<Part> parts;

	void Add(GraphicsPath& piece, ColorPropertyClass fill, ColorPropertyClass stroke)
	{
		piece.Flatten();
		GraphicsPath detail;
		SubdividePath(piece, detail);
		if (!detail.GetPointCount())
			return;
		parts.push_back({ path.GetPointCount(), detail.GetPointCount(), fill, stroke });
		path.AddPath(&detail, FALSE);
	}
};

static void PlaceLetter(GraphicsPath& glyph, REAL height, REAL limit, REAL capHeight, bool round)
{
	RectF bounds;
	glyph.GetBounds(&bounds);
	const REAL x = bounds.X + bounds.Width / 2;
	const REAL y = bounds.Y + bounds.Height / 2;
	REAL scale = (min)(height / capHeight, limit / (max)(bounds.Width, bounds.Height));
	if (round)
	{
		// A wide letter can fit its bounding box but cross the curved shoulder.
		PathData data;
		glyph.GetPathData(&data);
		REAL radius = 0;
		for (int i = 0; i < data.Count; ++i)
			radius = (max)(radius, Length(x, y, data.Points[i].X, data.Points[i].Y));
		if (radius > 0)
			scale = (min)(scale, 39.0f / radius);
	}
	Matrix center;
	center.Scale(scale, scale);
	center.Translate(-x, -y);
	glyph.Transform(&center);
}

static void AddPanel(DecorationPath& drawing, GraphicsPath& glyph, REAL x, bool odd, REAL capHeight)
{
	using C = ColorPropertyClass;
	GraphicsPath panel;
	panel.AddRectangle(RectF(-32, -32, 64, 64));
	PlaceLetter(glyph, 38, 44, capHeight, false);
	Matrix fold;
	fold.Translate(x + 34, 43);
	fold.Shear(0, odd ? 0.3125f : -0.3125f);
	panel.Transform(&fold);
	glyph.Transform(&fold);
	drawing.Add(panel, C::Accordion, C::Accordion_Outline);
	drawing.Add(glyph, C::Face, C::Face_Outline);
}

static void AddBalloon(DecorationPath& drawing, GraphicsPath& glyph, REAL x, size_t index, REAL capHeight)
{
	using C = ColorPropertyClass;
	const C colors[] = { C::Balloon_1, C::Balloon_2, C::Balloon_3 };
	Matrix position;
	position.Translate(x + 44, index % 2 ? 25.0f : 0.0f);

	GraphicsPath body;
	body.AddBezier(0, 0, 24, 0, 43, 19, 43, 43);
	body.AddBezier(43, 43, 43, 87, 8, 74, 3, 108);
	body.AddLine(3, 108, -3, 108);
	body.AddBezier(-3, 108, -8, 74, -43, 87, -43, 43);
	body.AddBezier(-43, 43, -43, 19, -24, 0, 0, 0);
	body.CloseFigure();
	body.Transform(&position);
	drawing.Add(body, colors[index % 3], C::Balloon_Outline);

	GraphicsPath knot;
	knot.AddBezier(0, 108, -5, 105, -10, 107, -12, 114);
	knot.AddLine(-12, 114, 0, 109);
	knot.AddLine(0, 109, 12, 114);
	knot.AddBezier(12, 114, 10, 107, 5, 105, 0, 108);
	knot.CloseFigure();
	knot.Transform(&position);
	drawing.Add(knot, C::Background, C::String);

	GraphicsPath thread;
	thread.AddLine(0, 109, 0, 172);
	thread.Transform(&position);
	drawing.Add(thread, C::String, C::String);

	PlaceLetter(glyph, 65, 66, capHeight, true);
	Matrix center;
	center.Translate(0, 43);
	glyph.Transform(&center);
	glyph.Transform(&position);
	drawing.Add(glyph, C::Face, C::Face_Outline);

	GraphicsPath highlight;
	highlight.AddBezier(13, 8, 23, 8, 27, 10, 28, 21);
	highlight.AddLine(28, 21, 15, 19);
	highlight.CloseFigure();
	highlight.Transform(&position);
	drawing.Add(highlight, C::Highlight, C::Highlight_Outline);
}

void TextFxDecorated::DrawLine(BannerLine& line, Graphics& gr, const RectF& lineRect)
{
	DrawLineBackground(gr, lineRect);
	if (lineRect.Width <= 0 || lineRect.Height <= 0)
		return;

	const auto& text = line.GetText();
	FontFamily family(line.GetFontName().c_str());
	const int style = line.IsFontStyleBold() ? FontStyleBold : FontStyleRegular;
	const REAL emSize = 256.0f;
	GraphicsPath capital;
	capital.AddString(L"H", 1, &family, style, emSize, PointF(0, 0), StringFormat::GenericTypographic());
	RectF bounds;
	capital.GetBounds(&bounds);
	if (bounds.Height <= 0)
		return;

	DecorationPath drawing;
	const bool accordion = m_mode == Mode::Accordion;
	const REAL advance = accordion ? 68.0f : 88.0f;
	REAL x = 0;
	size_t index = 0;
	for (size_t i = 0; i < text.size(); ++i)
	{
		if (iswspace(text[i]))
		{
			x += advance;
			continue;
		}
		GraphicsPath glyph;
		AddLetter(glyph, text, i, family, style, emSize);
		if (!glyph.GetPointCount())
			continue;
		glyph.Flatten();
		if (accordion)
			AddPanel(drawing, glyph, x, index % 2 != 0, bounds.Height);
		else
			AddBalloon(drawing, glyph, x, index, bounds.Height);
		x += advance;
		++index;
	}
	if (!drawing.path.GetPointCount())
		return;

	drawing.path.GetBounds(&bounds);
	const REAL width = (min)(lineRect.Width / bounds.Width, lineRect.Height / bounds.Height);
	auto shaped = unique_ptr<GraphicsPath>(ShapePath(drawing.path,
		App()->GetShapeTable()->LookupName(line.GetShapeName()), lineRect));
	FitFace(*shaped, lineRect, width);

	PathData data;
	shaped->GetPathData(&data);
	for (const auto& part : drawing.parts)
	{
		GraphicsPath path(data.Points + part.start, data.Types + part.start, part.count);
		if (part.fill != ColorPropertyClass::String && !App()->GetSettings()->debugDisableFillPath)
			gr.FillPath(App()->GetBrushFromColorTable(GetColorPropertyValue(part.fill)), &path);
		Pen pen(App()->GetBrushFromColorTable(GetColorPropertyValue(part.stroke)), width);
		pen.SetLineJoin(LineJoinRound);
		gr.DrawPath(&pen, &path);
	}
	if (App()->GetSettings()->debugDrawVertices)
		DrawPathVertices(gr, *shaped);
}
