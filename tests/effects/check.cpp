#include "stdafx.h"
#include "CartelManiaApp.h"
#include "GdiPEngWrapper.h"
#include "bannerline.h"
#include "EffectToolWnd.h"

using namespace Gdiplus;

bool CheckEffect(const wchar_t* name, int index, const wchar_t* text)
{
	const wchar_t* file = L"obj/effects/roundtrip.cmania";
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetTextFx(name);
	line->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	const bool two = index >= 7;
	if (two)
	{
		line->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Outer_Outline, L"Black");
		line->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Inner_Outline, L"Aqua");
	}
	ptrdiff_t error = 0;
	Banner loaded;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error))
		return false;

	line = loaded.GetTopLine();
	if (line->GetTextFxName() != name ||
		line->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face) != L"Red")
		return false;

	if (two && (line->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Outer_Outline) != L"Black" ||
		line->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Inner_Outline) != L"Aqua"))
		return false;

	// Probe both stems below the crossbar when testing the Tr overhang.
	line->SetText(text);
	line->SetFontStyleBold(true);
	line->InvalidatePath();
	Bitmap sample(400, 200);
	Graphics gr(&sample);
	line->DrawOn(gr, RectF(0, 0, 399, 199));
	int left[2] = { 400, 400 };
	int segments = 0;
	int black = 0;
	int middle = 0;
	for (int row = 0; row < 2; ++row)
	{
		bool inside = false;
		bool seenFace = false;
		int pending = 0;
		bool outer = false;
		bool inner = false;
		bool innerBetween = false;
		for (int x = 1; x < 398; ++x)
		{
			Color pixel;
			if (sample.GetPixel(x, row ? 160 : (text[0] == L'T' ? 120 : 40), &pixel) != Ok)
				return false;
			if (pixel.GetValue() == Color::Black)
			{
				++black;
				outer = true;
				if (seenFace)
					++pending;
			}
			if (two && pixel.GetR() == 0 && pixel.GetG() > 100 && pixel.GetB() > 100)
			{
				if (!outer)
					return false;
				inner = true;
				innerBetween = seenFace;
			}
			bool red = pixel.GetR() > 200 && pixel.GetG() < 30;
			if (red && !inside)
			{
				if (two && (!inner || (seenFace && !innerBetween)))
					return false;
				middle += pending;
				pending = 0;
				seenFace = true;
				++segments;
				left[row] = (std::min)(left[row], x);
			}
			inside = red;
		}
	}
	printf("Effect %d: %d face runs, %d outline pixels, %d slant\n",
		index, segments, black, left[0] - left[1]);
	if (index >= 4 && ((index == 4 || index == 7) != (middle > 0) || black < 2))
		return false;
	return segments == (index == 3 || index == 6 || index == 9 ? 2 : 4) &&
		(index == 2 ? left[0] > left[1] : left[0] == left[1]) &&
		(index == 1 ? black > 30 : two || black < 30);
}

bool CheckBandsAndLayers(const wchar_t* name)
{
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetText(L"I");
	line->SetTextFx(name);
	auto fx = line->GetTextFx();
	const bool vibes = line->GetTextFxName() == L"Vibes";
	const bool three = line->GetTextFxName() == L"Three Layer";
	const bool deep = line->GetTextFxName() == L"Deep Layer";
	if (vibes)
		fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	else
	{
		fx->SetColorPropertyValue(ColorPropertyClass::Front_Face, L"Red");
		fx->SetColorPropertyValue(ColorPropertyClass::Back_Face, L"Blue 5 Pure");
		if (three)
			fx->SetColorPropertyValue(ColorPropertyClass::Middle_Face, L"Aqua");
	}

	const wchar_t* file = L"obj/effects/roundtrip.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error) ||
		loaded.GetTopLine()->GetTextFxName() != name)
		return false;
	auto restored = loaded.GetTopLine()->GetTextFx();
	for (int i = 0; i < fx->GetColorPropertyCount(); ++i)
	{
		auto prop = fx->GetColorPropertyItem(i);
		if (restored->GetColorPropertyValue(prop.GetClass()) != prop.GetValue())
			return false;
	}

	Bitmap sample(401, 361);
	Graphics gr(&sample);
	loaded.GetTopLine()->DrawOn(gr, RectF(0, 0, 400, 360));
	for (int axis = 0; axis < 2; ++axis)
	{
		auto pixel = [&](int position)
		{
			Color color;
			sample.GetPixel(axis ? 200 : position, axis ? position : 180, &color);
			return color.GetValue();
		};
		const ARGB blue = Color(0, 0, 248).GetValue();
		const ARGB red = Color(248, 0, 80).GetValue();
		if (vibes)
		{
			if (pixel(2) != blue || pixel(7) != Color::Black || pixel(11) != blue ||
				pixel(15) != Color::Black || pixel(20) != blue ||
				pixel(24) != Color::White || pixel(30) != red)
				return false;
		}
		else
		{
			const int end = axis ? 360 : 400;
			const int step = deep ? (axis ? 81 : 95) : (three ? (axis ? 26 : 31) : (axis ? 28 : 33));
			const int front = end - (three ? 2 : 1) * step;
			if (pixel(front - 4) != red || pixel(end - step / 2) != blue ||
				pixel(front + 4) != (three ? Color(0, 168, 168).GetValue() : blue))
				return false;
		}
	}
	return true;
}

