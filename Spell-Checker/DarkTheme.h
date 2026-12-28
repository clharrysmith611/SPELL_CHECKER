#pragma once

#include "framework.h"

namespace DarkTheme
{
	constexpr COLORREF WINDOW_COLOR = RGB(32, 32, 32);
	constexpr COLORREF EDITOR_COLOR = RGB(43, 43, 43);
	constexpr COLORREF BORDER_COLOR = RGB(85, 85, 85);
	constexpr COLORREF HIGHLIGHT_COLOR = RGB(65, 65, 65);
	constexpr COLORREF SELECTION_COLOR = RGB(0, 120, 215);
	constexpr COLORREF SELECTION_TEXT_COLOR = RGB(255, 255, 255);
	constexpr COLORREF TEXT_COLOR = RGB(240, 240, 240);
	constexpr COLORREF DISABLED_TEXT_COLOR = RGB(130, 130, 130);
	constexpr COLORREF MISSPELLING_COLOR = RGB(255, 100, 100);

	// Makes popup menus dark. Call once, before creating any windows.
	void EnableForApp();

	// Makes the title bar of a top-level window dark.
	void ApplyToWindow(HWND hwnd);

	// Makes a button or scroll bar dark.
	void ApplyToControl(HWND hwnd);

	HBRUSH WindowBrush();

	// Sets the colors for a WM_CTLCOLOR* message and returns the background brush.
	HBRUSH OnControlColor(HDC dc);

	void DrawEditorFrame(HDC dc, const RECT& frame);

	// Shows a popup menu with a bright selection color and returns the chosen command, or 0.
	// The owner must pass its messages to HandlePopupMenuMessage while the menu is open.
	UINT ShowPopupMenu(HMENU menu, POINT screenPoint, HWND owner);

	// Measures and draws the items of ShowPopupMenu. Returns true if the message was handled.
	bool HandlePopupMenuMessage(HWND owner, UINT message, LPARAM lParam);

	// Draws the menu bar. Returns true if the message was handled.
	bool HandleMenuBarMessage(HWND hwnd, UINT message, LPARAM lParam);

	// Covers the light line Windows draws below the menu bar. Call after the
	// default handling of WM_NCPAINT and WM_NCACTIVATE.
	void CoverMenuBarLine(HWND hwnd);
}
