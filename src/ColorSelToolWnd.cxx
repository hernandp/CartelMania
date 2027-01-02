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
#include "ColorSelToolWnd.h"
#include "ColorComboBox.h"
#include "Debug.h"
#include "colorTable.h"
#include "banner.h"
#include "bannerline.h"
#include "CartelManiaApp.h"

using namespace std;

const int MarginLeft = 16;
const int MarginRight = 16;
const int ControlVSpacing = 6;
const int ControlHSpacing = 8;
const int LabelWidth = 126;
const int ComboWidth = 180;
const int WindowMarginTop = 16;
const int WindowMarginBottom = 16;
int ComboHeight;


BOOL ColorSelectToolWnd::OnCreate(LPCREATESTRUCT lpcs)
{
	DefWindowProc();
	SetClassLongPtr(m_hWnd, GCLP_HBRBACKGROUND, (LONG) COLOR_BTNFACE + 1);

	m_schemeLabel.Create(*this, rcDefault, L"Color Set", WS_CHILD);
	m_scheme.Create(*this, rcDefault, nullptr, WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, 0, ColorSetId);
	m_bothLines.Create(*this, rcDefault, L"Apply to both lines", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 0, BothLinesId);
	HFONT font = (HFONT) GetStockObject(DEFAULT_GUI_FONT);
	m_schemeLabel.SetFont(font);
	m_scheme.SetFont(font);
	m_bothLines.SetFont(font);

	auto schemes = App()->GetColorSchemeTable();
	for (int i = 0; i < schemes->GetCount(); ++i)
		m_scheme.AddString(schemes->NameAt(i).c_str());
	CreateControls();
	return TRUE;
}

void ColorSelectToolWnd::RefreshScheme()
{
	auto effect = App()->GetMainWindow()->GetBannerLineFromSelState()->GetTextFx();
	const int index = App()->GetColorSchemeTable()->Find(*effect);
	const bool hasCustom = m_scheme.GetCount() > App()->GetColorSchemeTable()->GetCount();
	if (index < 0 && !hasCustom)
		m_scheme.InsertString(0, L"Custom");
	else if (index >= 0 && hasCustom)
		m_scheme.DeleteString(0);
	m_scheme.SetCurSel(index < 0 ? 0 : index);
}

void ColorSelectToolWnd::CreateControls()
{
	auto textrend = App()->GetMainWindow()->GetBannerLineFromSelState()->GetTextFx();

	const int colPropCount = textrend->GetColorPropertyCount();
	const bool twoLines = App()->GetBanner()->GetLayout() != BannerLayout::SingleLine;
	const int extraRows = twoLines ? 2 : 1;
	RefreshScheme();
	if (!twoLines)
		m_bothLines.SetCheck(BST_UNCHECKED);
	m_bothLines.ShowWindow(twoLines ? SW_SHOW : SW_HIDE);
	
	for (int i = 0; i < colPropCount; ++i)
	{
		CStatic label;
		auto colorCombo = make_unique<CmColorComboBox>(App()->GetColorTable());

		HWND hLabel = label.Create(*this, rcDefault, L"", WS_CHILD);
		HWND hCombo = colorCombo->Create(*this, rcDefault, WS_CHILD | WS_TABSTOP, FirstPropertyId + i);
		XASSERT(hLabel != nullptr && hCombo != nullptr);

		const auto property = textrend->GetColorPropertyItem(i);
		label.SetWindowTextW(property.GetClass() == ColorPropertyClass::Balloon_Outline ?
			L"Balloon Outline" : property.GetClassString());
		label.SetFont((HFONT) GetStockObject(DEFAULT_GUI_FONT));

		RECT rc;
		colorCombo->GetWindowRect(&rc);
		ComboHeight = rc.bottom - rc.top;

		label.SetWindowPos(NULL,
			MarginLeft,
			((ControlVSpacing + ComboHeight) * (i + extraRows)) + WindowMarginTop,
			LabelWidth,
			ComboHeight,
			SWP_NOZORDER | SWP_SHOWWINDOW);

		colorCombo->SetWindowPos(NULL,
			MarginLeft + LabelWidth + ControlHSpacing,
			((ControlVSpacing + ComboHeight) * (i + extraRows)) + WindowMarginTop,
			ComboWidth,
			6 * ComboHeight, // drop size
			SWP_NOZORDER | SWP_SHOWWINDOW);

		colorCombo->SetTag(static_cast<int>(textrend->GetColorPropertyItem(i).GetClass()));

		colorCombo->SetCurSelByColorName(textrend->GetColorPropertyItem(i).GetValue());

		m_labelCtlList.push_back(label);
		m_comboCtlList.push_back(move(colorCombo));
	}
		
	const int comboLeft = MarginLeft + LabelWidth + ControlHSpacing;
	m_schemeLabel.SetWindowPos(NULL, MarginLeft, WindowMarginTop, LabelWidth, ComboHeight,
		SWP_NOZORDER | SWP_SHOWWINDOW);
	m_scheme.SetWindowPos(NULL, comboLeft, WindowMarginTop, ComboWidth, 12 * ComboHeight,
		SWP_NOZORDER | SWP_SHOWWINDOW);
	m_bothLines.SetWindowPos(NULL, comboLeft, WindowMarginTop + ComboHeight + ControlVSpacing,
		ComboWidth, ComboHeight, SWP_NOZORDER);

	// Adjust window to contents

	int cxVScroll = GetSystemMetrics(SM_CXVSCROLL);
	int iTotalHeight = ((colPropCount + extraRows) * (ControlVSpacing + ComboHeight) + WindowMarginTop);

	RECT rcDesiredClient{ 0, 0, MarginLeft + LabelWidth + ControlHSpacing + ComboWidth + cxVScroll,
		iTotalHeight + WindowMarginBottom };

	AdjustWindowRectEx(&rcDesiredClient, this->GetStyle(), FALSE, this->GetExStyle());

	SetWindowPos(NULL, 0, 0, rcDesiredClient.right - rcDesiredClient.left,
		rcDesiredClient.bottom - rcDesiredClient.top, SWP_NOREPOSITION | SWP_NOZORDER | SWP_NOMOVE);
}

