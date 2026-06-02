#include "MainWindow.h"
#include "Logger.h"
#include "WordCaseTable.h"
#include <commdlg.h>
#include <sstream>
#include <fstream>
#include <cstring>

static std::string WStrToUtf8(const std::wstring& wstr)
{
    if (wstr.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string result(static_cast<size_t>(len) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], len, nullptr, nullptr);
    return result;
}

static std::wstring Utf8ToWStr(const std::string& str)
{
    if (str.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    if (len <= 0) return {};
    std::wstring result(static_cast<size_t>(len) - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], len);
    return result;
}

CMainWindow::CMainWindow()
    : m_hWnd(nullptr), m_hEditInput(nullptr), m_hEditTable(nullptr),
    m_hEditOutput(nullptr), m_hEditResults(nullptr), m_hStaticStatus(nullptr),
    m_hInstance(nullptr), m_hFont(nullptr)
{
}

CMainWindow::~CMainWindow()
{
    if (m_hFont)
        DeleteObject(m_hFont);
}

bool CMainWindow::RegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = CMainWindow::WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"Task4MainWindowClass";

    if (!RegisterClassEx(&wc))
    {
        CLogger::GetInstance().Error(L"Failed to register window class");
        return false;
    }
    return true;
}

bool CMainWindow::Create(HINSTANCE hInstance, int nCmdShow)
{
    m_hInstance = hInstance;

    if (!RegisterClass(hInstance))
        return false;

    m_hWnd = CreateWindowEx(
        0,
        L"Task4MainWindowClass",
        L"Task 4 - Таблица падежей",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT,
        650, 520,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    if (!m_hWnd)
    {
        CLogger::GetInstance().Error(L"Failed to create main window");
        return false;
    }

    CreateControls(m_hWnd);
    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);

    CLogger::GetInstance().Info(L"Application window created successfully");
    return true;
}

void CMainWindow::CreateControls(HWND hWnd)
{
    const int labelX = 10;
    const int labelW = 105;
    const int editX = 120;
    const int editW = 400;
    const int btnW = 90;
    const int btnX = editX + editW + 5;
    const int rowH = 26;

    auto createLabel = [&](const wchar_t* text, int y) {
        CreateWindow(L"STATIC", text,
            WS_VISIBLE | WS_CHILD | SS_RIGHT,
            labelX, y + 4, labelW, rowH,
            hWnd, nullptr, m_hInstance, nullptr);
    };

    auto createEdit = [&](int id, int y) -> HWND {
        return CreateWindow(L"EDIT", L"",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
            editX, y, editW, rowH,
            hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), m_hInstance, nullptr);
    };

    auto createButton = [&](int id, const wchar_t* text, int y) {
        CreateWindow(L"BUTTON", text,
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            btnX, y, btnW, rowH,
            hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), m_hInstance, nullptr);
    };

    int y = 15;
    createLabel(L"Входной файл:", y);
    m_hEditInput = createEdit(IDC_EDIT_INPUT, y);
    createButton(IDC_BTN_INPUT, L"Обзор...", y);

    y += 32;
    createLabel(L"Таблица падежей:", y);
    m_hEditTable = createEdit(IDC_EDIT_TABLE, y);
    createButton(IDC_BTN_TABLE, L"Обзор...", y);

    y += 32;
    createLabel(L"Выходной файл:", y);
    m_hEditOutput = createEdit(IDC_EDIT_OUTPUT, y);
    createButton(IDC_BTN_OUTPUT, L"Обзор...", y);

    y += 40;
    CreateWindow(L"BUTTON", L"Обработать",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        275, y, 120, 32,
        hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_PROCESS)), m_hInstance, nullptr);

    y += 42;
    CreateWindow(L"STATIC", L"Результаты:",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        labelX, y + 4, 100, rowH,
        hWnd, nullptr, m_hInstance, nullptr);

    y += 26;
    m_hEditResults = CreateWindow(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_LEFT | ES_MULTILINE |
        ES_AUTOVSCROLL | WS_VSCROLL | ES_READONLY,
        labelX, y, 615, 280,
        hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_RESULTS)), m_hInstance, nullptr);

    y += 290;
    m_hStaticStatus = CreateWindow(L"STATIC", L"Готов",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        labelX, y + 4, 600, rowH,
        hWnd, nullptr, m_hInstance, nullptr);

    m_hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"MS Shell Dlg 2");
    if (m_hFont)
    {
        auto children = { m_hEditInput, m_hEditTable, m_hEditOutput, m_hEditResults, m_hStaticStatus };
        for (auto child : children)
        {
            if (child) SendMessage(child, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFont), TRUE);
        }
        EnumChildWindows(hWnd, [](HWND child, LPARAM lParam) -> BOOL {
            SendMessage(child, WM_SETFONT, static_cast<WPARAM>(lParam), TRUE);
            return TRUE;
        }, reinterpret_cast<LPARAM>(m_hFont));
    }
}

