#include "DarkTheme.h"

#include <dwmapi.h>
#include <uxtheme.h>
#include <string>
#include <vector>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace
{
	// Undocumented messages and structures Windows uses to draw themed menu bars.
	constexpr UINT WM_UAHDRAWMENU = 0x0091;
	constexpr UINT WM_UAHDRAWMENUITEM = 0x0092;

	struct UAHMENU
	{
		HMENU menu;
		HDC dc;
		DWORD flags;
	};

	struct UAHMENUITEM
	{
		int position;
		DWORD itemMetrics[8];
		DWORD popupMetrics[5];
	};

	struct UAHDRAWMENUITEM
	{
		DRAWITEMSTRUCT draw;
		UAHMENU menu;
		UAHMENUITEM item;
	};

	DWORD WindowsBuild()
	{
		using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
		OSVERSIONINFOW version{};
		version.dwOSVersionInfoSize = sizeof(version);
		const auto getVersion = reinterpret_cast<RtlGetVersionFn>(
			GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
		return getVersion && getVersion(&version) == 0 ? version.dwBuildNumber : 0;
	}

	void FillColor(HDC dc, const RECT& area, COLORREF color)
	{
		SetDCBrushColor(dc, color);
		FillRect(dc, &area, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
	}

	HFONT CreateMenuFont(HWND hwnd)
	{
		NONCLIENTMETRICSW metrics{};
		metrics.cbSize = sizeof(metrics);
		SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, GetDpiForWindow(hwnd));
		return CreateFontIndirectW(&metrics.lfMenuFont);
	}

	struct PopupItem
	{
		std::wstring label;
		std::wstring shortcut;
		bool separator;
	};

	int Scale(HWND hwnd, int value)
	{
		return MulDiv(value, GetDpiForWindow(hwnd), USER_DEFAULT_SCREEN_DPI);
	}

	void MeasurePopupItem(HWND owner, MEASUREITEMSTRUCT& measure)
	{
		const auto& item = *reinterpret_cast<const PopupItem*>(measure.itemData);
		if (item.separator)
		{
			measure.itemWidth = 0;
			measure.itemHeight = Scale(owner, 7);
			return;
		}

		HDC dc = GetDC(owner);
		HFONT font = CreateMenuFont(owner);
		HGDIOBJ oldFont = SelectObject(dc, font);
		RECT label{}, shortcut{};
		DrawTextW(dc, item.label.c_str(), -1, &label, DT_SINGLELINE | DT_CALCRECT);
		if (!item.shortcut.empty())
			DrawTextW(dc, item.shortcut.c_str(), -1, &shortcut, DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT);
		SelectObject(dc, oldFont);
		DeleteObject(font);
		ReleaseDC(owner, dc);

		const int gap = item.shortcut.empty() ? 0 : Scale(owner, 28);
		measure.itemWidth = label.right + gap + shortcut.right + 2 * Scale(owner, 14);
		measure.itemHeight = label.bottom + 2 * Scale(owner, 4);
	}

	void DrawPopupItem(HWND owner, const DRAWITEMSTRUCT& draw)
	{
		const auto& item = *reinterpret_cast<const PopupItem*>(draw.itemData);
		const bool disabled = (draw.itemState & (ODS_GRAYED | ODS_DISABLED)) != 0;
		const bool selected = (draw.itemState & ODS_SELECTED) != 0;

		COLORREF background = DarkTheme::EDITOR_COLOR;
		COLORREF textColor = disabled ? DarkTheme::DISABLED_TEXT_COLOR : DarkTheme::TEXT_COLOR;
		if (selected && !item.separator)
		{
			background = disabled ? DarkTheme::HIGHLIGHT_COLOR : DarkTheme::SELECTION_COLOR;
			if (!disabled)
				textColor = DarkTheme::SELECTION_TEXT_COLOR;
		}
		FillColor(draw.hDC, draw.rcItem, background);

		if (item.separator)
		{
			RECT line = draw.rcItem;
			line.top += (line.bottom - line.top) / 2;
			line.bottom = line.top + 1;
			FillColor(draw.hDC, line, DarkTheme::BORDER_COLOR);
			return;
		}

		HFONT font = CreateMenuFont(owner);
		HGDIOBJ oldFont = SelectObject(draw.hDC, font);
		const int oldMode = SetBkMode(draw.hDC, TRANSPARENT);
		const COLORREF oldColor = SetTextColor(draw.hDC, textColor);

		RECT area = draw.rcItem;
		InflateRect(&area, -Scale(owner, 14), 0);
		DrawTextW(draw.hDC, item.label.c_str(), -1, &area,
			DT_LEFT | DT_VCENTER | DT_SINGLELINE | ((draw.itemState & ODS_NOACCEL) ? DT_HIDEPREFIX : 0));
		DrawTextW(draw.hDC, item.shortcut.c_str(), -1, &area, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

		SetTextColor(draw.hDC, oldColor);
		SetBkMode(draw.hDC, oldMode);
		SelectObject(draw.hDC, oldFont);
		DeleteObject(font);
	}

	void DrawMenuBar(HWND hwnd, HDC dc)
	{
		MENUBARINFO info{};
		info.cbSize = sizeof(info);
		RECT window;
		if (GetMenuBarInfo(hwnd, OBJID_MENU, 0, &info) && GetWindowRect(hwnd, &window))
		{
			RECT bar = info.rcBar;
			OffsetRect(&bar, -window.left, -window.top);
			FillColor(dc, bar, DarkTheme::WINDOW_COLOR);
		}
	}

	void DrawMenuBarItem(HWND hwnd, const UAHDRAWMENUITEM& item)
	{
		wchar_t text[64]{};
		MENUITEMINFOW info{};
		info.cbSize = sizeof(info);
		info.fMask = MIIM_STRING;
		info.dwTypeData = text;
		info.cch = ARRAYSIZE(text);
		GetMenuItemInfoW(item.menu.menu, item.item.position, TRUE, &info);

		const UINT state = item.draw.itemState;
		const bool highlighted = (state & (ODS_HOTLIGHT | ODS_SELECTED)) != 0;
		RECT area = item.draw.rcItem;
		FillColor(item.menu.dc, area, highlighted ? DarkTheme::HIGHLIGHT_COLOR : DarkTheme::WINDOW_COLOR);

		HFONT font = CreateMenuFont(hwnd);
		HGDIOBJ oldFont = SelectObject(item.menu.dc, font);
		const int oldMode = SetBkMode(item.menu.dc, TRANSPARENT);
		const COLORREF oldColor = SetTextColor(item.menu.dc, DarkTheme::TEXT_COLOR);

		DrawTextW(item.menu.dc, text, -1, &area,
			DT_CENTER | DT_VCENTER | DT_SINGLELINE | ((state & ODS_NOACCEL) ? DT_HIDEPREFIX : 0));

		SetTextColor(item.menu.dc, oldColor);
		SetBkMode(item.menu.dc, oldMode);
		SelectObject(item.menu.dc, oldFont);
		DeleteObject(font);
	}
}

void DarkTheme::EnableForApp()
{
	// SetPreferredAppMode is only exported by ordinal, starting with Windows 10 1903.
	if (WindowsBuild() < 18362)
		return;

	using SetPreferredAppModeFn = int(WINAPI*)(int);
	constexpr int FORCE_DARK = 2;
	const HMODULE uxtheme = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (!uxtheme)
		return;
	if (const auto setAppMode = reinterpret_cast<SetPreferredAppModeFn>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(135))))
		setAppMode(FORCE_DARK);
}

