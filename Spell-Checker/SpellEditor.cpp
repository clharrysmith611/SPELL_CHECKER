#include "SpellEditor.h"
#include "DarkTheme.h"

#include <commctrl.h>
#include <richedit.h>
#include <richole.h>
#include <windowsx.h>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

using Microsoft::WRL::ComPtr;

namespace
{
	constexpr UINT_PTR CHECK_TIMER_ID = 0x5350;
	constexpr UINT CHECK_DELAY_MS = 350;
	constexpr LPARAM MAX_TEXT_LENGTH = 1'000'000;
	constexpr size_t MAX_SUGGESTIONS = 8;
	constexpr UINT UNICODE_CODEPAGE = 1200;

	enum MenuCommand : UINT
	{
		CMD_UNDO = 1,
		CMD_CUT,
		CMD_COPY,
		CMD_PASTE,
		CMD_SELECT_ALL,
		CMD_DELETE_WORD,
		CMD_ADD_TO_DICTIONARY,
		CMD_IGNORE,
		CMD_FIRST_SUGGESTION = 100
	};

	std::wstring EscapeMenuText(const std::wstring& text)
	{
		std::wstring result;
		for (wchar_t ch : text)
		{
			result += ch;
			if (ch == L'&')
				result += ch;
		}
		return result;
	}
}