void CMainWindow::SetStatus(const std::wstring& text)
{
    SetWindowText(m_hStaticStatus, text.c_str());
    CLogger::GetInstance().Info(text);
}

void CMainWindow::AppendResults(const std::wstring& text)
{
    int len = GetWindowTextLength(m_hEditResults);
    SendMessage(m_hEditResults, EM_SETSEL, static_cast<WPARAM>(len), static_cast<LPARAM>(len));
    SendMessage(m_hEditResults, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
}

void CMainWindow::OnBrowse(HWND hEdit)
{
    OPENFILENAME ofn = { 0 };
    wchar_t fileName[MAX_PATH] = { 0 };

    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = m_hWnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"All Files\0*.*\0Text Files\0*.TXT\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileName(&ofn))
        SetWindowText(hEdit, fileName);
}

void CMainWindow::OnProcess()
{
    try
    {
        CLogger::GetInstance().Info(L"Process started");

        wchar_t inputBuf[MAX_PATH] = { 0 };
        wchar_t tableBuf[MAX_PATH] = { 0 };
        wchar_t outputBuf[MAX_PATH] = { 0 };

        GetWindowText(m_hEditInput, inputBuf, MAX_PATH);
        GetWindowText(m_hEditTable, tableBuf, MAX_PATH);
        GetWindowText(m_hEditOutput, outputBuf, MAX_PATH);

        std::wstring inputFile(inputBuf);
        std::wstring tableFile(tableBuf);
        std::wstring outputFile(outputBuf);

        if (inputFile.empty())
            throw std::invalid_argument("Входной файл не указан");
        if (outputFile.empty())
            throw std::invalid_argument("Выходной файл не указан");

        SetStatus(L"Загрузка таблицы падежей...");

        CWordCaseTable caseTable;

        if (!tableFile.empty())
        {
            caseTable.LoadFromFile(WStrToUtf8(tableFile));
            CLogger::GetInstance().Info(L"Case table loaded from file: " + tableFile);
        }
        else
        {
            caseTable.LoadBuiltIn();
            CLogger::GetInstance().Info(L"Built-in case table loaded");
        }

        {
            std::wstringstream ss;
            ss << L"Загружено записей: " << caseTable.GetEntryCount()
                << L", слов: " << caseTable.GetWordCount();
            SetStatus(ss.str());
        }

        SetStatus(L"Обработка файла...");

        std::string inputFileA = WStrToUtf8(inputFile);
        std::string outputFileA = WStrToUtf8(outputFile);
        caseTable.ProcessFile(inputFileA, outputFileA);

        SetWindowText(m_hEditResults, L"");

        std::ifstream resultFile(outputFileA);
        if (resultFile.is_open())
        {
            std::string line;
            int count = 0;
            while (std::getline(resultFile, line))
            {
                AppendResults(Utf8ToWStr(line) + L"\r\n");
                ++count;
            }
            resultFile.close();

            std::wstringstream ss;
            ss << L"Обработано слов: " << count << L". Результат сохранен в: " << outputFile;
            SetStatus(ss.str());
        }

        CLogger::GetInstance().Info(L"Process completed successfully");
    }
    catch (const std::exception& e)
    {
        std::wstring msg = Utf8ToWStr(e.what());
        std::wstring fullMsg = L"Ошибка: " + msg;
        SetStatus(fullMsg);
        AppendResults(fullMsg + L"\r\n");
        CLogger::GetInstance().Error(fullMsg);
    }
    catch (...)
    {
        std::wstring msg = L"Неизвестная ошибка";
        SetStatus(msg);
        AppendResults(msg + L"\r\n");
        CLogger::GetInstance().Error(msg);
    }
}

LRESULT CALLBACK CMainWindow::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    CMainWindow* pThis = nullptr;

    if (message == WM_NCCREATE)
    {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        pThis = static_cast<CMainWindow*>(cs->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    }
    else
    {
        pThis = reinterpret_cast<CMainWindow*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    }

    switch (message)
    {
    case WM_COMMAND:
        if (pThis)
        {
            int id = LOWORD(wParam);
            switch (id)
            {
            case CMainWindow::IDC_BTN_PROCESS:
                pThis->OnProcess();
                break;
            case CMainWindow::IDC_BTN_INPUT:
                pThis->OnBrowse(pThis->m_hEditInput);
                break;
            case CMainWindow::IDC_BTN_TABLE:
                pThis->OnBrowse(pThis->m_hEditTable);
                break;
            case CMainWindow::IDC_BTN_OUTPUT:
                pThis->OnBrowse(pThis->m_hEditOutput);
                break;
            }
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}