void DarkTheme::ApplyToWindow(HWND hwnd)
{
	const BOOL enabled = TRUE;
	DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &enabled, sizeof(enabled));
}

void DarkTheme::ApplyToControl(HWND hwnd)
{
	SetWindowTheme(hwnd, L"DarkMode_Explorer", nullptr);
}

HBRUSH DarkTheme::WindowBrush()
{
	static const HBRUSH brush = CreateSolidBrush(WINDOW_COLOR);
	return brush;
}

HBRUSH DarkTheme::OnControlColor(HDC dc)
{
	SetTextColor(dc, TEXT_COLOR);
	SetBkColor(dc, WINDOW_COLOR);
	return WindowBrush();
}

void DarkTheme::DrawEditorFrame(HDC dc, const RECT& frame)
{
	FillColor(dc, frame, BORDER_COLOR);
	RECT inside = frame;
	InflateRect(&inside, -1, -1);
	FillColor(dc, inside, EDITOR_COLOR);
}

UINT DarkTheme::ShowPopupMenu(HMENU menu, POINT screenPoint, HWND owner)
{
	// Windows' own dark menus have a fixed, barely visible selection color, so the items are owner-drawn.
	const int count = GetMenuItemCount(menu);
	std::vector<PopupItem> items(count > 0 ? count : 0);
	for (int i = 0; i < count; ++i)
	{
		wchar_t text[256]{};
		MENUITEMINFOW info{};
		info.cbSize = sizeof(info);
		info.fMask = MIIM_FTYPE | MIIM_STRING;
		info.dwTypeData = text;
		info.cch = ARRAYSIZE(text);
		GetMenuItemInfoW(menu, i, TRUE, &info);

		PopupItem& item = items[i];
		item.label = text;
		item.separator = (info.fType & MFT_SEPARATOR) != 0;
		if (const size_t tab = item.label.find(L'\t'); tab != std::wstring::npos)
		{
			item.shortcut = item.label.substr(tab + 1);
			item.label.resize(tab);
		}

		// The item keeps its text, which Windows still uses for keyboard access.
		info.fMask = MIIM_FTYPE | MIIM_DATA;
		info.fType |= MFT_OWNERDRAW;
		info.dwItemData = reinterpret_cast<ULONG_PTR>(&item);
		SetMenuItemInfoW(menu, i, TRUE, &info);
	}

	static const HBRUSH background = CreateSolidBrush(EDITOR_COLOR);
	MENUINFO menuInfo{};
	menuInfo.cbSize = sizeof(menuInfo);
	menuInfo.fMask = MIM_BACKGROUND | MIM_STYLE;
	menuInfo.dwStyle = MNS_NOCHECK;
	menuInfo.hbrBack = background;
	SetMenuInfo(menu, &menuInfo);

	return static_cast<UINT>(TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
		screenPoint.x, screenPoint.y, 0, owner, nullptr));
}

