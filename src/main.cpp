#include <cwchar>
#include <string>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <objbase.h>
#include <shobjidl.h>
#include <gdiplus.h>

#include "app_version.h"
#include "core/catalog.h"
#include "core/identity.h"
#include "platform/platform.h"
#include "ui/main_window.h"
#include "ui/text.h"

int setup_entry(HINSTANCE instance); // setup/setup.cpp

namespace {

void enable_per_monitor_dpi()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32)
        return;
    using SetProcessDpiAwarenessContextFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto set_context = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
        reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
    if (set_context) {
        if (set_context(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
            return;
        if (GetLastError() == ERROR_ACCESS_DENIED)
            return;
    }
    using SetProcessDpiAwareFn = BOOL(WINAPI*)();
    auto set_aware = reinterpret_cast<SetProcessDpiAwareFn>(
        reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDPIAware")));
    if (set_aware)
        set_aware();
}

// Native error dialog for fatal startup paths; falls back to MessageBoxW if
// the Common Controls v6 task dialog is unavailable.
void show_fatal_error(const wchar_t* title, const wchar_t* message)
{
    HMODULE comctl = LoadLibraryW(L"comctl32.dll");
    HRESULT hr = E_FAIL;
    if (comctl) {
        using TaskDialogIndirectFn = HRESULT(WINAPI*)(const TASKDIALOGCONFIG*, int*, int*, BOOL*);
        auto task_dialog = reinterpret_cast<TaskDialogIndirectFn>(
            reinterpret_cast<void*>(GetProcAddress(comctl, "TaskDialogIndirect")));
        if (task_dialog) {
            TASKDIALOGCONFIG config = {};
            config.cbSize = sizeof(config);
            config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
            config.pszWindowTitle = title;
            config.pszMainIcon = TD_ERROR_ICON;
            config.pszContent = message;
            config.dwCommonButtons = TDCBF_OK_BUTTON;
            int button = 0;
            hr = task_dialog(&config, &button, nullptr, nullptr);
        }
        FreeLibrary(comctl);
        if (SUCCEEDED(hr))
            return;
    }
    MessageBoxW(nullptr, message, title, MB_ICONERROR | MB_OK);
}

void write_console_line(const std::wstring& text)
{
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        if (out && out != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            const std::wstring line = text + L"\r\n";
            WriteConsoleW(out, line.c_str(), static_cast<DWORD>(line.size()), &written, nullptr);
        }
        FreeConsole();
    }
}

int page_code_for(const std::wstring& page)
{
    if (page.empty() || page == L"home")
        return kShowHome;
    if (page == L"settings")
        return kShowSettings;
    const core::AppId id = core::app_from_key(page);
    if (id != core::AppId::Count)
        return kShowAppBase + static_cast<int>(id);
    return kShowDefault;
}

// A renamed copy (LightSuite-DEV.exe) runs in dev mode even without --dev.
bool exe_name_is_dev()
{
    wchar_t buf[MAX_PATH * 2] = {};
    const DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (len == 0)
        return false;
    return core::exe_name_is_dev(std::wstring(buf, len));
}

// The installer and uninstaller are this same binary: chosen by file name
// (LightSuite-vX-win64-setup.exe, Uninstall.exe) or by a setup flag.
bool wants_setup_mode()
{
    wchar_t path[MAX_PATH * 4] = {};
    GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
    std::wstring name(path);
    const size_t slash = name.find_last_of(L"\\/");
    if (slash != std::wstring::npos)
        name = name.substr(slash + 1);
    CharLowerBuffW(name.data(), static_cast<DWORD>(name.size()));
    if (name.find(L"setup") != std::wstring::npos || name.find(L"uninstall") != std::wstring::npos)
        return true;

    static const wchar_t* const kSetupFlags[] = {
        L"--uninstall", L"--uninstall-continue", L"--unattended", L"--elevated",
        L"--no-system", L"--no-shortcuts", L"--no-desktop", L"--no-startmenu",
        L"--no-launch", L"--relaunch", L"--startup", L"--no-startup",
        L"--remove-data", L"--auto", L"--dir"};
    bool found = false;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        for (int i = 1; i < argc && !found; ++i)
            for (const wchar_t* flag : kSetupFlags)
                found = found || wcscmp(argv[i], flag) == 0;
        LocalFree(argv);
    }
    return found;
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    if (wants_setup_mode())
        return setup_entry(instance);

    enable_per_monitor_dpi();

    bool start_minimized = false;
    bool quit_flag = false;
    bool version_flag = false;
    bool quick_flag = false;
    bool dev_mode = exe_name_is_dev();
    std::wstring page;
    DWORD wait_pid = 0;

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            const std::wstring arg = argv[i];
            if (arg == L"--minimized" || arg == L"--tray") {
                start_minimized = true;
            } else if (arg == L"--quit") {
                quit_flag = true;
            } else if (arg == L"--version") {
                version_flag = true;
            } else if (arg == L"--quick") {
                quick_flag = true;
            } else if (arg == L"--dev") {
                dev_mode = true;
            } else if (arg.rfind(L"--page=", 0) == 0) {
                page = arg.substr(7);
            } else if (arg == L"--page" && i + 1 < argc) {
                page = argv[++i];
            } else if (arg == L"--wait-pid" && i + 1 < argc) {
                wait_pid = static_cast<DWORD>(wcstoul(argv[++i], nullptr, 10));
            }
        }
        LocalFree(argv);
    }

    // Dev mode must be known before any data path, identity or window-class
    // lookup: it swaps in isolated folders/names so a DEV instance can run
    // beside the installed app without touching its data or registration.
    platform::suite_set_dev_mode(dev_mode);
    const core::SuiteIdentity identity = core::suite_identity(dev_mode);

    if (dev_mode) {
        // Fail closed: a DEV instance whose isolated folders cannot be
        // resolved must abort here, never fall back to the installed app's
        // %LOCALAPPDATA% data.
        const std::wstring data = platform::suite_data_dir();
        if (!core::dev_data_dir_is_isolated(data)) {
            show_fatal_error(L"LightSuite DEV",
                             L"LightSuite DEV could not resolve its isolated data folders. "
                             L"Aborting instead of touching the installed app's data.");
            return 1;
        }
    }

    SetCurrentProcessExplicitAppUserModelID(identity.aumid);

    if (wait_pid != 0) {
        // Self-update relaunch: wait for the previous hub process to release
        // its single-instance mutex and executable before continuing.
        HANDLE previous = OpenProcess(SYNCHRONIZE, FALSE, wait_pid);
        if (previous) {
            WaitForSingleObject(previous, 15000);
            CloseHandle(previous);
        }
    }

    if (version_flag) {
        write_console_line(identity.version_label);
        return 0;
    }

    HANDLE mutex = CreateMutexW(nullptr, FALSE, identity.mutex_name);
    if (dev_mode && !mutex) {
        // Fail closed: a DEV instance whose isolated mutex cannot be created
        // must abort, never fall through toward the prod single-instance path.
        show_fatal_error(L"LightSuite DEV",
                         L"LightSuite DEV could not create its single-instance mutex. "
                         L"Aborting instead of risking the installed app's instance.");
        return 1;
    }
    const bool already_running = mutex && GetLastError() == ERROR_ALREADY_EXISTS;
    if (already_running) {
        HWND existing = FindWindowW(MainWindow::class_name(), nullptr);
        if (existing) {
            if (quit_flag)
                PostMessageW(existing, WM_APP_QUIT_REQUEST, 0, 0);
            else if (!start_minimized) {
                DWORD existing_pid = 0;
                GetWindowThreadProcessId(existing, &existing_pid);
                if (existing_pid)
                    AllowSetForegroundWindow(existing_pid);
                PostMessageW(existing, WM_APP_SHOW, static_cast<WPARAM>(page_code_for(page)), 0);
            }
        }
        if (mutex)
            CloseHandle(mutex);
        return 0;
    }

    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    Gdiplus::GdiplusStartupInput gdiplus_input;
    ULONG_PTR gdiplus_token = 0;
    if (Gdiplus::GdiplusStartup(&gdiplus_token, &gdiplus_input, nullptr) != Gdiplus::Ok) {
        if (SUCCEEDED(com))
            CoUninitialize();
        if (mutex)
            CloseHandle(mutex);
        return 1;
    }
    if (!text_init()) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        if (SUCCEEDED(com))
            CoUninitialize();
        if (mutex)
            CloseHandle(mutex);
        return 1;
    }

    int exit_code = 0;
    {
        MainWindow window(instance, page);
        if (window.create(start_minimized || quick_flag)) {
            if (quick_flag) {
                if (!start_minimized) {
                    // Keep the main window hidden while inspecting the compact panel.
                    ShowWindow(window.hwnd(), SW_HIDE);
                }
                window.open_quick_panel();
            }
            window.start_initial_checks();
            MSG msg;
            while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            exit_code = static_cast<int>(msg.wParam);
        } else {
            exit_code = 1;
        }
    }

    text_shutdown();
    Gdiplus::GdiplusShutdown(gdiplus_token);
    if (SUCCEEDED(com))
        CoUninitialize();
    if (mutex)
        CloseHandle(mutex);
    return exit_code;
}
