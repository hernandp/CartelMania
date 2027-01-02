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
#include "ColorSchemeTable.h"
#include "CartelManiaApp.h"
#include "TextFx.h"

using namespace std;

// A color layout defines the number and order of color slots shared by a
// group of effects. Each color scheme supplies one row of colors per layout.
// LayoutOf selects the row format from the effect's properties in DOS order.
// Each case is a property count. Four properties identify Basic and six
// identify Paired. For counts of 5, 8 or 11, two layouts share the same
// count, so the property class at a distinguishing slot selects between them.
static ColorLayout LayoutOf(const ColorPropertyList& props)
{
	switch (props.size())
	{
	case 4:
		return ColorLayout::Basic;
	case 5:
		return props[3].GetClass() == ColorPropertyClass::Outer_Outline ?
			ColorLayout::TwoOutline : ColorLayout::Perspective;
	case 6:
		return ColorLayout::Paired;
	case 8:
		return props[2].GetClass() == ColorPropertyClass::Front_Face ?
			ColorLayout::ThreeLayer : ColorLayout::Vibes;
	case 11:
		return props[4].GetClass() == ColorPropertyClass::Shade_1 ?
			ColorLayout::Shaded : ColorLayout::Balloon;
	default:
		throw invalid_argument("Unknown effect color layout");
	}
}

static void SetRow(ColorPropertyList& props, const ColorScheme& scheme)
{
	const auto& row = scheme.GetRow(LayoutOf(props));
	for (size_t i = 0; i < props.size(); ++i)
		props[i].SetValue(App()->GetColorTable()->NameAt(row.at(i)));
}

static void ApplyProperties(TextFx& effect, const ColorPropertyList& props)
{
	for (const auto& prop : props)
		effect.SetColorPropertyValue(prop.GetClass(), prop.GetValue());
}

int ColorSchemeTable::Find(TextFx& effect)
{
	const auto& props = effect.GetColorProperties();
	const auto layout = LayoutOf(props);
	auto colors = App()->GetColorTable();
	ColorRow row;
	for (const auto& prop : props)
	{
		int index = 0;
		while (index < colors->GetCount() && colors->NameAt(index) != prop.GetValueW())
			++index;
		if (index == colors->GetCount())
			return -1;
		row.push_back(static_cast<unsigned char>(index));
	}

	for (int i = 0; i < GetCount(); ++i)
	{
		if (ObjectAt(i).GetRow(layout) == row)
			return i;
	}
	return -1;
}

void ColorSchemeTable::ApplyDefault(TextFx& effect)
{
	// BannerMania starts with the Blue color set on a color display.
	auto props = effect.GetColorProperties();
	SetRow(props, LookupName(L"Blue"));
	ApplyProperties(effect, props);
}

void ColorSchemeTable::Apply(int index, TextFx& effect, TextFx* other)
{
	const auto& scheme = ObjectAt(index);
	auto first = effect.GetColorProperties();
	SetRow(first, scheme);
	if (other)
	{
		auto second = other->GetColorProperties();
		SetRow(second, scheme);
		ApplyProperties(*other, second);
	}
	ApplyProperties(effect, first);
}

// Carry custom colors across an effect change when no preset matches.
// These rules were reverse engineered from the original BANNER.EXE.
// Slots are positions in the DOS property order for each layout. Matching
// layouts copy every slot. Different layouts copy the first four by position,
// then map fills and outlines according to the source and target layouts.
// For example, Shaded Block shades 1, 3 and 5 become Balloon colors 1, 2
// and 3. In reverse, each balloon color fills two consecutive shades.
// Unmapped slots keep the preset values supplied by the caller.
// See docs/dos-color-sets.md for the full mapping and contrast exceptions.
static void TransferCustom(const ColorPropertyList& source, ColorPropertyList& target)
{
	const auto from = LayoutOf(source);
	const auto to = LayoutOf(target);
	for (size_t i = 0; i < (from == to ? source.size() : 4); ++i)
		target[i].SetValue(source[i].GetValue());

	if (from == to || from == ColorLayout::Basic || to == ColorLayout::Basic)
		return;

	const auto fill = source[4].GetValue();
	if (to == ColorLayout::Perspective)
	{
		if (fill != L"White")
			target[4].SetValue(fill);
		return;
	}

	target[4].SetValue(fill);
	if (to == ColorLayout::TwoOutline)
	{
		if (target[3].GetValue() == L"White")
			target[3].SetValue(L"Black");
		return;
	}

	wstring outline = L"Black";
	if (from == ColorLayout::Shaded)
		outline = source[10].GetValue();
	else if (from == ColorLayout::Balloon)
		outline = source[7].GetValue();
	else if (source.size() > 5)
		outline = source[5].GetValue();
	target[5].SetValue(outline);

	switch (to)
	{
	case ColorLayout::Vibes:
		target[6].SetValue(fill);
		target[7].SetValue(outline);
		break;
	case ColorLayout::ThreeLayer:
		if (from == ColorLayout::Shaded || from == ColorLayout::Balloon)
		{
			target[6].SetValue(source[from == ColorLayout::Shaded ? 7 : 5].GetValue());
			target[7].SetValue(outline);
		}
		break;
	case ColorLayout::Shaded:
		target[10].SetValue(outline);
		for (size_t i = 0; i < 6; ++i)
		{
			size_t slot = 4;
			if (from == ColorLayout::ThreeLayer && i >= 3)
				slot = 6;
			else if (from == ColorLayout::Balloon)
				slot += i / 2;
			target[4 + i].SetValue(source[slot].GetValue());
		}
		break;
	case ColorLayout::Balloon:
		target[7].SetValue(outline);
		if (from == ColorLayout::Shaded)
		{
			target[5].SetValue(source[6].GetValue());
			target[6].SetValue(source[8].GetValue());
		}
		else if (from == ColorLayout::ThreeLayer)
			target[5].SetValue(source[6].GetValue());
		else
		{
			target[5].SetValue(fill);
			target[6].SetValue(fill);
		}
		if (target[0].GetValue() == target[8].GetValue())
			target[8].SetValue(L"White");
		break;
	}
}

void ColorSchemeTable::Transfer(TextFx& source, TextFx& destination)
{
	const int index = Find(source);
	if (index >= 0)
	{
		Apply(index, destination);
		return;
	}

	auto target = destination.GetColorProperties();
	// DOS seeds unassigned custom slots from the fifth preset.
	SetRow(target, ObjectAt(4));
	TransferCustom(source.GetColorProperties(), target);
	ApplyProperties(destination, target);
}

