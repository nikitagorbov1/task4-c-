#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <stdexcept>
#include <Windows.h>

class CLogger
{
public:
    enum class ELevel { LVL_INFO, LVL_WARNING, LVL_ERROR };

    static CLogger& GetInstance()
    {
        static CLogger instance;
        return instance;
    }

    void Open(const std::wstring& filename)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        if (m_file.is_open())
            m_file.close();
        m_file.open(filename, std::ios::app);
        if (!m_file.is_open())
            throw std::runtime_error("Cannot open log file");
        WriteImpl(ELevel::LVL_INFO, L"Logger started");
    }

    void Write(ELevel level, const std::wstring& message)
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        WriteImpl(level, message);
    }

    void Info(const std::wstring& message) { Write(ELevel::LVL_INFO, message); }
    void Warning(const std::wstring& message) { Write(ELevel::LVL_WARNING, message); }
    void Error(const std::wstring& message) { Write(ELevel::LVL_ERROR, message); }

    ~CLogger()
    {
        if (m_file.is_open())
        {
            WriteImpl(ELevel::LVL_INFO, L"Logger stopped");
            m_file.flush();
            m_file.close();
        }
    }

private:
    CLogger() = default;
    CLogger(const CLogger&) = delete;
    CLogger& operator=(const CLogger&) = delete;

    void WriteImpl(ELevel level, const std::wstring& message)
    {
        if (!m_file.is_open()) return;

        auto now = std::chrono::system_clock::now();
        auto t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;

        struct tm tmNow;
        localtime_s(&tmNow, &t);

        std::ostringstream ss;
        ss << std::put_time(&tmNow, "%Y-%m-%d %H:%M:%S")
            << "." << std::setfill('0') << std::setw(3) << ms.count();
        std::string timeStr = ss.str();

        std::string levelStr;
        switch (level)
        {
        case ELevel::LVL_INFO:    levelStr = "INFO"; break;
        case ELevel::LVL_WARNING: levelStr = "WARNING"; break;
        case ELevel::LVL_ERROR:   levelStr = "ERROR"; break;
        }

        std::string msgUtf8 = ToUtf8(message);

        std::string logLine;
        logLine.reserve(timeStr.size() + levelStr.size() + msgUtf8.size() + 16);
        logLine = timeStr + "," + levelStr + "," + msgUtf8 + "\n";
        m_file.write(logLine.c_str(), logLine.size());
        m_file.flush();
    }

    static std::string ToUtf8(const std::wstring& wstr)
    {
        if (wstr.empty()) return {};
        int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
        if (len <= 0) return {};
        std::string result(static_cast<size_t>(len) - 1, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], len, nullptr, nullptr);
        return result;
    }

    std::ofstream m_file;
    std::recursive_mutex m_mutex;
};
