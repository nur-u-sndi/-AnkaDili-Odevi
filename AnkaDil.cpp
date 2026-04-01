#include <windows.h>
#include <commdlg.h>
#include <string>
#include <sstream>
#include <fstream>
#include "Lexer.h"
#include "Parser.h"
#include "Interpreter.h"

#pragma comment(lib, "Comdlg32.lib")

#define ID_EDITOR 101
#define ID_OUTPUT 102
#define ID_RUN 103
#define ID_CLEAR 104
#define ID_SAVE 105
#define ID_OPEN 106
#define ID_SAMPLE 107

HWND hEditor = NULL;
HWND hOutput = NULL;
HWND hRunBtn = NULL;
HWND hClearBtn = NULL;
HWND hSaveBtn = NULL;
HWND hOpenBtn = NULL;
HWND hSampleBtn = NULL;
HFONT hFont = NULL;

std::string wideToUtf8(const std::wstring& wstr)
{
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    std::string result(size - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], size, NULL, NULL);
    return result;
}

std::wstring utf8ToWide(const std::string& str)
{
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    std::wstring result(size - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], size);
    return result;
}

std::wstring getEditText(HWND hwnd)
{
    int len = GetWindowTextLengthW(hwnd);
    std::wstring text(len, L'\0');
    if (len > 0)
        GetWindowTextW(hwnd, &text[0], len + 1);
    return text;
}

void setOutputText(const std::wstring& text)
{
    SetWindowTextW(hOutput, text.c_str());
}

std::wstring openTextFile(const std::wstring& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return L"";

    std::stringstream ss;
    ss << file.rdbuf();
    return utf8ToWide(ss.str());
}

bool saveTextFile(const std::wstring& path, const std::wstring& content)
{
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;

    std::string utf8 = wideToUtf8(content);
    file.write(utf8.c_str(), utf8.size());
    return true;
}

std::wstring chooseOpenFile(HWND hwnd)
{
    wchar_t fileName[MAX_PATH] = L"";

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"AnkaDil Files (*.anka)\0*.anka\0Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn))
        return fileName;

    return L"";
}

std::wstring chooseSaveFile(HWND hwnd)
{
    wchar_t fileName[MAX_PATH] = L"";

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"AnkaDil Files (*.anka)\0*.anka\0Text Files (*.txt)\0*.txt\0";
    ofn.lpstrDefExt = L"anka";
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameW(&ofn))
        return fileName;

    return L"";
}

std::wstring runCode(const std::wstring& code)
{
    try
    {
        std::string utf8 = wideToUtf8(code);

        Lexer lexer(utf8);
        std::vector<Token> tokens = lexer.tokenize();

        Parser parser(tokens);
        std::vector<std::shared_ptr<Stmt>> statements = parser.parse();

        Interpreter interpreter;
        interpreter.interpret(statements);

        std::string output = interpreter.getOutput();
        if (output.empty())
            output = "Program calisti. Cikti yok.";

        return utf8ToWide(output);
    }
    catch (const std::exception& ex)
    {
        return utf8ToWide(ex.what());
    }
}

