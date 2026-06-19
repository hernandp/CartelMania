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
#include "MainWindow.h"
#include "banner.h"
#include "bannerline.h"
#include "debug.h"
#include "TextEditToolWnd.h"
#include "ColorSelToolWnd.h"
#include "AppSettings.h"
#include "TextFx.h"
#include "ColorComboBox.h"
#include "colorTable.h"
#include "AboutDlg.h"
#include "CartelManiaApp.h"
#include "Geometry.h"

using namespace std;

namespace
{
	bool IsUnset(const POINT& value)
	{
		return value.x == -1 && value.y == -1;
	}

	template <class TToolWindow>
	void ToggleFixedToolWindow(TToolWindow& toolWindow, HWND owner, const POINT& position)
	{
		if (toolWindow.m_hWnd && toolWindow.IsWindowVisible())
		{
			toolWindow.ShowWindow(SW_HIDE);
			return;
		}

		if (!toolWindow.m_hWnd)
		{
			HWND toolHandle = toolWindow.Create(owner);
			XASSERT(toolHandle);
			if (!toolHandle)
				return;
		}

		toolWindow.SetWindowPos(nullptr, position.x, position.y, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		toolWindow.ShowWindow(SW_SHOWNA);
	}

	template <class TToolWindow>
	void ToggleResizableToolWindow(TToolWindow& toolWindow, HWND owner, const POINT& position, const POINT& size)
	{
		if (toolWindow.m_hWnd && toolWindow.IsWindowVisible())
		{
			toolWindow.ShowWindow(SW_HIDE);
			return;
		}

		if (!toolWindow.m_hWnd)
		{
			RECT initialRect = { position.x, position.y, position.x + size.x, position.y + size.y };
			HWND toolHandle = toolWindow.Create(owner, initialRect);
			XASSERT(toolHandle);
			if (!toolHandle)
				return;
		}

		toolWindow.SetWindowPos(nullptr, position.x, position.y, size.x, size.y, SWP_NOZORDER);
		toolWindow.ShowWindow(SW_SHOWNA);
	}

	class CManagedPrintPreviewWindow : public CPrintPreviewWindowImpl<CManagedPrintPreviewWindow>
	{
	public:
		DECLARE_WND_CLASS_EX(L"CartelMania_PrintPreview", CS_VREDRAW | CS_HREDRAW, -1)

		bool OpenDefaultPrinter(const DEVMODE* devMode)
		{
			return m_ownedPrinter.OpenDefaultPrinter(devMode);
		}

		HANDLE GetPrinterHandle() const
		{
			return m_ownedPrinter.m_hPrinter;
		}

		void EnableAutoDelete()
		{
			m_autoDelete = true;
		}

		void OnFinalMessage(HWND)
		{
			if (m_autoDelete)
				delete this;
		}

	private:
		CPrinter m_ownedPrinter;
		bool m_autoDelete = false;
	};
}

// ---------------------------------------------------------------------------

LRESULT CManiaMainWnd::OnFileNew(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	return LRESULT();
}

LRESULT CManiaMainWnd::OnFileOpen(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	CFileDialog fd(FALSE, L".cmania", NULL, 6, L"Cartelmania Files (*.cmania)\0*.cmania\0\0", this->m_hWnd);
	fd.m_bOpenFileDialog = TRUE;
	fd.m_ofn.Flags |= OFN_FILEMUSTEXIST;
	if ((fd.DoModal(m_hWnd) == IDOK) && fd.m_szFileName)
	{
		ptrdiff_t errorOffset = 0;
		if (!App()->GetBanner()->Deserialize(fd.m_szFileName, errorOffset))
		{
			wchar_t message[256];
			if (errorOffset > 0)
			{
				StringCchPrintf(message, _countof(message),
					L"Cannot open this CartelMania file. XML parsing failed near offset %td.", errorOffset);
			}
			else
			{
				StringCchCopy(message, _countof(message),
					L"Cannot open this file. Check if it's a valid CartelMania file.");
			}

			MessageBox(message, L"Open Error", MB_OK | MB_ICONERROR);
			return 0;
		}

		FixupSelectionByLayout();
		m_pageDADirty = true;
		Invalidate(TRUE);
		NotifyActiveToolboxes(NOTIFY_ALL);
	}

	return 0;
}

LRESULT CManiaMainWnd::OnFileSave(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	CFileDialog fd(FALSE, L".cmania", NULL, 6, L"Cartelmania Files (*.cmania)\0*.cmania\0\0", this->m_hWnd);
	if ((fd.DoModal(m_hWnd) == IDOK) && fd.m_szFileName)
	{
		if (!App()->GetBanner()->Serialize(fd.m_szFileName))
		{
			MessageBox(L"Cannot save the CartelMania file.", L"Save Error", MB_OK | MB_ICONERROR);
		}
	}

	return 0;
}

LRESULT CManiaMainWnd::OnClose(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	DestroyWindow();
	return 0;
}

LRESULT CManiaMainWnd::OnDestroy(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
	PostQuitMessage(0);
	return 0;
}

LRESULT CManiaMainWnd::OnCreate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL & bHandled)
{
	XASSERT(m_statusBar.Create(*this, rcDefault, NULL, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, NULL, IDC_STATUSBAR));
	XASSERT(m_imgList.Create(32,32, ILC_COLOR32 | ILC_MASK, 40, 40));
	XASSERT(m_toolbar.Create(*this, 0, nullptr, WS_VISIBLE | WS_CHILD , TBSTYLE_EX_DOUBLEBUFFER, IDC_TOOLBAR));
	
	auto hMod = GetModuleHandle(0);
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_NEW)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_OPEN)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_SAVE)));

	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_COLORTOOLBOX)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_TEXTEDIT)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_LINELAYOUT)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_TEXTEFFECT)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_PAGELAYOUT)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_SHAPETOOL)));
	
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_PRINT)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_PRINTPREVIEW)));
	m_imgList.AddIcon(LoadIcon(hMod, MAKEINTRESOURCE(IDI_PAGESETUP)));

	m_toolbar.SetImageList(m_imgList, 0);

	const DWORD buttonStyles = BTNS_AUTOSIZE;
	TBBUTTON tbButtons[] =
	{
		{ 0, ID_FILE_NEW,			TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"New" },
		{ 1, ID_FILE_OPEN,			TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"Open" },
		{ 2, ID_FILE_SAVE,			TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"Save" },
		{ 0, NULL, NULL, TBSTYLE_SEP, {0}, 0, 0 },
		{ 9,  ID_CMD_PRINT,         TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"Print" },
		{ 10, ID_CMD_PRINTPRE,      TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"Print Preview" },
		{ 11, ID_CMD_PAGESETUP,     TBSTATE_ENABLED, buttonStyles, {0}, 0, (INT_PTR) L"Page Setup" },
		{ 0, NULL, NULL, BTNS_SEP, {0}, 0, 0 },
		{ 3, ID_CMD_COLORTOOL,		TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Color" },
		{ 4, ID_CMD_EDITTEXT,		TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Text" },
		{ 5, ID_CMD_LINELAYOUTTOOL,	TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Line Layout" },
		{ 6, ID_CMD_EFFECTTOOL,		TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Effect" },
		{ 8, ID_CMD_OPENSHAPETOOL,	TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Shape" },
		{ 7, ID_CMD_LAYOUTSETUPTOOL,TBSTATE_ENABLED, buttonStyles | BTNS_CHECK, {0}, 0, (INT_PTR) L"Page Layout" }
	};
	m_toolbar.SetButtonStructSize(sizeof(TBBUTTON));
	m_toolbar.AddButtons(_countof(tbButtons), tbButtons);
	m_toolbar.AutoSize();

	UpdateMenu();
	return 1L;
}

LRESULT CManiaMainWnd::OnSize(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	m_pageDADirty = true;
	m_toolbar.SendMessageW(WM_SIZE, wParam, lParam);
	m_statusBar.SendMessageW(WM_SIZE, wParam, lParam);
	return 0L;
}

LRESULT CManiaMainWnd::OnLButtonDown(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	POINT pt;
	pt.x = GET_X_LPARAM(lParam);
	pt.y = GET_Y_LPARAM(lParam);

	auto banner = App()->GetBanner();

	CRect rcPageDA;
	Gdiplus::RectF line1Rect, line2Rect;
	GetPageDisplayAreaRect(&rcPageDA);
	banner->GetLineRects(banner->CalcRect(&rcPageDA), line1Rect, line2Rect, true);

	if (line1Rect.Contains((float)pt.x, (float)pt.y))
	{
		m_lineSelState.first = true;
		m_lineSelState.second = false;
		InvalidatePageDA();
		NotifyActiveToolboxes(NOTIFY_ALL);
	}
	else if (banner->GetLayout() != BannerLayout::SingleLine && line2Rect.Contains((float)pt.x, (float)pt.y))
	{
		m_lineSelState.first = false;
		m_lineSelState.second = true;
		InvalidatePageDA();
		NotifyActiveToolboxes(NOTIFY_ALL);
	}

	return 0L;
}

LRESULT CManiaMainWnd::OnNcActivate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	// The window to be activated is one of our toolboxes? Do not show us as inactive,
	// as it's common with floating toolboxes behavior in Windows applications
	//

	HWND hWndOther = reinterpret_cast<HWND>(lParam);

	if (hWndOther && 
		(hWndOther == m_shapeSelectToolWnd.m_hWnd ||
		 hWndOther == m_textEditToolWnd.m_hWnd ||
		 hWndOther == m_colorSelectToolWnd.m_hWnd ||
		 hWndOther == m_lineLayoutToolWnd.m_hWnd ||
		 hWndOther == m_layoutSetupToolWnd.m_hWnd || 
		 hWndOther == m_effectToolWnd.m_hWnd ) )
	{
		return DefWindowProc(WM_NCACTIVATE, TRUE, lParam);
	}

	return DefWindowProc(WM_NCACTIVATE, wParam, lParam);
}

void CManiaMainWnd::NotifyActiveToolboxes(DWORD dwNotifyFlags)
{
	if ((dwNotifyFlags & NOTIFY_COLOR) && m_colorSelectToolWnd)
		m_colorSelectToolWnd.UpdateUI();

	if ((dwNotifyFlags & NOTIFY_TEXTEDIT) &&m_textEditToolWnd)
		m_textEditToolWnd.UpdateUI();

	if ((dwNotifyFlags & NOTIFY_SHAPE) && m_shapeSelectToolWnd)
		m_shapeSelectToolWnd.UpdateUI();

	if ((dwNotifyFlags & NOTIFY_EFFECT) && m_effectToolWnd)
		m_effectToolWnd.UpdateUI();
}

void CManiaMainWnd::InvalidatePageDA()
{
	RECT rc;
	GetPageDisplayAreaRect(&rc);
	InvalidateRect(&rc, FALSE);
}

int CManiaMainWnd::GetClientRect(_Out_ LPRECT lpRect) const
{
	int info[] = { 1, 0,
		1, IDC_TOOLBAR,
		1, IDC_STATUSBAR,
		0, 0 };
	GetEffectiveClientRect(m_hWnd, lpRect, info);
	return TRUE;
}

void CManiaMainWnd::CalcPixelsPerMm(float& horizontalRatio, float& verticalRatio)
{
	CRect rc;
	GetPageDisplayAreaRect(&rc);
	horizontalRatio = float(rc.Width()) / float(App()->GetBanner()->GetSizeMm().Width);
	verticalRatio = float(rc.Height()) / float(App()->GetBanner()->GetSizeMm().Height);
}

void CManiaMainWnd::DoPaint(CDCHandle hDC)
{
	DrawClientArea(hDC);

	CRect rcPageDA;
	GetPageDisplayAreaRect(&rcPageDA);

	auto banner = App()->GetBanner();
	banner->PaintOn(hDC, &rcPageDA);

	// Draw page divisions, if needed

	Gdiplus::Graphics gr(hDC);

	Gdiplus::Pen dashPen(Gdiplus::Color::Gray, 2);
	dashPen.SetDashStyle(Gdiplus::DashStyleDot);

	auto pageCountX = banner->GetPageCountXAxis();
	auto pageCountY = banner->GetPageCountYAxis();	
	float easyGlueMarginMm = (float) banner->IsEasyGlueActive() ? banner->GetEasyGlueMarginSizeMm() : 0.0f;
	float xPixelsPerMm, yPixelsPerMm;

	CalcPixelsPerMm(xPixelsPerMm, yPixelsPerMm);
	
	int x = rcPageDA.left;
	
	for (int i = 1; i < pageCountX; ++i)
	{
		x += int((App()->GetPrintableAreaMm().Width * xPixelsPerMm) - (easyGlueMarginMm * xPixelsPerMm));
		gr.DrawLine(&dashPen, x, rcPageDA.top, x, rcPageDA.bottom);
	}

	int y = rcPageDA.top;
	for (int i = 1; i < pageCountY; ++i)
	{
		y += int((App()->GetPrintableAreaMm().Height * yPixelsPerMm) - (easyGlueMarginMm * yPixelsPerMm));
		gr.DrawLine(&dashPen, rcPageDA.left, y, rcPageDA.right, y);
	}

	// Selection marks

	Gdiplus::RectF line1Rect, line2Rect;
	Gdiplus::RectF bannerRect = banner->CalcRect(&rcPageDA);
	banner->GetLineRects(bannerRect, line1Rect, line2Rect, true);
	FixupSelectionByLayout();

	if (m_lineSelState.first )
	{
		gr.TranslateTransform(line1Rect.X, line1Rect.Y);
		DrawSelectionMark(gr, line1Rect);
		gr.TranslateTransform(-line1Rect.X, -line1Rect.Y);
	}
	else if (m_lineSelState.second )
	{		
		gr.TranslateTransform(line2Rect.X, line2Rect.Y);
		DrawSelectionMark(gr, line2Rect);
		gr.TranslateTransform(-line2Rect.X, -line2Rect.Y);
	}
}

void CManiaMainWnd::FixupSelectionByLayout()
{
	// Force selection to line 1 if SingleLine is selected. This is to workaround the case
	// where the user has line-2 selected and changes to SingleLine layout.
	//
	if (App()->GetBanner()->GetLayout() == BannerLayout::SingleLine)
	{
		m_lineSelState.first = true;
		m_lineSelState.second = false;
	}
}

void CManiaMainWnd::DrawSelectionMark(Gdiplus::Graphics &gr, const Gdiplus::RectF& rect)
{
	const Gdiplus::Pen selMarkerPen(Gdiplus::Color::Green, 3);
	const float margin_L = 8.0f;
	const float margin_R = 8.0f;
	const float margin_T = 8.0f;
	const float margin_B = 8.0f;
	const float bracket_len = 24.0f;

	Gdiplus::PointF bracketL[]{
		{bracket_len,margin_L},
		{margin_L,margin_T},
		{margin_L, rect.Height - margin_B},
		{ bracket_len, rect.Height - margin_B } };

	Gdiplus::PointF bracketR[]{
		{ rect.Width - margin_R - bracket_len, margin_T },
		{ rect.Width - margin_R , margin_T },
		{ rect.Width - margin_R, rect.Height - margin_B},
		{ rect.Width - margin_R - bracket_len, rect.Height - margin_B }
	};

	gr.DrawLines(&selMarkerPen, bracketL, _countof(bracketL));
	gr.DrawLines(&selMarkerPen, bracketR, _countof(bracketR));
}

void CManiaMainWnd::DoPageSetupDialog()
{
	CPageSetupDialog psDlg(PSD_INTHOUSANDTHSOFINCHES);
	if (psDlg.DoModal() == IDOK)
	{
		psDlg.GetPaperSize();

		/*DEVMODE* pDevMode = psDlg.GetDevMode();
		if (pDevMode)
		{
			CDevMode dm(pDevMode);
			dm.m_pDevMode->dmS
		}

		psDlg.GetPaperSize();*/
	}
}

bool CManiaMainWnd::GetPageDisplayAreaRect(RECT* lpRect)
{
	if (!m_pageDADirty)
	{
		*lpRect = m_cachedPageDA;
	}
	else
	{
		const Gdiplus::Size bannerSize = App()->GetBanner()->GetSizeMm();
		Gdiplus::RectF pageRect(0, 0, float(bannerSize.Width), float(bannerSize.Height));

		const int clientAreaMarginTop = 16;
		const int clientAreaMarginBottom = 16;
		const int clientAreaMarginSides = 16;

		// Adjust the preliminary rect to ratio to fill window client area
		CRect rcClient;
		GetClientRect(&rcClient);
		const Gdiplus::RectF rcClientArea(
			float(rcClient.left + clientAreaMarginSides),
			float(rcClient.top + clientAreaMarginTop),
			float(rcClient.Width() - clientAreaMarginSides),
			float(rcClient.Height() - clientAreaMarginBottom)
		);

		const float bannerRectRatio = CalcAspectRatioToFit((float) bannerSize.Width, (float) bannerSize.Height,
			rcClientArea.Width, rcClientArea.Height);

		//const int cxRulerTop = int(14.0f * gr.GetDpiY() / 72.0f);
		pageRect.Height *= bannerRectRatio;
		pageRect.Width *= bannerRectRatio;
		pageRect.X = (rcClient.Width() / 2) - (pageRect.Width / 2);
		pageRect.Y = rcClient.top + (rcClient.Height() / 2) - (pageRect.Height / 2);

		lpRect->top = (LONG) pageRect.Y + clientAreaMarginTop;
		lpRect->left = (LONG) pageRect.X + clientAreaMarginSides;
		lpRect->bottom = LONG(pageRect.Y + pageRect.Height - clientAreaMarginBottom);
		lpRect->right = LONG(pageRect.X + pageRect.Width - clientAreaMarginSides);

		m_cachedPageDA = *lpRect;
		m_pageDADirty = false;
	}

	return true;
}

void CManiaMainWnd::DrawClientArea(CDCHandle hDC)
{
	Gdiplus::Graphics gr(hDC);
	CRect rcClient;

	GetClientRect(&rcClient);
	const Gdiplus::RectF rcClientArea((float) rcClient.left, (float) rcClient.top, float(rcClient.Width()), float(rcClient.Height()));

	// Background

	gr.FillRectangle(&Gdiplus::LinearGradientBrush(rcClientArea,
		Gdiplus::Color::DarkSlateBlue,
		Gdiplus::Color::DarkCyan,
		Gdiplus::LinearGradientModeVertical), rcClientArea);

	// Get current page size

	CRect rcPageDA;
	if (!GetPageDisplayAreaRect(&rcPageDA))
	{
		MessageBox(L"Cannot determine the current printer page size.\n\nPress Ok to select your page configuration.");
		DoPageSetupDialog();
	}

	// Draw banner WYSIWYG client area, keeping banner length and width aspect ratio.

	Gdiplus::Font rulerFont(&Gdiplus::FontFamily(L"Arial"), 14);

	// Draw page+shadow

	CRect pageShadow = rcPageDA;
	pageShadow.OffsetRect(1, 1);

	for (int i = 0; i < 16; ++i)
	{
		pageShadow.OffsetRect(16 - i, 16 - i);
		gr.DrawLine(&Gdiplus::Pen(Gdiplus::Color(i * (128 / 16), 0, 0, 0)),
			Gdiplus::Point(rcPageDA.left + rcPageDA.Width() + 16 - i, rcPageDA.top + 16 - i),
			Gdiplus::Point(rcPageDA.left + rcPageDA.Width() + 16 - i, rcPageDA.top + rcPageDA.Height() + 16 - i));
	}

	gr.FillRectangle(&Gdiplus::SolidBrush(Gdiplus::Color::White),
		Gdiplus::Rect(rcPageDA.left, rcPageDA.top, rcPageDA.Width(), rcPageDA.Height()));	
}

LRESULT CManiaMainWnd::OnEditText(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	POINT position = App()->GetSettings()->lastTextEditToolPos;
	if (IsUnset(position))
		position = { 0, 0 };

	ToggleFixedToolWindow(m_textEditToolWnd, m_hWnd, position);
	return 0;
}

LRESULT CManiaMainWnd::OnFileExit(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	if (IDOK == (
		MessageBoxW(L"Do you want to exit CartelMania?", L"Exit", MB_ICONQUESTION | MB_OKCANCEL)))
	{
		CloseWindow(m_hWnd);
		DestroyWindow();
	}
	return 0L;
}

LRESULT CManiaMainWnd::OnHelpAbout(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	AboutDialog dlg;
	dlg.DoModal();
	return 0L;
}

LRESULT CManiaMainWnd::OnDebugDrawVertices(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	App()->GetSettings()->debugDrawVertices = !App()->GetSettings()->debugDrawVertices;
	InvalidateRect(nullptr, FALSE);
	UpdateMenu();
	return 0L;
}

LRESULT CManiaMainWnd::OnDebugDisablePathFill(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	App()->GetSettings()->debugDisableFillPath = !App()->GetSettings()->debugDisableFillPath;
	InvalidateRect(nullptr, FALSE);
	UpdateMenu();
	return 0L;
}

LRESULT CManiaMainWnd::OnDebugDisablePathSubdivision(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	App()->GetSettings()->debugDisableSubdiv = !App()->GetSettings()->debugDisableSubdiv;
	App()->GetBanner()->RegenPathAndRedraw();
	InvalidateRect(nullptr, FALSE);
	UpdateMenu();
	return 0L;
}

LRESULT CManiaMainWnd::OnDebugDrawBoundingRects(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	App()->GetSettings()->debugDrawBoundingRects = !App()->GetSettings()->debugDrawBoundingRects;
	InvalidateRect(nullptr, FALSE);
	UpdateMenu();
	return 0L;
}

LRESULT CManiaMainWnd::OnLayoutSetupTool(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	POINT position = App()->GetSettings()->lastLayoutEditToolPos;
	if (IsUnset(position))
		position = { 0, 0 };

	ToggleFixedToolWindow(m_layoutSetupToolWnd, m_hWnd, position);
	return 0L;
}

LRESULT CManiaMainWnd::OnLineLayoutTool(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	POINT position = App()->GetSettings()->lastLineLayoutToolPos;
	POINT size = App()->GetSettings()->lastLineLayoutToolSize;
	if (IsUnset(position))
		position = { 0, 0 };
	if (IsUnset(size))
		size = { 150, 275 };

	ToggleResizableToolWindow(m_lineLayoutToolWnd, m_hWnd, position, size);
	return 0L;
}

BannerLine* CManiaMainWnd::GetBannerLineFromSelState()
{
	if (m_lineSelState.first)
		return App()->GetBanner()->GetTopLine();
	else if (m_lineSelState.second)
		return App()->GetBanner()->GetBottomLine();
	else
		return nullptr; // This should not happen.
}

void CManiaMainWnd::NotifyToolboxClose(HWND hWnd)
{
	if (m_colorSelectToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_COLORTOOL, FALSE);

	if (m_layoutSetupToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_LAYOUTSETUPTOOL, FALSE);

	if (m_textEditToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_EDITTEXT, FALSE);

	if (m_lineLayoutToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_LINELAYOUTTOOL, FALSE);

	if (m_shapeSelectToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_OPENSHAPETOOL, FALSE);

	if (m_effectToolWnd.m_hWnd == hWnd)
		m_toolbar.CheckButton(ID_CMD_EFFECTTOOL, FALSE);
}

LRESULT CManiaMainWnd::OnOpenColorTool(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	POINT position = App()->GetSettings()->lastColorEditToolPos;
	if (IsUnset(position))
	{
		RECT clientRect;
		GetClientRect(&clientRect);
		ClientToScreen(&clientRect);
		position = { clientRect.left, clientRect.top };
	}

	ToggleFixedToolWindow(m_colorSelectToolWnd, m_hWnd, position);
	return 0L;
}

LRESULT CManiaMainWnd::OnOpenShapeTool(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	POINT position = App()->GetSettings()->lastShapeEditToolPos;
	POINT size = App()->GetSettings()->lastShapeEditToolSize;
	if (IsUnset(position))
		position = { 0, 0 };
	if (IsUnset(size))
		size = { 150, 275 };

	ToggleResizableToolWindow(m_shapeSelectToolWnd, m_hWnd, position, size);
	return 0L;
}

LRESULT CManiaMainWnd::OnOpenEffectTool(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL & bHandled)
{
	POINT position = App()->GetSettings()->lastEffectToolPos;
	POINT size = App()->GetSettings()->lastEffectToolSize;
	if (IsUnset(position))
		position = { 0, 0 };
	if (IsUnset(size))
		size = { 150, 275 };

	ToggleResizableToolWindow(m_effectToolWnd, m_hWnd, position, size);
	return 0L;
}

LRESULT CManiaMainWnd::OnPrint(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	CPrintJob job;
	CPrintDialogEx printDlg;
	printDlg.m_pdex.hDevMode = App()->GetDevMode()->CopyToHDEVMODE();
	printDlg.DoModal();
	
	CPrinter printer;
	if (printer.OpenPrinterW(printDlg.GetDeviceName(), printDlg.GetDevMode()))
	{
		int pageCountX = App()->GetBanner()->GetPageCountXAxis();
		int pageCountY = App()->GetBanner()->GetPageCountYAxis();
		int totalPageCount = pageCountX * pageCountY;
		m_printJobInfo.m_pageCountX = pageCountX;
		m_printJobInfo.m_pageCountY = pageCountY;

		job.StartPrintJob(false, printer.m_hPrinter, 
			printDlg.GetDevMode(), 
			&m_printJobInfo, 
			App()->GetDocumentName().c_str(),
			0,
			totalPageCount - 1);
	}

	GlobalFree(printDlg.m_pdex.hDevMode);
	return 0L;
}

LRESULT CManiaMainWnd::OnPrintPreview(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	auto previewWindow = std::make_unique<CManagedPrintPreviewWindow>();
	if (!previewWindow->OpenDefaultPrinter(App()->GetDevMode()->m_pDevMode))
	{
		MessageBox(L"Cannot open the default printer for print preview.", L"Print Preview Error", MB_OK | MB_ICONERROR);
		return 0L;
	}

	int pageCountX = App()->GetBanner()->GetPageCountXAxis();
	int pageCountY = App()->GetBanner()->GetPageCountYAxis();
	int totalPageCount = pageCountX * pageCountY;
	m_printJobInfo.m_pageCountX = pageCountX;
	m_printJobInfo.m_pageCountY = pageCountY;

	previewWindow->SetPrintPreviewInfo(previewWindow->GetPrinterHandle(), App()->GetDevMode()->m_pDevMode,
		&m_printJobInfo, 0, totalPageCount - 1);
	previewWindow->SetPage(0);
	if (!previewWindow->Create(*this, rcDefault, L"Print Preview", WS_OVERLAPPEDWINDOW, WS_EX_CLIENTEDGE))
	{
		MessageBox(L"Cannot create the print preview window.", L"Print Preview Error", MB_OK | MB_ICONERROR);
		return 0L;
	}

	previewWindow->EnableAutoDelete();
	previewWindow.release()->ShowWindow(SW_SHOWNORMAL);
	return 0L;
}

LRESULT CManiaMainWnd::OnPageSetup(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL& bHandled)
{
	CPageSetupDialog pageSetupDlg;
	pageSetupDlg.DoModal();
	return 0L;
}

// ---------------------------------------------------------------------------

void CManiaMainWnd::UpdateMenu()
{
	HMENU hMenu = GetMenu();

	if (hMenu)
	{		
		HMENU hDebugMenu = GetSubMenu(hMenu, 7);
		if (hDebugMenu)
		{
			CheckMenuItem(hDebugMenu, ID_DEBUG_DRAWVERTICES, App()->GetSettings()->debugDrawVertices ? MF_CHECKED : MF_UNCHECKED);
			CheckMenuItem(hDebugMenu, ID_DEBUG_DISABLEPATHFILL, App()->GetSettings()->debugDisableFillPath ? MF_CHECKED : MF_UNCHECKED);
			CheckMenuItem(hDebugMenu, ID_DEBUG_DISABLEPATHSUBDIVISION, App()->GetSettings()->debugDisableSubdiv ? MF_CHECKED : MF_UNCHECKED);
		}
	}
}

// ---------------------------------------------------------------------------