bool SpellEditor::Create(HWND parent, int controlId, HINSTANCE instance)
{
	if (!LoadLibraryExW(L"msftedit.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
		return false;

	m_parent = parent;
	m_hwnd = CreateWindowExW(0, L"RICHEDIT50W", L"",
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
		0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(controlId)), instance, nullptr);
	if (!m_hwnd)
		return false;

	// Plain-text mode keeps pasted formatting out and copies clean text.
	SendMessageW(m_hwnd, EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTILEVELUNDO, 0);
	SendMessageW(m_hwnd, EM_EXLIMITTEXT, 0, MAX_TEXT_LENGTH);
	SendMessageW(m_hwnd, EM_SETEVENTMASK, 0, ENM_CHANGE);

	CHARFORMAT2W format{};
	format.cbSize = sizeof(format);
	format.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR;
	format.crTextColor = DarkTheme::TEXT_COLOR;
	format.yHeight = 12 * 20; // 12pt, in twips
	wcscpy_s(format.szFaceName, L"Segoe UI");
	SendMessageW(m_hwnd, EM_SETCHARFORMAT, SCF_ALL, reinterpret_cast<LPARAM>(&format));

	SendMessageW(m_hwnd, EM_SETBKGNDCOLOR, 0, DarkTheme::EDITOR_COLOR);
	DarkTheme::ApplyToControl(m_hwnd);

	ComPtr<IUnknown> ole;
	if (SendMessageW(m_hwnd, EM_GETOLEINTERFACE, 0, reinterpret_cast<LPARAM>(ole.GetAddressOf())))
		ole.As(&m_document);

	CreateChecker();
	return m_document && SetWindowSubclass(m_hwnd, SubclassProc, 0, reinterpret_cast<DWORD_PTR>(this));
}

void SpellEditor::CreateChecker()
{
	ComPtr<ISpellCheckerFactory> factory;
	if (FAILED(CoCreateInstance(__uuidof(SpellCheckerFactory), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
		return;

	wchar_t locale[LOCALE_NAME_MAX_LENGTH]{};
	GetUserDefaultLocaleName(locale, ARRAYSIZE(locale));

	for (const wchar_t* language : { static_cast<const wchar_t*>(locale), L"en-US" })
	{
		BOOL supported = FALSE;
		if (SUCCEEDED(factory->IsSupported(language, &supported)) && supported &&
			SUCCEEDED(factory->CreateSpellChecker(language, &m_checker)))
			return;
	}
}

std::wstring SpellEditor::GetText(DWORD flags) const
{
	GETTEXTLENGTHEX lengthRequest{};
	lengthRequest.flags = GTL_PRECISE | GTL_NUMCHARS | ((flags & GT_USECRLF) ? GTL_USECRLF : 0);
	lengthRequest.codepage = UNICODE_CODEPAGE;
	const LRESULT length = SendMessageW(m_hwnd, EM_GETTEXTLENGTHEX, reinterpret_cast<WPARAM>(&lengthRequest), 0);
	if (length <= 0)
		return {};

	std::wstring text(static_cast<size_t>(length) + 1, L'\0');
	GETTEXTEX request{};
	request.cb = static_cast<DWORD>(text.size() * sizeof(wchar_t));
	request.flags = flags;
	request.codepage = UNICODE_CODEPAGE;
	const LRESULT copied = SendMessageW(m_hwnd, EM_GETTEXTEX, reinterpret_cast<WPARAM>(&request), reinterpret_cast<LPARAM>(text.data()));
	text.resize(static_cast<size_t>(copied));
	return text;
}

void SpellEditor::OnTextChanged()
{
	std::wstring text = GetText(GT_DEFAULT);

	// Shift existing underlines around the edit so they stay on their words until the next check.
	const size_t shortest = (std::min)(text.size(), m_text.size());
	size_t prefix = 0;
	while (prefix < shortest && text[prefix] == m_text[prefix])
		++prefix;
	size_t suffix = 0;
	while (suffix < shortest - prefix && text[text.size() - 1 - suffix] == m_text[m_text.size() - 1 - suffix])
		++suffix;

	const long editStart = static_cast<long>(prefix);
	const long oldEditEnd = static_cast<long>(m_text.size() - suffix);
	const long delta = static_cast<long>(text.size()) - static_cast<long>(m_text.size());

	std::erase_if(m_errors, [&](const SpellingError& error) { return error.end > editStart && error.start < oldEditEnd; });
	for (SpellingError& error : m_errors)
	{
		if (error.start >= oldEditEnd)
		{
			error.start += delta;
			error.end += delta;
		}
	}

	m_text = std::move(text);
	InvalidateRect(m_hwnd, nullptr, FALSE);
	SetTimer(m_hwnd, CHECK_TIMER_ID, CHECK_DELAY_MS, nullptr);
}

void SpellEditor::CheckNow()
{
	KillTimer(m_hwnd, CHECK_TIMER_ID);
	m_errors.clear();

	ComPtr<IEnumSpellingError> errors;
	if (m_checker && !m_text.empty() && SUCCEEDED(m_checker->Check(m_text.c_str(), &errors)))
	{
		ComPtr<ISpellingError> item;
		while (errors->Next(item.ReleaseAndGetAddressOf()) == S_OK)
		{
			ULONG start = 0, length = 0;
			SpellingError error{};
			if (FAILED(item->get_StartIndex(&start)) || FAILED(item->get_Length(&length)) ||
				FAILED(item->get_CorrectiveAction(&error.action)))
				continue;

			error.start = static_cast<long>(start);
			error.end = static_cast<long>(start + length);
			if (error.action == CORRECTIVE_ACTION_REPLACE)
			{
				LPWSTR replacement = nullptr;
				if (SUCCEEDED(item->get_Replacement(&replacement)) && replacement)
				{
					error.replacement = replacement;
					CoTaskMemFree(replacement);
				}
			}
			m_errors.push_back(std::move(error));
		}
	}

	InvalidateRect(m_hwnd, nullptr, FALSE);
	PostMessageW(m_parent, WM_SPELLING_UPDATED, 0, 0);
}

std::vector<std::wstring> SpellEditor::GetSuggestions(const SpellingError& error, const std::wstring& word) const
{
	std::vector<std::wstring> suggestions;
	if (!error.replacement.empty())
		suggestions.push_back(error.replacement);

	ComPtr<IEnumString> items;
	if (m_checker && SUCCEEDED(m_checker->Suggest(word.c_str(), &items)) && items)
	{
		LPOLESTR item = nullptr;
		while (suggestions.size() < MAX_SUGGESTIONS && items->Next(1, &item, nullptr) == S_OK)
		{
			if (word != item && std::find(suggestions.begin(), suggestions.end(), item) == suggestions.end())
				suggestions.emplace_back(item);
			CoTaskMemFree(item);
		}
	}
	return suggestions;
}

POINTL SpellEditor::CharPosition(long index) const
{
	POINTL point{};
	SendMessageW(m_hwnd, EM_POSFROMCHAR, reinterpret_cast<WPARAM>(&point), index);
	return point;
}

void SpellEditor::PaintUnderlines() const
{
	if (m_errors.empty())
		return;

	RECT area{};
	SendMessageW(m_hwnd, EM_GETRECT, 0, reinterpret_cast<LPARAM>(&area));
	POINTL topLeft{ area.left, area.top };
	POINTL bottomRight{ area.right, area.bottom };
	const long firstVisible = static_cast<long>(SendMessageW(m_hwnd, EM_CHARFROMPOS, 0, reinterpret_cast<LPARAM>(&topLeft)));
	const long lastVisible = static_cast<long>(SendMessageW(m_hwnd, EM_CHARFROMPOS, 0, reinterpret_cast<LPARAM>(&bottomRight)));

	const UINT dpi = GetDpiForWindow(m_hwnd);
	const int step = (std::max)(2, MulDiv(2, dpi, 96));
	const int penWidth = (std::max)(1, MulDiv(1, dpi, 96));

	HideCaret(m_hwnd);
	HDC dc = GetDC(m_hwnd);
	IntersectClipRect(dc, area.left, area.top, area.right, area.bottom);
	HPEN pen = CreatePen(PS_SOLID, penWidth, DarkTheme::MISSPELLING_COLOR);
	HGDIOBJ oldPen = SelectObject(dc, pen);

	for (const SpellingError& error : m_errors)
	{
		if (error.end < firstVisible)
			continue;
		if (error.start > lastVisible)
			break;

		// A long word can wrap, so draw one segment per visual line.
		for (long segment = error.start; segment < error.end;)
		{
			const POINTL left = CharPosition(segment);
			long next = segment + 1;
			while (next < error.end && CharPosition(next).y == left.y)
				++next;
			const POINTL right = CharPosition(next);
			const int endX = right.y == left.y ? right.x : area.right;

			ComPtr<ITextRange> range;
			POINT baseline{};
			if (SUCCEEDED(m_document->Range(segment, next, &range)) &&
				range->GetPoint(tomStart | TA_BASELINE | TA_LEFT, &baseline.x, &baseline.y) == S_OK)
			{
				ScreenToClient(m_hwnd, &baseline);
				const int top = baseline.y + step;
				std::vector<POINT> wave;
				bool low = false;
				for (int x = left.x; x <= endX; x += step, low = !low)
					wave.push_back({ x, low ? top + step : top });
				if (wave.size() > 1)
					Polyline(dc, wave.data(), static_cast<int>(wave.size()));
			}
			segment = next;
		}
	}

	SelectObject(dc, oldPen);
	DeleteObject(pen);
	ReleaseDC(m_hwnd, dc);
	ShowCaret(m_hwnd);
}

void SpellEditor::ReplaceRange(long start, long end, const std::wstring& replacement)
{
	CHARRANGE range{ start, end };
	SendMessageW(m_hwnd, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range));
	SendMessageW(m_hwnd, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(replacement.c_str()));
}

void SpellEditor::ShowContextMenu(POINT screenPoint)
{
	CheckNow();

	CHARRANGE selection{};
	SendMessageW(m_hwnd, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&selection));

	long index = selection.cpMin;
	if (screenPoint.x == -1 && screenPoint.y == -1) // Opened from the keyboard
	{
		const POINTL caret = CharPosition(index);
		screenPoint = { caret.x, caret.y + MulDiv(24, GetDpiForWindow(m_hwnd), 96) };
		ClientToScreen(m_hwnd, &screenPoint);
	}
	else
	{
		POINT client = screenPoint;
		ScreenToClient(m_hwnd, &client);
		POINTL point{ client.x, client.y };
		index = static_cast<long>(SendMessageW(m_hwnd, EM_CHARFROMPOS, 0, reinterpret_cast<LPARAM>(&point)));
	}

	const auto found = std::find_if(m_errors.begin(), m_errors.end(),
		[index](const SpellingError& error) { return index >= error.start && index <= error.end; });
	const bool onError = found != m_errors.end();

	// Copied because the menu's message loop can trigger a recheck that replaces m_errors.
	const SpellingError error = onError ? *found : SpellingError{};
	const std::wstring word = onError ? m_text.substr(error.start, error.end - error.start) : std::wstring{};
	std::vector<std::wstring> suggestions;

	HMENU menu = CreatePopupMenu();
	if (onError)
	{
		if (error.action == CORRECTIVE_ACTION_DELETE)
		{
			AppendMenuW(menu, MF_STRING, CMD_DELETE_WORD, L"&Delete repeated word");
		}
		else
		{
			suggestions = GetSuggestions(error, word);
			for (size_t i = 0; i < suggestions.size(); ++i)
				AppendMenuW(menu, MF_STRING, CMD_FIRST_SUGGESTION + i, EscapeMenuText(suggestions[i]).c_str());
			if (suggestions.empty())
				AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, L"(no suggestions)");
			AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
			AppendMenuW(menu, MF_STRING, CMD_ADD_TO_DICTIONARY, L"A&dd to dictionary");
			AppendMenuW(menu, MF_STRING, CMD_IGNORE, L"&Ignore until exit");
		}
		AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	}

	const UINT needsSelection = selection.cpMin == selection.cpMax ? MF_GRAYED : MF_ENABLED;
	const UINT needsUndo = SendMessageW(m_hwnd, EM_CANUNDO, 0, 0) ? MF_ENABLED : MF_GRAYED;
	const UINT needsClipboard = SendMessageW(m_hwnd, EM_CANPASTE, 0, 0) ? MF_ENABLED : MF_GRAYED;
	AppendMenuW(menu, MF_STRING | needsUndo, CMD_UNDO, L"&Undo\tCtrl+Z");
	AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(menu, MF_STRING | needsSelection, CMD_CUT, L"Cu&t\tCtrl+X");
	AppendMenuW(menu, MF_STRING | needsSelection, CMD_COPY, L"&Copy\tCtrl+C");
	AppendMenuW(menu, MF_STRING | needsClipboard, CMD_PASTE, L"&Paste\tCtrl+V");
	AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(menu, MF_STRING, CMD_SELECT_ALL, L"Select &all\tCtrl+A");

	const UINT command = DarkTheme::ShowPopupMenu(menu, screenPoint, m_hwnd);
	DestroyMenu(menu);

	switch (command)
	{
	case 0:
		break;
	case CMD_UNDO:
		SendMessageW(m_hwnd, EM_UNDO, 0, 0);
		break;
	case CMD_CUT:
		SendMessageW(m_hwnd, WM_CUT, 0, 0);
		break;
	case CMD_COPY:
		SendMessageW(m_hwnd, WM_COPY, 0, 0);
		break;
	case CMD_PASTE:
		SendMessageW(m_hwnd, WM_PASTE, 0, 0);
		break;
	case CMD_SELECT_ALL:
		SendMessageW(m_hwnd, EM_SETSEL, 0, -1);
		break;
	case CMD_DELETE_WORD:
		{
			// Remove the space before the repeated word too.
			const bool spaceBefore = error.start > 0 && m_text[error.start - 1] == L' ';
			ReplaceRange(error.start - (spaceBefore ? 1 : 0), error.end, L"");
		}
		break;
	case CMD_ADD_TO_DICTIONARY:
		m_checker->Add(word.c_str());
		CheckNow();
		break;
	case CMD_IGNORE:
		m_checker->Ignore(word.c_str());
		CheckNow();
		break;
	default:
		if (command >= CMD_FIRST_SUGGESTION && command - CMD_FIRST_SUGGESTION < suggestions.size())
			ReplaceRange(error.start, error.end, suggestions[command - CMD_FIRST_SUGGESTION]);
		break;
	}
}

bool SpellEditor::CopyAll() const
{
	const std::wstring text = GetText(GT_USECRLF);
	if (text.empty())
		return false;

	// Another application may briefly hold the clipboard open.
	bool opened = false;
	for (int attempt = 0; attempt < 5 && !(opened = OpenClipboard(m_parent)); ++attempt)
		Sleep(20);
	if (!opened)
		return false;

	bool copied = false;
	const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
	if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes))
	{
		if (void* destination = GlobalLock(memory))
		{
			memcpy(destination, text.c_str(), bytes);
			GlobalUnlock(memory);
			EmptyClipboard();
			copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
		}
		if (!copied)
			GlobalFree(memory);
	}
	CloseClipboard();
	return copied;
}

