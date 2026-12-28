// Spell-Checker.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Spell-Checker.h"
#include "DarkTheme.h"
#include "SpellEditor.h"

#include <ole2.h>
#include <richedit.h>
#include <shellapi.h>
#include <string>

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define MAX_LOADSTRING 100

constexpr UINT WM_TRAYICON = WM_APP + 2;
constexpr UINT WM_SHOW_EDITOR = WM_APP + 3;
constexpr UINT TRAY_ICON_ID = 1;
constexpr int HOTKEY_ID = 1;

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name
HWND hMainWnd;
HWND hStatus;
HFONT hUiFont;
SpellEditor editor;
UINT taskbarCreatedMessage;                     // broadcast when Explorer restarts

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);
    UNREFERENCED_PARAMETER(nCmdShow);

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_SPELLCHECKER, szWindowClass, MAX_LOADSTRING);

    // Only one copy runs at a time; launching again opens the existing window.
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\SpellChecker.SingleInstance");
    if (instanceMutex && GetLastError() == ERROR_ALREADY_EXISTS)
    {
        if (HWND existing = FindWindowW(szWindowClass, nullptr))
        {
            DWORD processId = 0;
            GetWindowThreadProcessId(existing, &processId);
            AllowSetForegroundWindow(processId);
            PostMessageW(existing, WM_SHOW_EDITOR, 0, 0);
        }
        CloseHandle(instanceMutex);
        return 0;
    }

    if (FAILED(OleInitialize(nullptr)))
    {
        return FALSE;
    }

    DarkTheme::EnableForApp();
    taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance))
    {
        MessageBoxW(nullptr, L"Spell-Checker could not create its window.", szTitle, MB_OK | MB_ICONERROR);
        OleUninitialize();
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_SPELLCHECKER));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(hMainWnd, hAccelTable, &msg) && !IsDialogMessage(hMainWnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    OleUninitialize();
    return (int) msg.wParam;
}

int Scale(HWND hWnd, int value)
{
    return MulDiv(value, GetDpiForWindow(hWnd), USER_DEFAULT_SCREEN_DPI);
}

void AddTrayIcon(HWND hWnd, bool showHint)
{
    NOTIFYICONDATAW icon{};
    icon.cbSize = sizeof(icon);
    icon.hWnd = hWnd;
    icon.uID = TRAY_ICON_ID;
    icon.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    icon.uCallbackMessage = WM_TRAYICON;
    icon.hIcon = LoadIcon(hInst, MAKEINTRESOURCE(IDI_SMALL));
    wcscpy_s(icon.szTip, L"Spell-Checker (Ctrl+Alt+Shift+S)");
    if (showHint)
    {
        icon.uFlags |= NIF_INFO;
        icon.dwInfoFlags = NIIF_INFO;
        wcscpy_s(icon.szInfoTitle, L"Spell-Checker is running");
        wcscpy_s(icon.szInfo, L"Press Ctrl+Alt+Shift+S to open it.");
    }
    Shell_NotifyIconW(NIM_ADD, &icon);
}

void RemoveTrayIcon(HWND hWnd)
{
    NOTIFYICONDATAW icon{};
    icon.cbSize = sizeof(icon);
    icon.hWnd = hWnd;
    icon.uID = TRAY_ICON_ID;
    Shell_NotifyIconW(NIM_DELETE, &icon);
}

void ShowTrayMenu(HWND hWnd)
{
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_SHOW, L"&Open\tCtrl+Alt+Shift+S");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_EXIT, L"E&xit");
    SetMenuDefaultItem(menu, IDM_SHOW, FALSE);

    POINT cursor;
    GetCursorPos(&cursor);
    SetForegroundWindow(hWnd); // Required for the menu to close when clicking elsewhere
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, hWnd, nullptr);
    DestroyMenu(menu);
}

