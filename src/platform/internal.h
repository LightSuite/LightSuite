#pragma once

#include <windows.h>
#include <shlobj.h>
#include <knownfolders.h>

#include <functional>
#include <string>

// Internal helpers shared by the platform translation units. Not part of the
// public platform.h contract.
namespace platform {
namespace detail {

std::wstring widen(const std::string& utf8);
std::string narrow(const std::wstring& wide);

// "Win32 error <code> (<system text>)".
std::wstring format_win32_error(unsigned long code);

std::wstring known_folder(REFKNOWNFOLDERID id, const wchar_t* env_fallback);
std::wstring desktop_dir();
std::wstring start_menu_programs_dir();

// Shortcuts (COM is initialized on demand on the calling thread).
bool create_shortcut(const std::wstring& lnk_path, const std::wstring& target,
                     const std::wstring& working_dir, const std::wstring& description,
                     const std::wstring& icon_path, const std::wstring& arguments);
bool remove_shortcut(const std::wstring& lnk_path);

// Splits a command line into the executable token (quotes removed) and the
// remaining argument string. Handles quoted paths and unquoted paths with spaces.
void parse_command_line(const std::wstring& command, std::wstring& exe,
                        std::wstring& args);

// Extracts a zip archive with the system tar.exe into dest_dir (created if
// needed). Returns false with an English error message on failure.
bool extract_zip(const std::wstring& zip_path, const std::wstring& dest_dir,
                 std::wstring& error);

// Recursively copies src into dst (dst is created). Returns false on the first
// failure and fills error.
bool copy_tree(const std::wstring& src, const std::wstring& dst, std::wstring& error);

void emit_progress(const std::function<void(const std::wstring&, int)>& cb,
                   const std::wstring& status, int percent);

std::wstring trim(const std::wstring& text);
bool iequals(const std::wstring& a, const std::wstring& b);
bool iends_with(const std::wstring& text, const std::wstring& suffix);

} // namespace detail
} // namespace platform