bool CheckBlock(const wchar_t* name, bool left, bool up, bool shaded)
{
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetText(L"I");
	line->SetTextFx(name);
	auto fx = line->GetTextFx();
	fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	fx->SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"Black");
	fx->SetColorPropertyValue(ColorPropertyClass::Side_Outline, L"Black");
	if (shaded)
		fx->SetColorPropertyValue(ColorPropertyClass::Shade_1, L"Aqua");
	else
		fx->SetColorPropertyValue(ColorPropertyClass::Sides, L"Aqua");

	const wchar_t* file = L"obj/effects/block.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error) ||
		loaded.GetTopLine()->GetTextFxName() != name)
		return false;
	auto restored = loaded.GetTopLine()->GetTextFx();
	for (int i = 0; i < fx->GetColorPropertyCount(); ++i)
	{
		auto prop = fx->GetColorPropertyItem(i);
		if (restored->GetColorPropertyValue(prop.GetClass()) != prop.GetValue())
			return false;
	}

	const ARGB face = Color(248, 0, 80).GetValue();
	const ARGB colors[] = { Color(0, 168, 168).GetValue(), Color(0, 84, 0).GetValue(),
		Color(0, 0, 168).GetValue(), Color(80, 0, 80).GetValue(),
		Color(168, 0, 0).GetValue(), Color(0, 0, 0).GetValue() };
	for (int scale = 1; scale <= 2; ++scale)
	{
		const int size = 198 * scale;
		Bitmap sample(size + 1, size + 1);
		Graphics gr(&sample);
		loaded.GetTopLine()->DrawOn(gr, RectF(0, 0, static_cast<REAL>(size), static_cast<REAL>(size)));
		for (int axis = 0; axis < 2; ++axis)
		{
			const int depth = shaded ? (axis ? 25 : 38) : 20;
			auto pixel = [&](int distance)
			{
				const int pos = (axis ? up : left) ? distance : size - distance;
				Color color;
				sample.GetPixel(axis ? size / 2 : pos, axis ? pos : size / 2, &color);
				return color.GetValue();
			};
			if (pixel((depth + 3) * scale) != face || pixel(size - 5 * scale) != face)
				return false;
			const int count = shaded ? 6 : 1;
			for (int i = 0; i < count; ++i)
			{
				if (pixel((2 * i + 1) * depth * scale / (2 * count)) != colors[i])
					return false;
			}
			if (!shaded && pixel((depth - 3) * scale) != colors[0])
				return false;
		}
	}
	return true;
}

bool CheckProjection(const wchar_t* name, bool up, int mode)
{
	const bool zoom = mode == 2;
	const auto side = zoom ? ColorPropertyClass::Wireframe : ColorPropertyClass::Sides;
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetText(L"I");
	line->SetTextFx(name);
	auto fx = line->GetTextFx();
	fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	fx->SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"Black");
	fx->SetColorPropertyValue(side, L"Aqua");

	const wchar_t* file = L"obj/effects/projection.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error) ||
		loaded.GetTopLine()->GetTextFxName() != name)
		return false;
	auto restored = loaded.GetTopLine()->GetTextFx();
	for (int i = 0; i < fx->GetColorPropertyCount(); ++i)
	{
		auto prop = fx->GetColorPropertyItem(i);
		if (restored->GetColorPropertyValue(prop.GetClass()) != prop.GetValue())
			return false;
	}

	// A fitted capital I gives a rectangular face with predictable projected edges.
	for (int scale = 1; scale <= 2; ++scale)
	{
		const int w = 400 * scale, h = 200 * scale;
		Bitmap sample(w + 1, h + 1);
		Graphics gr(&sample);
		loaded.GetTopLine()->DrawOn(gr, RectF(0, 0, static_cast<REAL>(w), static_cast<REAL>(h)));
		auto pixel = [&](int x, int y)
		{
			Color c;
			sample.GetPixel(x, up ? y : h - y, &c);
			return c.GetValue();
		};

		const ARGB aqua = Color(0, 168, 168).GetValue();
		if (pixel(w / 2, h - 8 * scale) != Color(248, 0, 80).GetValue() ||
			pixel(w / 2, 15 * scale) != (zoom ? Color::White : aqua))
			return false;
		int left = w, right = 0, wires = 0;
		for (int x = 0; x < w; ++x)
		{
			if (pixel(x, 3 * scale) == aqua)
			{
				left = (std::min)(x, left);
				right = x;
			}
			if (pixel(x, 48 * scale) == aqua)
				++wires;
		}
		const int span = (right - left) / scale;
		printf("%ls x%d: rear span %d, wire pixels %d\n", name, scale, span, wires);
		if (abs(left + right - w) > 4 || span <= 0 ||
			(mode == 0 && span > 24) || (mode == 1 && (span < 195 || span > 225)) ||
			(zoom && (span < 95 || span > 125 || wires < 2 || wires > 40 * scale)))
			return false;
	}
	return true;
}

bool RenderBlocks(const wchar_t* const* names, int count, const wchar_t* file, const CLSID& png)
{
	Bitmap blocks(624, 220 * count);
	Graphics gr(&blocks);
	gr.Clear(Color::White);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	gr.TranslateTransform(7, 11);
	BannerLine line(L"", L"Block", L"Arial", FontStyleBold, L"Solid");
	for (int i = 0; i < count; ++i)
	{
		line.SetTextFx(names[i]);
		line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
		line.DrawOn(gr, RectF(0, 0, 609, 197));
		gr.TranslateTransform(0, 220);
	}
	return blocks.Save(file, &png) == Ok;
}

bool CheckShadow(const wchar_t* name, ShadowType type)
{
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetText(L"I");
	line->SetTextFx(name);
	auto fx = line->GetTextFx();
	fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	fx->SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"Black");
	fx->SetColorPropertyValue(ColorPropertyClass::Shadow, L"Aqua");
	fx->SetColorPropertyValue(ColorPropertyClass::Shadow_Outline, L"Blue 5 Pure");

	const wchar_t* file = L"obj/effects/shadow.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error) ||
		loaded.GetTopLine()->GetTextFxName() != name)
		return false;
	auto restored = loaded.GetTopLine()->GetTextFx();
	for (int i = 0; i < fx->GetColorPropertyCount(); ++i)
	{
		auto prop = fx->GetColorPropertyItem(i);
		if (restored->GetColorPropertyValue(prop.GetClass()) != prop.GetValue())
			return false;
	}

	// A fitted I exposes the left edge of the shadow and the gap under the face.
	const bool fore = type == ShadowType::DosFore;
	const bool baseline = type == ShadowType::Baseline;
	for (int scale = 1; scale <= 2; ++scale)
	{
		Bitmap sample(800 * scale + 1, 300 * scale + 1);
		Graphics gr(&sample);
		loaded.GetTopLine()->DrawOn(gr, RectF(0, 0, 800.0f * scale, 300.0f * scale));
		auto pixel = [&](int x, int y)
		{
			Color c;
			sample.GetPixel(x * scale, y * scale, &c);
			return c.GetValue();
		};
		const ARGB face = Color(248, 0, 80).GetValue();
		const ARGB shadow = Color(0, 168, 168).GetValue();
		if (pixel(400, 100) != face)
			return false;
		if (fore)
		{
			if (pixel(400, 222) != Color::White || pixel(400, 230) != shadow ||
				pixel(40, 230) != shadow || pixel(40, 280) != Color::White ||
				pixel(720, 280) != shadow || pixel(720, 230) != Color::White)
				return false;
		}
		else
		{
			const int top = baseline ? 165 : 200;
			if (pixel(40, top - 5) != Color::White || pixel(40, top + 5) != shadow ||
				pixel(40, top + 30) != Color::White || pixel(400, 250) != face ||
				pixel(400, 297) != (baseline ? face : shadow))
				return false;
		}
	}
	return true;
}