void ShowEditor(HWND hWnd)
{
    ShowWindow(hWnd, SW_SHOW);
    if (IsIconic(hWnd))
    {
        ShowWindow(hWnd, SW_RESTORE);
    }
    SetForegroundWindow(GetLastActivePopup(hWnd));
    if (IsWindowEnabled(hWnd))
    {
        SetFocus(editor.Handle());
    }
}

void UpdateStatus()
{
    std::wstring status;
    const size_t count = editor.ErrorCount();
    if (!editor.SpellingAvailable())
    {
        status = L"No Windows spell checker is installed for your language.";
    }
    else if (count > 0)
    {
        status = std::to_wstring(count) + (count == 1 ? L" possible mistake" : L" possible mistakes") + L" - right-click to fix";
    }
    else if (GetWindowTextLengthW(editor.Handle()) > 0)
    {
        status = L"No mistakes found";
    }
    else
    {
        status = L"Type or paste text to check";
    }
    SetWindowTextW(hStatus, status.c_str());
}

void UpdateUiFont(HWND hWnd)
{
    NONCLIENTMETRICSW metrics{};
    metrics.cbSize = sizeof(metrics);
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, GetDpiForWindow(hWnd));
    HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
    for (HWND control : { hStatus, GetDlgItem(hWnd, IDM_COPY_ALL), GetDlgItem(hWnd, IDM_CLEAR), GetDlgItem(hWnd, IDM_HIDE) })
    {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    if (hUiFont)
    {
        DeleteObject(hUiFont);
    }
    hUiFont = font;
}

bool CreateControls(HWND hWnd)
{
    DarkTheme::ApplyToWindow(hWnd);
    if (!editor.Create(hWnd, IDC_EDITOR, hInst))
    {
        return false;
    }

    hStatus = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE | SS_ENDELLIPSIS,
        0, 0, 0, 0, hWnd, nullptr, hInst, nullptr);

    const struct { int id; LPCWSTR text; } buttons[] = {
        { IDM_COPY_ALL, L"&Copy All" }, { IDM_CLEAR, L"C&lear" }, { IDM_HIDE, L"Hi&de" } };
    for (const auto& button : buttons)
    {
        HWND control = CreateWindowW(L"BUTTON", button.text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0, 0, 0, 0, hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(button.id)), hInst, nullptr);
        DarkTheme::ApplyToControl(control);
    }

    UpdateUiFont(hWnd);
    UpdateStatus();
    return true;
}

// The bordered area around the editor, in client coordinates.
RECT EditorFrame(HWND hWnd)
{
    RECT frame;
    GetClientRect(hWnd, &frame);
    const int margin = Scale(hWnd, 10);
    InflateRect(&frame, -margin, -margin);
    frame.bottom -= Scale(hWnd, 28) + margin;
    return frame;
}

void LayoutControls(HWND hWnd)
{
    RECT client;
    GetClientRect(hWnd, &client);
    const int margin = Scale(hWnd, 10);
    const int gap = Scale(hWnd, 6);
    const int buttonWidth = Scale(hWnd, 84);
    const int buttonHeight = Scale(hWnd, 28);
    const int buttonTop = client.bottom - margin - buttonHeight;

    // Pad the text on the left and top, but keep the scroll bar against the border.
    const RECT frame = EditorFrame(hWnd);
    MoveWindow(editor.Handle(), frame.left + gap, frame.top + gap,
        frame.right - frame.left - gap - 1, frame.bottom - frame.top - gap - 1, TRUE);

    int x = client.right - margin;
    for (int id : { IDM_HIDE, IDM_CLEAR, IDM_COPY_ALL })
    {
        x -= buttonWidth;
        MoveWindow(GetDlgItem(hWnd, id), x, buttonTop, buttonWidth, buttonHeight, TRUE);
        x -= gap;
    }
    MoveWindow(hStatus, margin, buttonTop, x - margin, buttonHeight, TRUE);
}