HWND ColorSelectToolWnd::Create(_In_ HWND hWndParent)
{
	return CWindowImpl::Create(hWndParent, rcDefault, L"Color Selection", WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_EX_PALETTEWINDOW);
}

void ColorSelectToolWnd::UpdateUI()
{
	LockWindowUpdate(TRUE);
	for (auto& ctl : m_comboCtlList)
		ctl->DestroyWindow();

	for (auto& ctl : m_labelCtlList)
		ctl.DestroyWindow();

	m_comboCtlList.clear();
	m_labelCtlList.clear();

	CreateControls();
	LockWindowUpdate(FALSE);

	RedrawWindow(NULL, NULL, RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_INVALIDATE);
}

LRESULT ColorSelectToolWnd::OnCommand(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	auto banner = App()->GetBanner();
	auto line = App()->GetMainWindow()->GetBannerLineFromSelState();
	auto effect = line->GetTextFx();
	if ((HWND) lParam == m_scheme.m_hWnd)
	{
		// SELENDOK also fires when reselecting the same set for both lines.
		if (HIWORD(wParam) != CBN_SELENDOK)
			return 0L;

		auto schemes = App()->GetColorSchemeTable();
		const int offset = m_scheme.GetCount() - schemes->GetCount();
		const int index = m_scheme.GetCurSel() - offset;
		if (index < 0 || index >= schemes->GetCount())
		{
			RefreshScheme();
			return 0L;
		}

		TextFx* other = nullptr;
		if (banner->GetLayout() != BannerLayout::SingleLine && m_bothLines.GetCheck() == BST_CHECKED)
		{
			auto second = line == banner->GetTopLine() ? banner->GetBottomLine() : banner->GetTopLine();
			other = second->GetTextFx();
		}
		schemes->Apply(index, *effect, other);
		RefreshScheme();
		for (auto& combo : m_comboCtlList)
		{
			auto id = static_cast<ColorPropertyClass>(combo->GetTag().intVal);
			combo->SetCurSelByColorName(effect->GetColorPropertyValue(id));
		}
		banner->RegenPathAndRedraw();
	}
	else if (HIWORD(wParam) == CBN_SELCHANGE)
	{
		for (auto& combo : m_comboCtlList)
		{
			if (combo->m_hWnd != (HWND) lParam || combo->GetCurSel() == CB_ERR)
				continue;
			auto id = static_cast<ColorPropertyClass>(combo->GetTag().intVal);
			effect->SetColorPropertyValue(id, combo->GetCurSelColorName());
			RefreshScheme();
			banner->RegenPathAndRedraw();
			break;
		}
	}
	return 0L;
}

LRESULT ColorSelectToolWnd::OnNcActivate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	return DefWindowProc(WM_NCACTIVATE, TRUE, lParam);
}

void ColorSelectToolWnd::OnClose()
{
	App()->GetMainWindow()->NotifyToolboxClose(this->m_hWnd);
	DefWindowProc();
}

void ColorSelectToolWnd::OnWindowPosChanged(LPWINDOWPOS lpwPos)
{
	App()->GetSettings()->lastColorEditToolPos.x = lpwPos->x;
	App()->GetSettings()->lastColorEditToolPos.y = lpwPos->y;
}