void loadSampleCode()
{
    std::wstring code =
        L"metin isim = \"Ayse\";\r\n"
        L"yazdir(\"Merhaba \" + isim);\r\n"
        L"\r\n"
        L"sayi i = 3;\r\n"
        L"\r\n"
        L"iken (i > 0) {\r\n"
        L"    yazdir(i);\r\n"
        L"    i = i - 1;\r\n"
        L"}\r\n"
        L"\r\n"
        L"mantiksal durum = dogru;\r\n"
        L"\r\n"
        L"eger (durum == dogru) {\r\n"
        L"    yazdir(\"Dongu bitti.\");\r\n"
        L"} degilse {\r\n"
        L"    yazdir(\"Durum yanlis.\");\r\n"
        L"}\r\n";

    SetWindowTextW(hEditor, code.c_str());
    SetWindowTextW(hOutput, L"Ornek kod yuklendi.");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        hFont = CreateFontW(
            20, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            FF_MODERN, L"Consolas"
        );

        hOpenBtn = CreateWindowW(L"BUTTON", L"Ac", WS_VISIBLE | WS_CHILD, 20, 20, 90, 35, hwnd, (HMENU)ID_OPEN, NULL, NULL);
        hSaveBtn = CreateWindowW(L"BUTTON", L"Kaydet", WS_VISIBLE | WS_CHILD, 120, 20, 90, 35, hwnd, (HMENU)ID_SAVE, NULL, NULL);
        hRunBtn = CreateWindowW(L"BUTTON", L"Calistir", WS_VISIBLE | WS_CHILD, 220, 20, 100, 35, hwnd, (HMENU)ID_RUN, NULL, NULL);
        hClearBtn = CreateWindowW(L"BUTTON", L"Temizle", WS_VISIBLE | WS_CHILD, 330, 20, 100, 35, hwnd, (HMENU)ID_CLEAR, NULL, NULL);
        hSampleBtn = CreateWindowW(L"BUTTON", L"Ornek", WS_VISIBLE | WS_CHILD, 440, 20, 100, 35, hwnd, (HMENU)ID_SAMPLE, NULL, NULL);

        hEditor = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_VISIBLE | WS_CHILD | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
            20, 70, 840, 280, hwnd, (HMENU)ID_EDITOR, NULL, NULL);

        hOutput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_VISIBLE | WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            20, 370, 840, 180, hwnd, (HMENU)ID_OUTPUT, NULL, NULL);

        SendMessageW(hOpenBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hSaveBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hRunBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hClearBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hSampleBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hEditor, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hOutput, WM_SETFONT, (WPARAM)hFont, TRUE);

        loadSampleCode();
        return 0;
    }

    case WM_SIZE:
    {
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);

        MoveWindow(hOpenBtn, 20, 20, 90, 35, TRUE);
        MoveWindow(hSaveBtn, 120, 20, 90, 35, TRUE);
        MoveWindow(hRunBtn, 220, 20, 100, 35, TRUE);
        MoveWindow(hClearBtn, 330, 20, 100, 35, TRUE);
        MoveWindow(hSampleBtn, 440, 20, 100, 35, TRUE);

        int editorHeight = (height - 140) / 2;
        int outputY = 90 + editorHeight;

        MoveWindow(hEditor, 20, 70, width - 40, editorHeight, TRUE);
        MoveWindow(hOutput, 20, outputY, width - 40, height - outputY - 25, TRUE);
        return 0;
    }

    case WM_COMMAND:
    {
        switch (LOWORD(wParam))
        {
        case ID_RUN:
            setOutputText(runCode(getEditText(hEditor)));
            return 0;
        case ID_CLEAR:
            SetWindowTextW(hEditor, L"");
            SetWindowTextW(hOutput, L"");
            return 0;
        case ID_OPEN:
        {
            std::wstring path = chooseOpenFile(hwnd);
            if (!path.empty())
            {
                SetWindowTextW(hEditor, openTextFile(path).c_str());
                SetWindowTextW(hOutput, L"Dosya acildi.");
            }
            return 0;
        }
        case ID_SAVE:
        {
            std::wstring path = chooseSaveFile(hwnd);
            if (!path.empty())
            {
                if (saveTextFile(path, getEditText(hEditor)))
                    SetWindowTextW(hOutput, L"Dosya kaydedildi.");
                else
                    SetWindowTextW(hOutput, L"Dosya kaydedilemedi.");
            }
            return 0;
        }
        case ID_SAMPLE:
            loadSampleCode();
            return 0;
        }
        break;
    }

    case WM_DESTROY:
        if (hFont) DeleteObject(hFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"AnkaDilWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"AnkaDil",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 960, 650,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}