bool RenderShadows(const wchar_t* const* names, const wchar_t* file, const CLSID& png)
{
	const wchar_t* words[] = { L"Baseline", L"Rear", L"Fore" };
	const int heights[] = { 108, 169, 227 };
	Bitmap sample(624, 810);
	Graphics gr(&sample);
	gr.Clear(Color::White);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	for (int i = 0; i < 3; ++i)
	{
		BannerLine line(L"", words[i], L"Arial", FontStyleBold, names[i]);
		line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
		gr.ResetTransform();
		gr.TranslateTransform(7, 270 * i + (270 - heights[i]) / 2.0f);
		line.DrawOn(gr, RectF(0, 0, 609, heights[i] - 1.0f));
	}
	return sample.Save(file, &png) == Ok;
}

bool CheckCharacters(const wchar_t* name)
{
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetTextFx(name);
	const std::wstring effect(name);
	line->SetText(effect == L"Vertical" ? L"LL" : L"II III");
	line->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	line->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"Aqua");
	const wchar_t* file = L"obj/effects/characters.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error))
		return false;
	auto other = loaded.GetTopLine();
	if (other->GetTextFxName() != name ||
		other->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face) != L"Red" ||
		other->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face_Outline) != L"Aqua")
		return false;

	Bitmap first(601, 181), second(601, 181);
	Graphics gr(&first), replay(&second);
	line->DrawOn(gr, RectF(0, 0, 600, 180));
	other->DrawOn(replay, RectF(0, 0, 600, 180));

	// Separate the stems by empty columns. The sign of the xy covariance
	// distinguishes a clockwise tilt from a counterclockwise tilt.
	struct Stem
	{
		int left = 600, right = 0, top = 180, bottom = 0;
		double x = 0, y = 0, xy = 0, count = 0;
		double Tilt() const { return xy * count - x * y; }
	};
	std::vector<Stem> stems;
	bool previous = false;
	for (int x = 0; x <= 600; ++x)
	{
		bool ink = false;
		for (int y = 0; y <= 180; ++y)
		{
			Color a, b;
			if (first.GetPixel(x, y, &a) != Ok || second.GetPixel(x, y, &b) != Ok ||
				a.GetValue() != b.GetValue())
				return false;
			if (a.GetValue() != Color(248, 0, 80).GetValue())
				continue;
			if (!previous && !ink)
				stems.emplace_back();
			ink = true;
			auto& stem = stems.back();
			stem.left = (std::min)(stem.left, x);
			stem.right = x;
			stem.top = (std::min)(stem.top, y);
			stem.bottom = (std::max)(stem.bottom, y);
			stem.x += x;
			stem.y += y;
			stem.xy += x * y;
			++stem.count;
		}
		previous = ink;
	}
	if (effect == L"Vertical")
	{
		// After a left turn the foot of each L is on the right.
		return stems.size() == 2 && stems[0].Tilt() < 0 && stems[1].Tilt() < 0 &&
			stems[0].y / stems[0].count > 90;
	}
	if (stems.size() != 5)
		return false;
	if (effect == L"Wacky")
		return stems[0].Tilt() > 0 && stems[1].Tilt() < 0 && stems[2].Tilt() > 0;
	if (effect == L"Rolling")
		return stems[1].Tilt() < 0 && stems[2].Tilt() < 0 &&
			stems[4].bottom - stems[4].top < (stems[0].bottom - stems[0].top) / 3;
	return stems[0].top > stems[1].top && stems[0].top == stems[2].top &&
		stems[1].top == stems[3].top && stems[0].top == stems[4].top &&
		stems[2].left - stems[1].right > stems[1].left - stems[0].right;
}

