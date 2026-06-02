#pragma once
#include <windows.h>
#include <string>
#include <vector>

class CMainWindow
{
public:
    CMainWindow();
    ~CMainWindow();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
    bool RegisterClass(HINSTANCE hInstance);
    void CreateControls(HWND hWnd);
    void OnProcess();
    void OnBrowse(HWND hEdit);
    void SetStatus(const std::wstring& text);
    void AppendResults(const std::wstring& text);

    static const int IDC_EDIT_INPUT = 101;
    static const int IDC_BTN_INPUT = 102;
    static const int IDC_EDIT_TABLE = 103;
    static const int IDC_BTN_TABLE = 104;
    static const int IDC_EDIT_OUTPUT = 105;
    static const int IDC_BTN_OUTPUT = 106;
    static const int IDC_BTN_PROCESS = 107;
    static const int IDC_EDIT_RESULTS = 108;
    static const int IDC_STATIC_STATUS = 109;

    HWND m_hWnd;
    HWND m_hEditInput;
    HWND m_hEditTable;
    HWND m_hEditOutput;
    HWND m_hEditResults;
    HWND m_hStaticStatus;

    HINSTANCE m_hInstance;
    HFONT m_hFont;
};
