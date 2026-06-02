#include "MainWindow.h"
#include "Logger.h"
#include <windows.h>

static std::wstring Utf8ToWStr(const std::string& str)
{
    if (str.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    if (len <= 0) return {};
    std::wstring result(static_cast<size_t>(len) - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], len);
    return result;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    try
    {
        CLogger::GetInstance().Open(L"application.log");

        CMainWindow mainWindow;
        if (!mainWindow.Create(hInstance, nCmdShow))
        {
            CLogger::GetInstance().Error(L"Failed to create main window");
            return 1;
        }

        MSG msg = {};
        while (GetMessage(&msg, nullptr, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        CLogger::GetInstance().Info(L"Application shutdown");
        return static_cast<int>(msg.wParam);
    }
    catch (const std::exception& e)
    {
        std::wstring msg = Utf8ToWStr(e.what());
        CLogger::GetInstance().Error(L"Fatal error: " + msg);
        MessageBox(nullptr, (L"Fatal error: " + msg).c_str(), L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }
    catch (...)
    {
        CLogger::GetInstance().Error(L"Unknown fatal error");
        MessageBox(nullptr, L"Unknown fatal error", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }
}