bool CheckDecoration(const wchar_t* name, bool balloon)
{
	Banner banner;
	auto line = banner.GetTopLine();
	line->SetText(L"II II");
	line->SetTextFx(name);
	auto fx = line->GetTextFx();
	fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Black");
	if (balloon)
	{
		fx->SetColorPropertyValue(ColorPropertyClass::Balloon_1, L"Red");
		fx->SetColorPropertyValue(ColorPropertyClass::Balloon_2, L"Aqua");
		fx->SetColorPropertyValue(ColorPropertyClass::Balloon_3, L"Blue 5 Pure");
		fx->SetColorPropertyValue(ColorPropertyClass::Balloon_Outline, L"Dark Red");
		fx->SetColorPropertyValue(ColorPropertyClass::Highlight, L"Green 4");
		fx->SetColorPropertyValue(ColorPropertyClass::String, L"Blue 5 Pure");
	}
	else
		fx->SetColorPropertyValue(ColorPropertyClass::Accordion, L"Red");

	const wchar_t* file = balloon ? L"obj/effects/balloon.cmania" : L"obj/effects/accordion.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error))
		return false;
	auto other = loaded.GetTopLine();
	if (other->GetTextFxName() != name || other->GetText() != line->GetText())
		return false;
	for (int i = 0; i < fx->GetColorPropertyCount(); ++i)
	{
		auto prop = fx->GetColorPropertyItem(i);
		if (other->GetTextFx()->GetColorPropertyValue(prop.GetClass()) != prop.GetValue())
			return false;
	}

	const ARGB red = Color(248, 0, 80).GetValue();
	const ARGB blue = Color(0, 0, 248).GetValue();
	for (int scale = 1; scale <= 2; ++scale)
	{
		const int width = scale * (balloon ? 439 : 337);
		const int height = scale * (balloon ? 198 : 85);
		Bitmap output(width + 1, height + 1);
		Graphics gr(&output);
		other->DrawOn(gr, RectF(0, 0, static_cast<REAL>(width), static_cast<REAL>(height)));
		auto pixel = [&](int x, int y)
		{
			Color c;
			output.GetPixel(scale * x, scale * y, &c);

			return c.GetValue();
		};
		if (balloon)
		{
			if (pixel(20, 43) != red || pixel(108, 68) != Color(0, 168, 168).GetValue() ||
				pixel(219, 43) != Color::White || pixel(284, 43) != blue || pixel(372, 68) != red ||
				pixel(44, 43) != Color::Black || pixel(64, 14) != Color(0, 168, 0).GetValue() ||
				pixel(132, 12) != Color::White || (pixel(43, 150) != blue && pixel(44, 150) != blue) ||
				pixel(43, 185) != Color::White || pixel(44, 185) != Color::White ||
				(pixel(131, 185) != blue && pixel(132, 185) != blue))
				return false;
		}
		else if (pixel(8, 8) != Color::White || pixel(56, 8) != red ||
			pixel(76, 8) != red || pixel(124, 8) != Color::White ||
			pixel(32, 42) != Color::Black || pixel(168, 42) != Color::White ||
			pixel(260, 8) != red || pixel(328, 8) != Color::White)
			return false;
	}

	// Folding and balloon details must follow the same envelope as the face.
	other->SetShapeName(L"Eye");
	Bitmap curved(440, 200);
	Graphics preview(&curved);
	other->DrawOn(preview, RectF(0, 0, 439, 198));
	Color corner, center;
	curved.GetPixel(20, 43, &corner);
	curved.GetPixel(219, 99, &center);
	if (corner.GetValue() != Color::White || center.GetValue() != Color::White)
		return false;
	other->SetText(L"   ");
	other->DrawOn(preview, RectF(0, 0, 439, 198));
	for (int x = 5; x < 435; x += 10)
	{
		curved.GetPixel(x, 99, &center);
		if (center.GetValue() != Color::White)
			return false;
	}
	return true;
}

bool CheckPicker(const CLSID& png, const wchar_t* const (&effects)[34])
{
	EffectToolWnd picker;
	if (!picker.Create(nullptr, RECT{ 0, 0, 230, 720 }))
		return false;
	CListBox list(picker.GetWindow(GW_CHILD));
	const int count = list.GetCount();
	list.SetWindowPos(nullptr, 0, 0, 220, 700, SWP_NOZORDER);
	Bitmap preview(220, 700);
	Graphics gr(&preview);
	HDC dc = gr.GetHDC();
	list.SendMessage(WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc), PRF_CLIENT | PRF_ERASEBKGND);
	gr.ReleaseHDC(dc);
	preview.Save(L"obj/effects/picker.png", &png);

	auto table = App()->GetEffectTable();
	auto line = App()->GetMainWindow()->GetBannerLineFromSelState();
	bool ok = count == 34;
	for (int row = 0; row < count && ok; ++row)
	{
		const int index = static_cast<int>(list.GetItemData(row));
		const auto& name = table->NameAt(index);
		const wchar_t* label = effects[row];
		if (row == 0)
			label = L"Plain";
		else if (row == 26)
			label = L"Rear Shadow";
		else if (row == 27)
			label = L"Fore Shadow";
		line->SetTextFx(effects[row]);
		picker.UpdateUI();
		ok = name == effects[row] && list.FindStringExact(-1, label) == row && list.GetCurSel() == row;
	}
	ok = ok && table->GetCount() == 34;
	line->SetTextFx(L"Solid");
	picker.DestroyWindow();
	printf("Picker: %d rows, %s\n", count, ok ? "passed" : "failed");
	return ok;
}

bool CheckMigration(const CLSID& png)
{
	const wchar_t* names[] = {
		L"Two Outline Letters", L"Rear Shadow (DOS)", L"Fore Shadow (DOS)",
		L"Shaded Block", L"Shaded Block", L"Shaded Block", L"Shaded Block", L"Solid"
	};
	const BlockDirection directions[] = { BlockDirection::TopLeft, BlockDirection::TopRight,
		BlockDirection::BottomLeft, BlockDirection::BottomRight };
	Bitmap output(450, 800);
	Graphics gr(&output);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	for (int i = 0; i < 4; ++i)
	{
		const auto file = L"tests/effects/version1-" + std::to_wstring(i) + L".cmania";
		const auto saved = L"obj/effects/version2-" + std::to_wstring(i) + L".cmania";
		Banner migrated, reopened;
		ptrdiff_t error = 0;
		pugi::xml_document before, after;
		if (!before.load_file(file.c_str()) || !migrated.Deserialize(file, error) ||
			!migrated.Serialize(saved) || !after.load_file(saved.c_str()) ||
			after.document_element().attribute(L"version").as_int() != 2 ||
			!reopened.Deserialize(saved, error))
			return false;

		for (int j = 0; j < 2; ++j)
		{
			const int index = 2 * i + j;
			auto line = j ? reopened.GetBottomLine() : reopened.GetTopLine();
			if (line->GetTextFxName() != names[index])
				return false;
			if (index >= 3 && index <= 6)
			{
				auto block = dynamic_cast<TextFxBlock*>(line->GetTextFx());
				if (!block || block->GetDirection() != directions[index - 3])
					return false;
			}
			auto old = before.document_element().child(j ? L"BottomLine" : L"TopLine").child(L"Effect");
			for (auto color : old.children(L"ColorProperty"))
			{
				ColorPropertyClass id;
				if (!ColorPropertyClassFromW(color.attribute(L"class").value(), id) ||
					line->GetTextFx()->GetColorPropertyValue(id) != color.attribute(L"value").value())
					return false;
			}
			line->DrawOn(gr, RectF(0, 0, 449, 99));
			gr.TranslateTransform(0, 100);
		}
		// Unknown versions and directions must not overwrite the active banner.
		auto root = after.document_element();
		root.attribute(L"version").set_value(3);
		if (!after.save_file(saved.c_str()) || reopened.Deserialize(saved, error))
			return false;
		root.attribute(L"version").set_value(2);
		if (i == 2)
		{
			root.child(L"BottomLine").child(L"Effect").attribute(L"Direction").set_value(L"invalid");
			if (!after.save_file(saved.c_str()) || reopened.Deserialize(saved, error))
				return false;
		}
		if (!reopened.Serialize(saved) || reopened.GetTopLine()->GetTextFxName() != names[2 * i])
			return false;
	}
	// Older files may omit colors. Defaults must come from the source effect.
	const wchar_t* partial = L"obj/effects/partial.cmania";
	pugi::xml_document doc;
	if (!doc.load_file(L"tests/effects/version1-1.cmania"))
		return false;
	for (auto tag : { L"TopLine", L"BottomLine" })
	{
		auto effect = doc.document_element().child(tag).child(L"Effect");
		while (effect.first_child())
			effect.remove_child(effect.first_child());
	}
	Banner banner;
	ptrdiff_t error = 0;
	if (!doc.save_file(partial) || !banner.Deserialize(partial, error) ||
		banner.GetTopLine()->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Shadow) != L"Black" ||
		banner.GetBottomLine()->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Shade_3) != L"Orange 3")
		return false;

	// Reusing the same Banner for an unaffected file must reset its version.
	Banner plain;
	if (!plain.Serialize(partial) || !banner.Deserialize(partial, error) || !banner.Serialize(partial) ||
		!doc.load_file(partial) || doc.document_element().attribute(L"version").as_int() != 1)
		return false;

	printf("Passed seven version 1 effect migrations\n");
	return output.Save(L"obj/effects/migrated.png", &png) == Ok;
}