//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_SPELLCHECKER));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = DarkTheme::WindowBrush();
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_SPELLCHECKER);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        The main window is created hidden. It stays in the notification area
//        until the hot key is pressed or the tray icon is clicked.
//
BOOL InitInstance(HINSTANCE hInstance)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   hMainWnd = hWnd;
   SetWindowPos(hWnd, nullptr, 0, 0, Scale(hWnd, 640), Scale(hWnd, 420), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

   const bool hotKeyRegistered = RegisterHotKey(hWnd, HOTKEY_ID, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'S');
   AddTrayIcon(hWnd, hotKeyRegistered);
   if (!hotKeyRegistered)
   {
      MessageBoxW(nullptr, L"Ctrl+Alt+Shift+S is already used by another program.\n\n"
         L"You can still open Spell-Checker from its icon in the notification area.", szTitle, MB_OK | MB_ICONWARNING);
   }

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu, buttons and editor changes
//  WM_HOTKEY   - open the editor
//  WM_PAINT    - draw the border around the editor
//  WM_CLOSE - hide to the notification area instead of exiting
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == taskbarCreatedMessage && taskbarCreatedMessage != 0)
    {
        AddTrayIcon(hWnd, false);
        return 0;
    }

    if (DarkTheme::HandleMenuBarMessage(hWnd, message, lParam))
    {
        return 0;
    }

    switch (message)
    {
    case WM_CREATE:
        return CreateControls(hWnd) ? 0 : -1;
    case WM_NCPAINT:
    case WM_NCACTIVATE:
        {
            const LRESULT result = DefWindowProc(hWnd, message, wParam, lParam);
            DarkTheme::CoverMenuBarLine(hWnd);
            return result;
        }
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hWnd, &ps);
            DarkTheme::DrawEditorFrame(dc, EditorFrame(hWnd));
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<LRESULT>(DarkTheme::OnControlColor(reinterpret_cast<HDC>(wParam)));
    case WM_HOTKEY:
    case WM_SHOW_EDITOR:
        ShowEditor(hWnd);
        break;
    case WM_TRAYICON:
        if (lParam == WM_LBUTTONUP)
        {
            ShowEditor(hWnd);
        }
        else if (lParam == WM_RBUTTONUP)
        {
            ShowTrayMenu(hWnd);
        }
        break;
    case WM_SPELLING_UPDATED:
        UpdateStatus();
        break;
    case WM_SETFOCUS:
        SetFocus(editor.Handle());
        break;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
        {
            ShowWindow(hWnd, SW_HIDE);
        }
        else
        {
            LayoutControls(hWnd);
        }
        break;
    case WM_GETMINMAXINFO:
        {
            auto* limits = reinterpret_cast<MINMAXINFO*>(lParam);
            limits->ptMinTrackSize = { Scale(hWnd, 420), Scale(hWnd, 240) };
        }
        break;
    case WM_DPICHANGED:
        {
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            UpdateUiFont(hWnd);
            SetWindowPos(hWnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        break;
    case WM_CLOSE:
        ShowWindow(hWnd, SW_HIDE);
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDC_EDITOR:
                if (HIWORD(wParam) == EN_CHANGE)
                {
                    editor.OnTextChanged();
                }
                break;
            case IDM_SHOW:
                ShowEditor(hWnd);
                break;
            case IDM_HIDE:
                ShowWindow(hWnd, SW_HIDE);
                break;
            case IDM_COPY_ALL:
                SetWindowTextW(hStatus, editor.CopyAll() ? L"Copied to the clipboard" : L"Nothing was copied");
                SetFocus(editor.Handle());
                break;
            case IDM_CLEAR:
                editor.Clear();
                SetFocus(editor.Handle());
                break;
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_DESTROY:
        UnregisterHotKey(hWnd, HOTKEY_ID);
        RemoveTrayIcon(hWnd);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        DarkTheme::ApplyToWindow(hDlg);
        DarkTheme::ApplyToControl(GetDlgItem(hDlg, IDOK));
        return (INT_PTR)TRUE;

    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<INT_PTR>(DarkTheme::OnControlColor(reinterpret_cast<HDC>(wParam)));

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
