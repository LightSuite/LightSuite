#pragma once

#include <string>

#include "app_version.h"

// Pure suite identity (no Win32): every name that distinguishes the installed
// app from its DEV sandbox copy. With dev=false the values are the historical
// production ones verbatim; with dev=true every name/data folder is isolated
// and every user-visible caption carries "(DEV)".
namespace core {

struct SuiteIdentity {
    const wchar_t* data_dir_name;   // folder under %LOCALAPPDATA%
    const wchar_t* mutex_name;      // single-instance mutex
    const wchar_t* aumid;           // AppUserModelID
    const wchar_t* main_class;      // main window class
    const wchar_t* quick_class;     // quick panel window class
    const wchar_t* splash_class;    // startup splash window class
    const wchar_t* dock_class;      // dedicated Suite Dock host window class
    const wchar_t* dock_mutex_name; // dock-host single-instance mutex (per session)
    const wchar_t* quick_title;     // quick panel + splash window title
    const wchar_t* tray_tip_base;   // tray tooltip before the version
    std::wstring window_title;      // "LightSuite v<ver>[ (DEV)]"
    std::wstring version_label;     // same text shown in the Settings footer
};

inline SuiteIdentity suite_identity(bool dev) {
    SuiteIdentity id;
    id.data_dir_name = dev ? L"LightSuite-DEV" : L"LightSuite";
    id.mutex_name = dev ? L"Local\\LightSuite-DEV.SingleInstance"
                        : L"Local\\LightSuite.SingleInstance";
    id.aumid = dev ? L"LightSuite.LightSuite-DEV" : L"LightSuite.LightSuite";
    id.main_class = dev ? L"LightSuite-DEV.MainWindow" : L"LightSuite.MainWindow";
    id.quick_class = dev ? L"LightSuite-DEV.QuickPanel" : L"LightSuite.QuickPanel";
    id.splash_class = dev ? L"LightSuite-DEV.Splash" : L"LightSuite.Splash";
    id.dock_class = dev ? L"LightSuite-DEV.SuiteDock" : L"LightSuite.SuiteDock";
    id.dock_mutex_name = dev ? L"Local\\LightSuite-DEV.DockHost"
                             : L"Local\\LightSuite.DockHost";
    id.quick_title = dev ? L"LightSuite (DEV)" : L"LightSuite";
    id.tray_tip_base = dev ? L"LightSuite (DEV)" : L"LightSuite";
    id.window_title = std::wstring(L"LightSuite v" LIGHTSUITE_VERSION_WIDE) +
                      (dev ? L" (DEV)" : L"");
    id.version_label = id.window_title;
    return id;
}

// A renamed copy (LightSuite-DEV.exe, any case) runs in dev mode even
// without --dev. Matches "-DEV." anywhere in the full module path.
inline bool exe_name_is_dev(const std::wstring& exe_path) {
    std::wstring upper = exe_path;
    for (wchar_t& c : upper) {
        if (c >= L'a' && c <= L'z')
            c = static_cast<wchar_t>(c - L'a' + L'A');
    }
    return upper.find(L"-DEV.") != std::wstring::npos;
}

// Fail-closed DEV check: the resolved data folder must be an absolute path
// whose last component is exactly "LightSuite-DEV" (never relative, never the
// production "LightSuite" folder).
inline bool dev_data_dir_is_isolated(const std::wstring& data_dir) {
    const std::wstring leaf = L"LightSuite-DEV";
    const bool absolute = (data_dir.size() >= 3 && data_dir[1] == L':') ||
                          (data_dir.size() >= 2 && data_dir[0] == L'\\' && data_dir[1] == L'\\');
    if (!absolute || data_dir.size() <= leaf.size() + 1)
        return false;
    const wchar_t sep = data_dir[data_dir.size() - leaf.size() - 1];
    if (sep != L'\\' && sep != L'/')
        return false;
    return data_dir.compare(data_dir.size() - leaf.size(), leaf.size(), leaf) == 0;
}

} // namespace core