bool CheckFontWeight()
{
	const wchar_t* file = L"obj/effects/weight.cmania";
	ptrdiff_t error = 0;
	Banner banner, loaded;
	for (int version = 1; version <= 2; ++version)
	{
		if (version == 2 && !banner.Deserialize(L"tests/effects/version1-2.cmania", error))
			return false;
		for (int bold = 0; bold < 2; ++bold)
		{
			banner.GetTopLine()->SetFontStyleBold(bold != 0);
			banner.GetBottomLine()->SetFontStyleBold(bold == 0);
			pugi::xml_document xml;
			if (!banner.Serialize(file) || !xml.load_file(file) ||
				xml.document_element().attribute(L"version").as_int() != version ||
				!loaded.Deserialize(file, error) ||
				loaded.GetTopLine()->IsFontStyleBold() != (bold != 0) ||
				loaded.GetBottomLine()->IsFontStyleBold() != (bold == 0))
				return false;
		}
	}
	// Reopening an old document must clear any previously loaded bold flags.
	return loaded.Deserialize(L"tests/effects/version1-0.cmania", error) &&
		!loaded.GetTopLine()->IsFontStyleBold() && !loaded.GetBottomLine()->IsFontStyleBold();
}

// Count connected face regions, excluding the outline. Bounding boxes alone
// overlap even when the diagonal strokes of A and V are still separated.
int CountFaces(Bitmap& image, int top, int height)
{
	const int width = image.GetWidth();
	std::vector<bool> ink(width * height);
	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			Color pixel;
			if (image.GetPixel(x, top + y, &pixel) != Ok)
				return -1;
			ink[y * width + x] = pixel.GetR() > 190 && pixel.GetG() < 50;
		}
	}

	int count = 0;
	std::vector<int> pending;
	auto visit = [&](int index)
	{
		if (ink[index])
		{
			ink[index] = false;
			pending.push_back(index);
		}
	};
	for (int i = 0; i < width * height; ++i)
	{
		if (!ink[i])
			continue;
		++count;
		visit(i);
		while (!pending.empty())
		{
			const int p = pending.back();
			pending.pop_back();
			if (p % width) visit(p - 1);
			if (p % width < width - 1) visit(p + 1);
			if (p >= width) visit(p - width);
			if (p < width * (height - 1)) visit(p + width);
		}
	}
	return count;
}

bool CheckBlendedPairs(const CLSID& png)
{
	Bitmap pairs(720, 200);
	Graphics gr(&pairs);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	for (int row = 0; row < 2; ++row)
	{
		BannerLine line(L"", L"AV WA TA To", L"Arial", row ? FontStyleBold : FontStyleRegular, L"Blended");
		line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
		line.DrawOn(gr, RectF(0, 0, 719, 99));
		gr.TranslateTransform(0, 100);
	}
	const int regular = CountFaces(pairs, 0, 100);
	const int bold = CountFaces(pairs, 100, 100);
	printf("Blended pairs: %d regular, %d bold face regions (expected 4 each)\n", regular, bold);
	return pairs.Save(L"obj/effects/blended-pairs.png", &png) == Ok && regular == 4 && bold == 4;
}

