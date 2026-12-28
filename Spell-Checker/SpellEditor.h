#pragma once

#include "framework.h"
#include <spellcheck.h>
#include <tom.h>
#include <wrl/client.h>
#include <string>
#include <vector>

// Posted to the parent window whenever the list of misspellings is refreshed.
constexpr UINT WM_SPELLING_UPDATED = WM_APP + 1;

// A plain-text edit control that underlines misspelled words and offers
// corrections on right-click, using the spell checker built into Windows.
class SpellEditor
{
public:
	bool Create(HWND parent, int controlId, HINSTANCE instance);

	HWND Handle() const { return m_hwnd; }
	bool SpellingAvailable() const { return m_checker != nullptr; }
	size_t ErrorCount() const { return m_errors.size(); }

	// The parent must call this when it receives EN_CHANGE from the control.
	void OnTextChanged();

	bool CopyAll() const;
	void Clear();

private:
	struct SpellingError
	{
		long start;
		long end;
		CORRECTIVE_ACTION action;
		std::wstring replacement;
	};

	static LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

	void CreateChecker();
	void CheckNow();
	std::wstring GetText(DWORD flags) const;
	std::vector<std::wstring> GetSuggestions(const SpellingError& error, const std::wstring& word) const;
	POINTL CharPosition(long index) const;
	void PaintUnderlines() const;
	void ShowContextMenu(POINT screenPoint);
	void ReplaceRange(long start, long end, const std::wstring& replacement);

	HWND m_hwnd = nullptr;
	HWND m_parent = nullptr;
	Microsoft::WRL::ComPtr<ISpellChecker> m_checker;
	Microsoft::WRL::ComPtr<ITextDocument> m_document;
	std::wstring m_text;
	std::vector<SpellingError> m_errors;
};
