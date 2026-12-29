#include "UserSettings.hpp"

/// @file
/// @brief 布局和最近项目共用目录定位及完整文件替换, 两份正文分别由其 owner 编解码.

#include <limits>
#include <string>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

namespace Physara::Editor::Detail
{
    std::filesystem::path UserSettingsPath(const wchar_t *name)
    {
        const auto capacity = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
        if (capacity == 0)
        {
            return {};
        }
        // 第二次读取若发现变量已消失或缓冲区不足, 本次放弃定位, 避免用截断的目录拼接文件名.
        std::wstring directory(capacity, L'\0');
        const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", directory.data(), capacity);
        if (length == 0 || length >= capacity)
        {
            return {};
        }
        directory.resize(length);
        std::filesystem::path base(directory);
        return base.is_absolute() ? base / L"Physara" / name : std::filesystem::path{};
    }

    bool WriteUserSettings(const std::filesystem::path &path, std::string_view bytes)
    {
        if (path.empty() || bytes.size() > std::numeric_limits<DWORD>::max())
        {
            return false;
        }
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
        {
            return false;
        }
        auto temporary = path;
        temporary += L"." + std::to_wstring(GetCurrentProcessId()) + L"-" +
                     std::to_wstring(GetTickCount64()) + L".tmp";
        const auto file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
        {
            return false;
        }
        const auto size = static_cast<DWORD>(bytes.size());
        // 写完并关闭暂存句柄后才替换目标. 清理仅限本次独占创建的暂存文件.
        DWORD written = 0;
        const bool complete = WriteFile(file, bytes.data(), size, &written, nullptr) &&
                              written == size && FlushFileBuffers(file);
        const bool closed = CloseHandle(file) != FALSE;
        if (complete && closed &&
            MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            return true;
        }
        DeleteFileW(temporary.c_str());
        return false;
    }
}