bool CheckColorPicker()
{
	auto banner = App()->GetBanner();
	const auto originalLayout = banner->GetLayout();
	banner->SetLayout(BannerLayout::MediumMedium);
	auto first = banner->GetTopLine();
	auto second = banner->GetBottomLine();
	first->SetTextFx(L"Solid");
	second->SetTextFx(L"Balloon");
	auto schemes = App()->GetColorSchemeTable();
	schemes->Apply(128, *second->GetTextFx());

	ColorSelectToolWnd picker;
	if (!picker.Create(nullptr))
		return false;
	CComboBox sets(picker.GetDlgItem(ColorSelectToolWnd::ColorSetId));
	CButton both(picker.GetDlgItem(ColorSelectToolWnd::BothLinesId));
	CComboBox face(picker.GetDlgItem(ColorSelectToolWnd::FirstPropertyId + 2));
	auto choose = [&](const wchar_t* name)
	{
		sets.SetCurSel(sets.FindStringExact(-1, name));
		picker.SendMessage(WM_COMMAND, MAKEWPARAM(ColorSelectToolWnd::ColorSetId, CBN_SELENDOK),
			reinterpret_cast<LPARAM>(sets.m_hWnd));
	};
	choose(L"Purple");
	bool ok = sets.GetCount() == 134 && sets.GetCurSel() == 18 && face.GetCurSel() == 21 &&
		schemes->Find(*second->GetTextFx()) == 128;
	both.SetCheck(BST_CHECKED);
	choose(L"Purple");
	ok = ok && schemes->Find(*second->GetTextFx()) == 18;

	face.SetCurSel(70);
	picker.SendMessage(WM_COMMAND, MAKEWPARAM(face.GetDlgCtrlID(), CBN_SELCHANGE),
		reinterpret_cast<LPARAM>(face.m_hWnd));
	ok = ok && sets.GetCount() == 134 && sets.GetCurSel() == 24;
	face.SetCurSel(13);
	picker.SendMessage(WM_COMMAND, MAKEWPARAM(face.GetDlgCtrlID(), CBN_SELCHANGE),
		reinterpret_cast<LPARAM>(face.m_hWnd));
	ok = ok && sets.GetCount() == 135 && sets.GetCurSel() == 0 &&
		first->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face) == L"Verticals" &&
		schemes->Find(*second->GetTextFx()) == 18;
	face.SetCurSel(21);
	picker.SendMessage(WM_COMMAND, MAKEWPARAM(face.GetDlgCtrlID(), CBN_SELCHANGE),
		reinterpret_cast<LPARAM>(face.m_hWnd));
	ok = ok && sets.GetCount() == 134 && sets.GetCurSel() == 18;

	first->ChangeTextFx(L"Balloon");
	banner->SetLayout(BannerLayout::SingleLine);
	picker.UpdateUI();
	ok = ok && !(both.GetStyle() & WS_VISIBLE) && both.GetCheck() == BST_UNCHECKED &&
		sets.GetCurSel() == 18 && picker.GetDlgItem(ColorSelectToolWnd::FirstPropertyId + 10);
	RECT client, previous;
	picker.GetClientRect(&client);
	picker.ClientToScreen(&client);
	sets.GetWindowRect(&previous);
	for (int i = 0; i < 11 && ok; ++i)
	{
		CComboBox property(picker.GetDlgItem(ColorSelectToolWnd::FirstPropertyId + i));
		RECT bounds;
		ok = property.IsWindow() && property.GetWindowRect(&bounds) &&
			bounds.left >= client.left && bounds.right <= client.right &&
			bounds.top >= previous.bottom && bounds.bottom <= client.bottom &&
			property.GetCurSel() != CB_ERR;
		if (ok)
			previous = bounds;
	}
	picker.DestroyWindow();
	banner->SetLayout(originalLayout);
	first->SetTextFx(L"Solid");
	second->SetTextFx(L"Solid");
	printf("Color Set picker: %s\n", ok ? "passed" : "failed");
	return ok;
}

bool CheckColorSets(const wchar_t* const (&effects)[34], const CLSID& png)
{
	auto schemes = App()->GetColorSchemeTable();
	auto colors = App()->GetColorTable();
	if (schemes->GetCount() != 134 || colors->GetCount() != 72 ||
		schemes->NameAt(18) != L"Purple" || schemes->NameAt(128) != L"Christmas 1")
		return false;

	// Reference fingerprint of the DOS rows in CartelMania property order.
	unsigned int hash = 2166136261u;
	for (auto name : effects)
	{
		BannerLine line(L"", L"TEST", L"Arial", FontStyleBold, name);
		auto effect = line.GetTextFx();
		for (int index = 0; index < schemes->GetCount(); ++index)
		{
			schemes->Apply(index, *effect);
			if (schemes->Find(*effect) != index)
				return false;
			for (int i = 0; i < effect->GetColorPropertyCount(); ++i)
			{
				const auto value = effect->GetColorPropertyItem(i).GetValue();
				int color = 0;
				while (color < colors->GetCount() && colors->NameAt(color) != value)
					++color;
				if (color == colors->GetCount())
					return false;
				hash = (hash ^ color) * 16777619u;
			}
		}
	}
	printf("Color Sets: 4556 combinations, fingerprint %08x\n", hash);
	if (hash != 0x0d3563c8u)
		return false;

	Bitmap comparison(800, 400);
	Graphics gr(&comparison);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	gr.Clear(Color::White);
	int row = 0;
	for (int index : { 0, 10, 18, 33 })
	{
		BannerLine line(L"", L"COLOR", L"Arial", FontStyleBold, effects[index]);
		line.DrawOn(gr, RectF(0, 0, 399, 99));
		schemes->Apply(18, *line.GetTextFx());
		gr.TranslateTransform(400, 0);
		line.DrawOn(gr, RectF(0, 0, 399, 99));
		gr.ResetTransform();
		gr.TranslateTransform(0, 100.0f * ++row);
	}
	if (comparison.Save(L"obj/effects/color-sets.png", &png) != Ok)
		return false;

	Banner banner;
	banner.SetLayout(BannerLayout::MediumMedium);
	auto top = banner.GetTopLine();
	auto bottom = banner.GetBottomLine();
	top->SetTextFx(L"Solid");
	bottom->SetTextFx(L"Balloon");
	schemes->Apply(18, *top->GetTextFx(), bottom->GetTextFx());
	if (top->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face) != L"Purple 5 Pure" ||
		bottom->GetTextFx()->GetColorPropertyValue(ColorPropertyClass::Face) != L"Black")
		return false;
	top->ChangeTextFx(L"Vibes");
	if (schemes->Find(*top->GetTextFx()) != 18)
		return false;
	bottom->GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
	const wchar_t* file = L"obj/effects/schemes.cmania";
	Banner loaded;
	ptrdiff_t error = 0;
	if (!banner.Serialize(file) || !loaded.Deserialize(file, error))
		return false;
	auto custom = loaded.GetBottomLine()->GetTextFx();
	return schemes->Find(*loaded.GetTopLine()->GetTextFx()) == 18 &&
		schemes->Find(*custom) == -1 && custom->GetColorPropertyValue(ColorPropertyClass::Face) == L"Red";
}