bool DarkTheme::HandlePopupMenuMessage(HWND owner, UINT message, LPARAM lParam)
{
	if (message == WM_MEASUREITEM)
	{
		auto& measure = *reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
		if (measure.CtlType == ODT_MENU && measure.itemData)
		{
			MeasurePopupItem(owner, measure);
			return true;
		}
	}
	else if (message == WM_DRAWITEM)
	{
		const auto& draw = *reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
		if (draw.CtlType == ODT_MENU && draw.itemData)
		{
			DrawPopupItem(owner, draw);
			return true;
		}
	}
	return false;
}

bool DarkTheme::HandleMenuBarMessage(HWND hwnd, UINT message, LPARAM lParam)
{
	switch (message)
	{
	case WM_UAHDRAWMENU:
		DrawMenuBar(hwnd, reinterpret_cast<const UAHMENU*>(lParam)->dc);
		return true;
	case WM_UAHDRAWMENUITEM:
		DrawMenuBarItem(hwnd, *reinterpret_cast<const UAHDRAWMENUITEM*>(lParam));
		return true;
	}
	return false;
}

void DarkTheme::CoverMenuBarLine(HWND hwnd)
{
	if (IsIconic(hwnd))
		return;

	RECT window, line;
	GetWindowRect(hwnd, &window);
	GetClientRect(hwnd, &line);
	MapWindowPoints(hwnd, nullptr, reinterpret_cast<POINT*>(&line), 2);
	OffsetRect(&line, -window.left, -window.top);
	line.bottom = line.top;
	--line.top;

	HDC dc = GetWindowDC(hwnd);
	FillColor(dc, line, WINDOW_COLOR);
	ReleaseDC(hwnd, dc);
}
