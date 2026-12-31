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
#include "EffectTable.h"
#include "debug.h"

using namespace std;

void EffectTable::Init()
{
	//
	// I18N Warning: Always keep English names stored HERE AS-IS, as they are
	//               referenced in saved XML files (see Banner::Serialize method). I18N must be done
	//               at 'UI level'.
	//

	dprintf(L"Initializing Effect Table...\n");

	m_table.push_back(make_pair(L"Solid",				[] { return make_unique<TextFxSolid>(); }));
	m_table.push_back(make_pair(L"Thick Outline",		[] { return make_unique<TextFxSolid>(TextFxSolid::Style::ThickOutline); }));
	m_table.push_back(make_pair(L"Italic",				[] { return make_unique<TextFxSolid>(TextFxSolid::Style::Italic); }));
	m_table.push_back(make_pair(L"Blended",			[] { return make_unique<TextFxBlend>(); }));
	m_table.push_back(make_pair(L"Traced Letters",	[] { return make_unique<TextFxTrace>(OutlineMode::Letters); }));
	m_table.push_back(make_pair(L"Traced Words",		[] { return make_unique<TextFxTrace>(OutlineMode::Words); }));
	m_table.push_back(make_pair(L"Traced Blended",	[] { return make_unique<TextFxTrace>(OutlineMode::Blended); }));
	m_table.push_back(make_pair(L"Two Outline Letters",	[] { return make_unique<TextFxTwoOutlines>(OutlineMode::Letters); }));
	m_table.push_back(make_pair(L"Two Outline Words",	[] { return make_unique<TextFxTwoOutlines>(OutlineMode::Words); }));
	m_table.push_back(make_pair(L"Two Outline Blended",	[] { return make_unique<TextFxTwoOutlines>(OutlineMode::Blended); }));
	m_table.push_back(make_pair(L"Vibes",				[] { return make_unique<TextFxVibes>(); }));
	m_table.push_back(make_pair(L"Two Layer",			[] { return make_unique<TextFxLayer>(TextFxLayer::Mode::Two); }));
	m_table.push_back(make_pair(L"Three Layer",		[] { return make_unique<TextFxLayer>(TextFxLayer::Mode::Three); }));
	m_table.push_back(make_pair(L"Deep Layer",			[] { return make_unique<TextFxLayer>(TextFxLayer::Mode::Deep); }));
	m_table.push_back(make_pair(L"Upper Left Block",	[] { return make_unique<TextFxBlock>(BlockDirection::TopLeft, TextFxBlock::Style::Solid); }));
	m_table.push_back(make_pair(L"Upper Right Block",	[] { return make_unique<TextFxBlock>(BlockDirection::TopRight, TextFxBlock::Style::Solid); }));
	m_table.push_back(make_pair(L"Lower Right Block",	[] { return make_unique<TextFxBlock>(BlockDirection::BottomRight, TextFxBlock::Style::Solid); }));
	m_table.push_back(make_pair(L"Lower Left Block",	[] { return make_unique<TextFxBlock>(BlockDirection::BottomLeft, TextFxBlock::Style::Solid); }));
	m_table.push_back(make_pair(L"Shaded Block",		[] { return make_unique<TextFxBlock>(BlockDirection::TopLeft, TextFxBlock::Style::Shaded); }));
	using Mode = TextFxPerspective::Mode;
	m_table.push_back(make_pair(L"Vanishing Up",		[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Up, Mode::Vanishing); }));
	m_table.push_back(make_pair(L"Vanishing Down",	[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Down, Mode::Vanishing); }));
	m_table.push_back(make_pair(L"Perspective Up",	[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Up); }));
	m_table.push_back(make_pair(L"Perspective Down",	[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Down); }));
	m_table.push_back(make_pair(L"Zoom Up",			[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Up, Mode::Zoom); }));
	m_table.push_back(make_pair(L"Zoom Down",			[] { return make_unique<TextFxPerspective>(PerspectiveDirection::Down, Mode::Zoom); }));
	m_table.push_back(make_pair(L"Baseline Shadow",	[] { return make_unique<TextFxShadow>(ShadowType::Baseline); }));
	m_table.push_back(make_pair(L"Rear Shadow (DOS)",	[] { return make_unique<TextFxShadow>(ShadowType::DosRear); }));
	m_table.push_back(make_pair(L"Fore Shadow (DOS)",	[] { return make_unique<TextFxShadow>(ShadowType::DosFore); }));
	m_table.push_back(make_pair(L"Wacky",				[] { return make_unique<TextFxCharacters>(TextFxCharacters::Mode::Wacky); }));
	m_table.push_back(make_pair(L"Rolling",			[] { return make_unique<TextFxCharacters>(TextFxCharacters::Mode::Rolling); }));
	m_table.push_back(make_pair(L"Staggered",			[] { return make_unique<TextFxCharacters>(TextFxCharacters::Mode::Staggered); }));
	m_table.push_back(make_pair(L"Vertical",			[] { return make_unique<TextFxCharacters>(TextFxCharacters::Mode::Vertical); }));
	m_table.push_back(make_pair(L"Accordion",			[] { return make_unique<TextFxDecorated>(TextFxDecorated::Mode::Accordion); }));
	m_table.push_back(make_pair(L"Balloon",			[] { return make_unique<TextFxDecorated>(TextFxDecorated::Mode::Balloon); }));
	m_table.push_back(make_pair(L"Two Outlines",		[] { return make_unique<TextFxTwoOutlines>(); }));
	m_table.push_back(make_pair(L"Rear Shadow",			[] { return make_unique<TextFxShadow>(ShadowType::Rear); }));
	m_table.push_back(make_pair(L"Fore Shadow",			[] { return make_unique<TextFxShadow>(ShadowType::Fore); }));
	m_table.push_back(make_pair(L"Block Top-Left",		[] { return make_unique<TextFxBlock>(BlockDirection::TopLeft);	}));
	m_table.push_back(make_pair(L"Block Top-Right",		[] { return make_unique<TextFxBlock>(BlockDirection::TopRight);	}));
	m_table.push_back(make_pair(L"Block Bottom-Left",	[] { return make_unique<TextFxBlock>(BlockDirection::BottomLeft);	}));
	m_table.push_back(make_pair(L"Block Bottom-Right",	[] { return make_unique<TextFxBlock>(BlockDirection::BottomRight);	}));
}