bool CheckCustomColors()
{
	// Slots a..k are the source colors. Digits are literal palette indices.
	// Each row is a destination, in layout order A through H.
	const char* expected[8][8] = {
		{ "abcd", "abcd", "abcd", "abcd", "abcd", "abcd", "abcd", "abcd" },
		{ "abcd1", "abcde", "abcde", "abcde", "abcde", "abcde", "abcde", "abcde" },
		{ "abcd0660", "abcde6e6", "abcdefgh", "abcdefef", "abcdefef", "abcdekek", "abcde6e6", "abcdeheh" },
		{ "abcd5060", "abcde660", "abcdef60", "abcdefgh", "abcdef60", "abcdekhk", "abcde660", "abcdehfh" },
		{ "abcd66", "abcde6", "abcdef", "abcdef", "abcdef", "abcdek", "abcde6", "abcdeh" },
		{ "abcd6543210", "abcdeeeeee6", "abcdeeeeeef", "abcdeeegggf", "abcdeeeeeef", "abcdefghijk", "abcdeeeeee6", "abcdeeffggh" },
		{ "abcd6", "abcde", "abcde", "abcde", "abcde", "abcde", "abcde", "abcde" },
		{ "abcd4236606", "abcdeee6606", "abcdeeef606", "abcdeg3f606", "abcdeeef606", "abcdegik606", "abcdeee6606", "abcdefghijk" },
	};
	const wchar_t* names[] = { L"Solid", L"Two Outline Letters", L"Vibes", L"Three Layer",
		L"Two Layer", L"Shaded Block", L"Zoom Up", L"Balloon" };
	auto colors = App()->GetColorTable();
	for (int from = 0; from < 8; ++from)
	{
		for (int to = 0; to < 8; ++to)
		{
			BannerLine line(L"", L"TEST", L"Arial", FontStyleRegular, names[from]);
			auto effect = line.GetTextFx();
			for (int i = 0; i < effect->GetColorPropertyCount(); ++i)
			{
				// The editor displays the side outline before the six shades.
				const int slot = from == 5 && i >= 4 ? (i == 4 ? 10 : i - 1) : i;
				effect->SetColorPropertyValue(effect->GetColorPropertyItem(i).GetClass(), colors->NameAt(20 + slot));
			}
			line.ChangeTextFx(names[to]);
			effect = line.GetTextFx();
			for (int i = 0; i < effect->GetColorPropertyCount(); ++i)
			{
				const int slot = to == 5 && i >= 4 ? (i == 4 ? 10 : i - 1) : i;
				const char symbol = expected[to][from][slot];
				const int index = symbol >= 'a' ? 20 + symbol - 'a' : symbol - '0';
				if (effect->GetColorPropertyItem(i).GetValue() != colors->NameAt(index))
				{
					printf("Custom transfer failed: %d to %d, slot %d\n", from, to, slot);
					return false;
				}
			}
		}
	}

	BannerLine line(L"", L"TEST", L"Arial", FontStyleRegular, L"Upper Left Block");
	auto effect = line.GetTextFx();
	effect->SetColorPropertyValue(ColorPropertyClass::Background, L"Black");
	effect->SetColorPropertyValue(ColorPropertyClass::Face_Outline, L"White");
	effect->SetColorPropertyValue(ColorPropertyClass::Sides, L"White");
	for (auto name : { L"Two Outline Letters", L"Zoom Up", L"Balloon" })
	{
		auto target = App()->GetEffectTable()->LookupName(name)();
		App()->GetColorSchemeTable()->Transfer(*effect, *target);
		if (target->GetColorPropertyCount() == 11)
		{
			if (target->GetColorPropertyValue(ColorPropertyClass::String) != L"White")
				return false;
		}
		else if (target->GetColorPropertyItem(std::wstring(name) == names[1] ? 3 : 4).GetValue() != L"Black")
			return false;
	}
	printf("Passed 64 custom color transfers and contrast exceptions\n");
	return true;
}

