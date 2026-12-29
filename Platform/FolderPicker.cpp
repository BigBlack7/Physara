#include "FolderPicker.hpp"

/// @file
/// @brief 文件夹对话框只在显式交互时创建, 关闭时释放本次取得的系统资源.

#include <memory>
#include <string>

#include "GlfwAccess.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define GLFW_EXPOSE_NATIVE_WIN32
#include <Windows.h>
#include <ShObjIdl.h>
#include <wrl/client.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace Physara::Platform
{
    // 只在宿主线程借用窗口, 失去宿主时不创建无父窗口的模态对话框.
    static HWND DialogOwner(DeviceHost &host) noexcept
    {
        auto *window = Detail::GlfwAccess::Borrow(host);
        return window ? glfwGetWin32Window(window) : nullptr;
    }

    bool RetryProjectDirectory(DeviceHost &host, const Core::BoundedText &reason)
    {
        const auto owner = DialogOwner(host);
        if (!owner)
        {
            return false;
        }
        // 启动尚无可操作的工作区, 将目标与首因一起交给主窗口的原生提示.
        const auto text = reason.View();
        std::wstring message(text.size(), L'\0');
        const auto count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), message.data(), static_cast<int>(message.size()));
        message.resize(count);
        message += L"\n\nRetry to choose a project folder, or cancel to exit.";
        return MessageBoxW(owner, message.c_str(), L"Physara - Open Project",
                           MB_RETRYCANCEL | MB_ICONWARNING) == IDRETRY;
    }

    FolderChoice ChooseProjectDirectory(DeviceHost &host)
    {
        const auto owner = DialogOwner(host);
        if (!owner)
        {
            return Core::BoundedText("No active window for project selection");
        }
        // S_FALSE 也需要配对释放. 对话框及其返回对象先于本次 apartment 引用析构.
        if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE)))
        {
            return Core::BoundedText("Cannot initialize the project folder dialog");
        }
        struct Apartment
        {
            ~Apartment() { CoUninitialize(); }
        } apartment;
        Microsoft::WRL::ComPtr<IFileOpenDialog> dialog;
        FILEOPENDIALOGOPTIONS options{};
        // 只接收文件系统目录. 对话框不切换进程工作目录, 最近项目由会话在成功进入后登记.
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))) ||
            FAILED(dialog->GetOptions(&options)) ||
            FAILED(dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST |
                                     FOS_NOCHANGEDIR | FOS_DONTADDTORECENT)) ||
            FAILED(dialog->SetTitle(L"Open Project - select a project or its Assets folder")))
        {
            return Core::BoundedText("Cannot create the project folder dialog");
        }
        // Show 会分派原生消息. 用户取消与系统失败分别交回, 上层再按新的窗口和输入状态推进.
        const auto shown = dialog->Show(owner);
        if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED))
        {
            return std::monostate{};
        }
        Microsoft::WRL::ComPtr<IShellItem> item;
        PWSTR raw = nullptr;
        if (FAILED(shown) || FAILED(dialog->GetResult(&item)) ||
            FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &raw)))
        {
            return Core::BoundedText("Cannot retrieve the selected project folder");
        }
        const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> path(raw, &CoTaskMemFree);
        return std::filesystem::path(path.get());
    }
}