void SpellEditor::Clear()
{
	ReplaceRange(0, -1, L"");
}

LRESULT CALLBACK SpellEditor::SubclassProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
	auto* editor = reinterpret_cast<SpellEditor*>(data);
	switch (message)
	{
	case WM_PAINT:
		{
			const LRESULT result = DefSubclassProc(hwnd, message, wParam, lParam);
			editor->PaintUnderlines();
			return result;
		}
	case WM_TIMER:
		if (wParam == CHECK_TIMER_ID)
		{
			editor->CheckNow();
			return 0;
		}
		break;
	case WM_CONTEXTMENU:
		editor->ShowContextMenu({ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
		return 0;
	case WM_MEASUREITEM:
	case WM_DRAWITEM:
		if (DarkTheme::HandlePopupMenuMessage(hwnd, message, lParam))
			return TRUE;
		break;
	case WM_GETDLGCODE:
		// Stops keyboard navigation from selecting all the text when focus returns.
		return DefSubclassProc(hwnd, message, wParam, lParam) & ~DLGC_HASSETSEL;
	case WM_NCDESTROY:
		RemoveWindowSubclass(hwnd, SubclassProc, id);
		editor->m_document.Reset();
		editor->m_checker.Reset();
		break;
	}
	return DefSubclassProc(hwnd, message, wParam, lParam);
}