int main(int argc, char**)
{
	GdiPlusEngine engine;
	CartelManiaApp app;
	const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e } };
	const wchar_t* effects[] = { L"Solid", L"Thick Outline", L"Italic", L"Blended",
		L"Traced Letters", L"Traced Words", L"Traced Blended",
		L"Two Outline Letters", L"Two Outline Words", L"Two Outline Blended",
		L"Vibes", L"Two Layer", L"Three Layer", L"Deep Layer",
		L"Upper Left Block", L"Upper Right Block", L"Lower Right Block", L"Lower Left Block", L"Shaded Block",
		L"Vanishing Up", L"Vanishing Down", L"Perspective Up", L"Perspective Down", L"Zoom Up", L"Zoom Down",
		L"Baseline Shadow", L"Rear Shadow (DOS)", L"Fore Shadow (DOS)",
		L"Wacky", L"Rolling", L"Staggered", L"Vertical", L"Accordion", L"Balloon" };
	const bool baseline = argc > 1;
	if (!baseline)
	{
		const bool weights = CheckFontWeight();
		printf("Font weight round trip: %s\n", weights ? "passed" : "failed");
		if (!CheckBlendedPairs(png) || !weights)
			return 1;
	}
	if (!baseline && (!CheckColorSets(effects, png) || !CheckCustomColors() || !CheckColorPicker()))
		return 1;
	if (!baseline && (!CheckPicker(png, effects) || !CheckMigration(png)))
		return 1;
	Bitmap output(600, baseline ? 120 : 120 * _countof(effects));
	Graphics gr(&output);
	gr.SetSmoothingMode(SmoothingModeAntiAlias);
	BannerLine line(L"", L"Blend AaO8", L"Arial", FontStyleBold, L"Solid");
	for (int i = 0; i < (baseline ? 1 : _countof(effects)); ++i)
	{
		if (!baseline && i < 10 && !CheckEffect(effects[i], i, L"II"))
			return 1;
		if (!baseline && i >= 4 && i < 10 && !CheckEffect(effects[i], i, L"Tr"))
			return 1;
		line.SetTextFx(effects[i]);
		line.DrawOn(gr, RectF(0, 0, 599, 119));
		gr.TranslateTransform(0, 120);
	}
	if (!baseline)
	{
		for (int i = 0; i < 5; ++i)
		{
			if (!CheckBlock(effects[14 + i], i == 0 || i >= 3, i < 2 || i == 4, i == 4))
			{
				printf("Failed %ls\n", effects[14 + i]);
				return 1;
			}
			printf("Passed %ls\n", effects[14 + i]);
		}
		if (!RenderBlocks(effects + 14, 5, L"obj/effects/blocks.png", png))
			return 1;
		Bitmap decorations(624, 400);
		Graphics decorated(&decorations);
		decorated.Clear(Color::White);
		decorated.SetSmoothingMode(SmoothingModeAntiAlias);
		for (int i = 0; i < 2; ++i)
		{
			if (!CheckDecoration(effects[32 + i], i != 0))
			{
				printf("Failed %ls\n", effects[32 + i]);
				return 1;
			}
			printf("Passed %ls\n", effects[32 + i]);
			BannerLine sample(L"", i ? L"Balloon" : L"ACCORDION", L"Arial", FontStyleBold, effects[32 + i]);
			sample.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
			decorated.ResetTransform();
			decorated.TranslateTransform(7, i ? 165.0f : 30.0f);
			sample.DrawOn(decorated, RectF(0, 0, 610, i ? 198.0f : 86.0f));
		}
		if (decorations.Save(L"obj/effects/decorations.png", &png) != Ok)
			return 1;

		Bitmap characters(624, 840);
		Graphics display(&characters);
		display.Clear(Color::White);
		display.SetSmoothingMode(SmoothingModeAntiAlias);
		const wchar_t* labels[] = { L"Wacky", L"ROLLING", L"STAGGERED", L"VERTICAL" };
		const int heightsFx[] = { 233, 123, 104, 64 };
		for (int i = 0; i < 4; ++i)
		{
			if (!CheckCharacters(effects[28 + i]))
			{
				printf("Failed %ls\n", effects[28 + i]);
				return 1;
			}
			printf("Passed %ls\n", effects[28 + i]);
			BannerLine sample(L"", labels[i], L"Arial", FontStyleBold, effects[28 + i]);
			sample.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
			display.ResetTransform();
			display.TranslateTransform(7, 10.0f + 208 * i + (233 - heightsFx[i]) / 2.0f);
			sample.DrawOn(display, RectF(0, 0, 609, heightsFx[i] - 1.0f));
		}
		if (characters.Save(L"obj/effects/characters.png", &png) != Ok)
			return 1;

		const ShadowType types[] = { ShadowType::Baseline, ShadowType::DosRear, ShadowType::DosFore };
		for (int i = 0; i < 3; ++i)
		{
			if (!CheckShadow(effects[25 + i], types[i]))
			{
				printf("Failed %ls\n", effects[25 + i]);
				return 1;
			}
			printf("Passed %ls\n", effects[25 + i]);
		}
		if (!RenderShadows(effects + 25, L"obj/effects/shadows.png", png))
			return 1;
		Bitmap projections(1248, 810);
		Graphics view(&projections);
		view.Clear(Color::White);
		view.SetSmoothingMode(SmoothingModeAntiAlias);
		const wchar_t* samples[] = { L"Vanish", L"Perspective", L"Zoom" };
		const int sizes[] = { 235, 132, 254 };
		for (int i = 0; i < 6; ++i)
		{
			if (!CheckProjection(effects[19 + i], i % 2 == 0, i / 2))
				return 1;
			line.SetText(samples[i / 2]);
			line.InvalidatePath();
			line.SetTextFx(effects[19 + i]);
			line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
			view.ResetTransform();
			view.TranslateTransform(7.0f + (i % 2) * 624, (i / 2) * 270 + (270 - sizes[i / 2]) / 2.0f);
			line.DrawOn(view, RectF(0, 0, 609, sizes[i / 2] - 1.0f));
		}
		if (projections.Save(L"obj/effects/projections.png", &png) != Ok)
			return 1;

		const wchar_t* words[] = { L"Vibes", L"Two", L"Three", L"Deep" };
		const int widths[] = { 608, 578, 609, 516 };
		const int heights[] = { 180, 258, 194, 258 };
		Bitmap layers(624, 1080);
		Graphics copies(&layers);
		copies.Clear(Color::White);
		copies.SetSmoothingMode(SmoothingModeAntiAlias);
		for (int i = 0; i < 4; ++i)
		{
			const auto name = effects[10 + i];
			if (!CheckBandsAndLayers(name))
			{
				printf("Failed %ls\n", name);
				return 1;
			}
			line.SetText(words[i]);
			line.InvalidatePath();
			line.SetTextFx(name);
			line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Background_Outline, L"White");
			copies.ResetTransform();
			copies.TranslateTransform((624 - widths[i]) / 2.0f, 270 * i + (270 - heights[i]) / 2.0f);
			line.DrawOn(copies, RectF(0, 0, widths[i] - 1.0f, heights[i] - 1.0f));
			printf("Passed %ls\n", name);
		}
		if (layers.Save(L"obj/effects/layers.png", &png) != Ok)
			return 1;

		Bitmap outlines(624, 480);
		Graphics bands(&outlines);
		bands.SetSmoothingMode(SmoothingModeAntiAlias);
		line.SetText(L"Outlines");
		line.InvalidatePath();
		for (int i = 7; i < 10; ++i)
		{
			line.SetTextFx(effects[i]);
			auto fx = line.GetTextFx();
			fx->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
			fx->SetColorPropertyValue(ColorPropertyClass::Inner_Outline, L"Yellow 4 Pure");
			fx->SetColorPropertyValue(ColorPropertyClass::Outer_Outline, L"Black");
			line.DrawOn(bands, RectF(0, 0, 623, 159));
			bands.TranslateTransform(0, 160);
		}
		if (outlines.Save(L"obj/effects/outlines.png", &png) != Ok)
			return 1;

		Bitmap traces(624, 660);
		Graphics preview(&traces);
		preview.SetSmoothingMode(SmoothingModeAntiAlias);
		line.SetText(L"Trace");
		line.InvalidatePath();
		for (int i = 4; i < 7; ++i)
		{
			line.SetTextFx(effects[i]);
			line.GetTextFx()->SetColorPropertyValue(ColorPropertyClass::Face, L"Red");
			line.DrawOn(preview, RectF(0, 0, 623, 219));
			preview.TranslateTransform(0, 220);
		}
		if (traces.Save(L"obj/effects/traces.png", &png) != Ok)
			return 1;
	}
	return output.Save(baseline ? L"obj/effects/before.png" : L"obj/effects/after.png", &png);
}
