#include "core/catalog.h"
#include "core/dock.h"
#include "core/identity.h"
#include "core/ui_scale.h"

#include <cstdio>
#include <initializer_list>
#include <string>

using namespace core;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAIL line %d: %s\n", line, expr);
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool version_is(const Version& v, int major, int minor, int patch) {
    return v.major == major && v.minor == minor && v.patch == patch;
}

ReleaseInfo make_release(std::initializer_list<const wchar_t*> names) {
    ReleaseInfo release;
    release.valid = true;
    for (const wchar_t* name : names) {
        ReleaseAsset asset;
        asset.name = name;
        asset.url = std::wstring(L"https://example.com/") + name;
        asset.size = 100;
        release.assets.push_back(asset);
    }
    return release;
}

void test_catalog() {
    CHECK(app_count() == 8);

    CHECK(app_at(0).id == AppId::Apm);
    CHECK(app_at(1).id == AppId::Apo);
    CHECK(app_at(2).id == AppId::Monitor);
    CHECK(app_at(3).id == AppId::Music);
    CHECK(app_at(4).id == AppId::Cleaner);
    CHECK(app_at(5).id == AppId::TaskMgr);
    CHECK(app_at(6).id == AppId::Explorer);
    CHECK(app_at(7).id == AppId::Compressor);

    CHECK(app_info(AppId::Apm).name == std::wstring(L"LightAPM"));
    CHECK(app_info(AppId::Apo).name == std::wstring(L"LightAPO"));
    CHECK(app_info(AppId::Monitor).name == std::wstring(L"LightMonitor"));
    CHECK(app_info(AppId::Music).name == std::wstring(L"LightMusic"));
    CHECK(app_info(AppId::Cleaner).name == std::wstring(L"LightCleaner"));
    CHECK(app_info(AppId::TaskMgr).name == std::wstring(L"LightTaskMgr"));
    CHECK(app_info(AppId::Explorer).name == std::wstring(L"LightExplorer"));
    CHECK(app_info(AppId::Compressor).name == std::wstring(L"LightCompressor"));

    CHECK(app_at(0).key == std::wstring(L"apm"));
    CHECK(app_at(1).short_name == std::wstring(L"APO"));
    CHECK(app_at(2).repo == std::wstring(L"LightMonitor"));
    CHECK(app_at(3).exe_name == std::wstring(L"LightMusic.exe"));
    CHECK(app_at(4).uninstall_key == std::wstring(L"LightCleaner"));
    CHECK(app_at(5).key == std::wstring(L"taskmgr"));
    CHECK(app_at(5).short_name == std::wstring(L"TaskMgr"));
    CHECK(app_at(5).repo == std::wstring(L"LightTaskMgr"));
    CHECK(app_at(5).exe_name == std::wstring(L"LightTaskMgr.exe"));
    CHECK(app_at(5).uninstall_key == std::wstring(L"LightTaskMgr"));
    CHECK(app_at(6).key == std::wstring(L"explorer"));
    CHECK(app_at(6).short_name == std::wstring(L"Explorer"));
    CHECK(app_at(6).repo == std::wstring(L"LightExplorer"));
    CHECK(app_at(6).exe_name == std::wstring(L"LightExplorer.exe"));
    CHECK(app_at(6).uninstall_key == std::wstring(L"LightExplorer"));
    CHECK(app_at(7).key == std::wstring(L"compressor"));
    CHECK(app_at(7).short_name == std::wstring(L"Compressor"));
    CHECK(app_at(7).repo == std::wstring(L"LightCompressor"));
    CHECK(app_at(7).exe_name == std::wstring(L"LightCompressor.exe"));
    CHECK(app_at(7).uninstall_key == std::wstring(L"LightCompressor"));

    CHECK(app_at(0).category == std::wstring(L"Performance"));
    CHECK(app_at(1).category == std::wstring(L"Audio"));
    CHECK(app_at(2).category == std::wstring(L"Display"));
    CHECK(app_at(3).category == std::wstring(L"Music"));
    CHECK(app_at(4).category == std::wstring(L"Maintenance"));
    CHECK(app_at(5).category == std::wstring(L"System"));
    CHECK(app_at(6).category == std::wstring(L"Files"));
    CHECK(app_at(7).category == std::wstring(L"Files"));

    CHECK(app_at(0).tagline ==
          std::wstring(L"APM, FPS and hardware overlay for gaming."));
    CHECK(app_at(1).tagline ==
          std::wstring(L"System-wide EQ, mixer and audio recorder."));
    CHECK(app_at(2).tagline ==
          std::wstring(L"Monitor brightness, contrast and colors over DDC/CI."));
    CHECK(app_at(3).tagline ==
          std::wstring(L"Local library player with radio and YouTube."));
    CHECK(app_at(4).tagline ==
          std::wstring(L"Cleaner, startup manager and scheduler."));
    CHECK(app_at(5).tagline ==
          std::wstring(L"Task manager with LightCleaner tools."));
    CHECK(app_at(6).tagline ==
          std::wstring(L"Fast native file manager with Windows 11 look."));
    CHECK(app_at(7).tagline ==
          std::wstring(L"Fast native archiver and archive extractor."));

    CHECK(app_at(0).description ==
          std::wstring(L"Tracks your actions per minute with a live overlay, an optional "
                       L"ETW FPS counter and CPU, GPU, RAM and VRAM readings. Keeps "
                       L"session history so you can compare your best runs."));
    CHECK(app_at(1).description ==
          std::wstring(L"Adds a graphic equalizer, preamp, limiter and per-app mixer to "
                       L"all Windows audio, and records your microphone and stereo mix "
                       L"with presets, auto level and MP3 or MP4 output."));
    CHECK(app_at(2).description ==
          std::wstring(L"Controls physical monitor settings over DDC/CI: brightness, "
                       L"contrast, RGB, color presets and input, with a compact tray "
                       L"panel and optional software color that follows your saved values."));
    CHECK(app_at(3).description ==
          std::wstring(L"Fast native music player for your local library with playlists, "
                       L"smart views, cover art, internet radio, YouTube playlist imports "
                       L"and optional read-only LightAPO status."));
    CHECK(app_at(4).description ==
          std::wstring(L"Cleans temporary files, browser leftovers and remnants of "
                       L"uninstalled apps with built-in rules, manages startup entries, "
                       L"schedules deep cleans and helps remove programs."));
    CHECK(app_at(5).description ==
          std::wstring(L"Monitors processes and performance, manages startup apps and "
                       L"services, shows users and app history, and includes "
                       L"LightCleaner tools in one native window."));
    CHECK(app_at(6).description ==
          std::wstring(L"Fast native file manager with tabs, all Explorer views, preview "
                       L"and details panes, search, and real file operations. Optional "
                       L"per-user Explorer integration opens folders or makes it the "
                       L"default file manager."));
    CHECK(app_at(7).description ==
          std::wstring(L"Compresses files and folders into .lcp, ZIP, 7z and other "
                       L"archives, extracts and browses existing archives in-process, "
                       L"and adds a native Windows 11 shell menu."));

    // Suite installs must never let the setup launch the app afterwards:
    // every setup_args carries --no-launch (manual installs keep theirs).
    CHECK(app_at(0).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(1).setup_args == std::wstring(L"--quiet --no-launch"));
    CHECK(app_at(2).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(3).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(4).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(5).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(6).setup_args == std::wstring(L"--silent --no-launch"));
    CHECK(app_at(7).setup_args == std::wstring(L"--unattended --no-launch"));
    CHECK(app_at(0).uninstall_args == std::wstring(L"--uninstall --unattended"));
    CHECK(app_at(1).uninstall_args == std::wstring(L"--uninstall --quiet"));
    CHECK(app_at(4).uninstall_args == std::wstring(L"--uninstall --unattended"));
    CHECK(app_at(5).uninstall_args == std::wstring(L"--uninstall --unattended"));
    CHECK(app_at(6).uninstall_args == std::wstring(L"--uninstall --silent --no-launch"));
    CHECK(app_at(7).uninstall_args == std::wstring(L"--uninstall --unattended"));
    CHECK(app_at(2).launch_args == std::wstring(L"--window"));
    CHECK(app_at(0).launch_args == std::wstring(L""));
    CHECK(app_at(1).launch_args == std::wstring(L""));
    CHECK(app_at(3).launch_args == std::wstring(L""));
    CHECK(app_at(4).launch_args == std::wstring(L""));
    CHECK(app_at(5).launch_args == std::wstring(L""));
    CHECK(app_at(6).launch_args == std::wstring(L""));
    CHECK(app_at(7).launch_args == std::wstring(L""));

    // Per-user asInvoker setup/uninstall for LightExplorer; the other apps
    // stay elevated setups with background launch; state-only LightLink
    // publishers never receive commands.
    CHECK(app_at(6).per_user);
    CHECK(!app_at(0).per_user && !app_at(5).per_user && !app_at(7).per_user);
    CHECK(!app_at(6).background_launch && !app_at(7).background_launch);
    CHECK(app_at(0).background_launch && app_at(5).background_launch);
    CHECK(app_at(6).link_read_only && app_at(5).link_read_only && app_at(7).link_read_only);
    CHECK(!app_at(0).link_read_only);

    CHECK(app_from_key(L"apm") == AppId::Apm);
    CHECK(app_from_key(L"apo") == AppId::Apo);
    CHECK(app_from_key(L"monitor") == AppId::Monitor);
    CHECK(app_from_key(L"music") == AppId::Music);
    CHECK(app_from_key(L"cleaner") == AppId::Cleaner);
    CHECK(app_from_key(L"taskmgr") == AppId::TaskMgr);
    CHECK(app_from_key(L"explorer") == AppId::Explorer);
    CHECK(app_from_key(L"compressor") == AppId::Compressor);
    CHECK(app_from_key(L"unknown") == AppId::Count);
    CHECK(app_from_key(L"") == AppId::Count);
    CHECK(app_from_key(L"LightAPM") == AppId::Count);
}

void test_taskmgr_release() {
    // LightTaskMgr v1.2.1 release naming: setup exe + win64 zip + .sha256
    // sidecars; the hub picks the setup exe and its sidecar by name.
    const ReleaseInfo release = parse_release_json(R"json(
    {
      "tag_name": "v1.2.1",
      "assets": [
        {"name": "LightTaskMgr-v1.2.1-win64.zip", "browser_download_url": "https://github.com/LightSuite/LightTaskMgr/releases/download/v1.2.1/LightTaskMgr-v1.2.1-win64.zip", "size": 4100000},
        {"name": "LightTaskMgr-v1.2.1-win64.zip.sha256", "browser_download_url": "https://github.com/LightSuite/LightTaskMgr/releases/download/v1.2.1/LightTaskMgr-v1.2.1-win64.zip.sha256", "size": 64},
        {"name": "LightTaskMgr-v1.2.1-win64-setup.exe", "browser_download_url": "https://github.com/LightSuite/LightTaskMgr/releases/download/v1.2.1/LightTaskMgr-v1.2.1-win64-setup.exe", "size": 5200000},
        {"name": "LightTaskMgr-v1.2.1-win64-setup.exe.sha256", "browser_download_url": "https://github.com/LightSuite/LightTaskMgr/releases/download/v1.2.1/LightTaskMgr-v1.2.1-win64-setup.exe.sha256", "size": 64}
      ]
    }
    )json");
    CHECK(release.valid);
    CHECK(version_is(release.version, 1, 2, 1));
    const ReleaseAsset* picked = pick_install_asset(release);
    CHECK(picked != nullptr);
    CHECK(picked != nullptr && picked->name == std::wstring(L"LightTaskMgr-v1.2.1-win64-setup.exe"));
    const ReleaseAsset* checksum = picked ? find_checksum_asset(release, *picked) : nullptr;
    CHECK(checksum != nullptr);
    CHECK(checksum != nullptr && checksum->name == std::wstring(L"LightTaskMgr-v1.2.1-win64-setup.exe.sha256"));

    // Per-app start-mode override uses the LightLink key "taskmgr".
    Settings s;
    s.app_start_mode[static_cast<size_t>(AppId::TaskMgr)] = static_cast<int>(StartMode::Silent);
    const std::string text = serialize_settings(s);
    CHECK(text.find("start_taskmgr=silent\n") != std::string::npos);
    const Settings round = parse_settings(text);
    CHECK(round.app_start_mode[static_cast<size_t>(AppId::TaskMgr)] ==
          static_cast<int>(StartMode::Silent));
    CHECK(effective_start_mode(round, AppId::TaskMgr) == StartMode::Silent);
}

void test_explorer_release() {
    // LightExplorer release naming: setup exe + win64 zip + .sha256 sidecars;
    // the hub picks the per-user setup exe and its sidecar by name.
    const ReleaseInfo release = parse_release_json(R"json(
    {
      "tag_name": "v0.1.8",
      "assets": [
        {"name": "LightExplorer-v0.1.8-win64.zip", "browser_download_url": "https://github.com/LightSuite/LightExplorer/releases/download/v0.1.8/LightExplorer-v0.1.8-win64.zip", "size": 2800000},
        {"name": "LightExplorer-v0.1.8-win64.zip.sha256", "browser_download_url": "https://github.com/LightSuite/LightExplorer/releases/download/v0.1.8/LightExplorer-v0.1.8-win64.zip.sha256", "size": 64},
        {"name": "LightExplorer-v0.1.8-win64-setup.exe", "browser_download_url": "https://github.com/LightSuite/LightExplorer/releases/download/v0.1.8/LightExplorer-v0.1.8-win64-setup.exe", "size": 3500000},
        {"name": "LightExplorer-v0.1.8-win64-setup.exe.sha256", "browser_download_url": "https://github.com/LightSuite/LightExplorer/releases/download/v0.1.8/LightExplorer-v0.1.8-win64-setup.exe.sha256", "size": 64}
      ]
    }
    )json");
    CHECK(release.valid);
    CHECK(version_is(release.version, 0, 1, 8));
    const ReleaseAsset* picked = pick_install_asset(release);
    CHECK(picked != nullptr);
    CHECK(picked != nullptr && picked->name == std::wstring(L"LightExplorer-v0.1.8-win64-setup.exe"));
    const ReleaseAsset* checksum = picked ? find_checksum_asset(release, *picked) : nullptr;
    CHECK(checksum != nullptr);
    CHECK(checksum != nullptr && checksum->name == std::wstring(L"LightExplorer-v0.1.8-win64-setup.exe.sha256"));

    // Per-app start-mode override uses the LightLink key "explorer".
    Settings s;
    s.app_start_mode[static_cast<size_t>(AppId::Explorer)] = static_cast<int>(StartMode::Silent);
    const std::string text = serialize_settings(s);
    CHECK(text.find("start_explorer=silent\n") != std::string::npos);
    const Settings round = parse_settings(text);
    CHECK(round.app_start_mode[static_cast<size_t>(AppId::Explorer)] ==
          static_cast<int>(StartMode::Silent));
    CHECK(effective_start_mode(round, AppId::Explorer) == StartMode::Silent);
    CHECK(effective_start_mode(parse_settings(""), AppId::Explorer) == StartMode::Off);
}

void test_compressor_release() {
    // LightCompressor v0.2.1 release naming: Setup-win64 exe + win64 zip +
    // .sha256 sidecars; the hub picks the setup exe and its sidecar by name.
    const ReleaseInfo release = parse_release_json(R"json(
    {
      "tag_name": "v0.2.1",
      "assets": [
        {"name": "LightCompressor-v0.2.1-win64.zip", "browser_download_url": "https://github.com/LightSuite/LightCompressor/releases/download/v0.2.1/LightCompressor-v0.2.1-win64.zip", "size": 5200000},
        {"name": "LightCompressor-v0.2.1-win64.zip.sha256", "browser_download_url": "https://github.com/LightSuite/LightCompressor/releases/download/v0.2.1/LightCompressor-v0.2.1-win64.zip.sha256", "size": 64},
        {"name": "LightCompressor-v0.2.1-Setup-win64.exe", "browser_download_url": "https://github.com/LightSuite/LightCompressor/releases/download/v0.2.1/LightCompressor-v0.2.1-Setup-win64.exe", "size": 6100000},
        {"name": "LightCompressor-v0.2.1-Setup-win64.exe.sha256", "browser_download_url": "https://github.com/LightSuite/LightCompressor/releases/download/v0.2.1/LightCompressor-v0.2.1-Setup-win64.exe.sha256", "size": 64}
      ]
    }
    )json");
    CHECK(release.valid);
    CHECK(version_is(release.version, 0, 2, 1));
    const ReleaseAsset* picked = pick_install_asset(release);
    CHECK(picked != nullptr);
    CHECK(picked != nullptr && picked->name == std::wstring(L"LightCompressor-v0.2.1-Setup-win64.exe"));
    const ReleaseAsset* checksum = picked ? find_checksum_asset(release, *picked) : nullptr;
    CHECK(checksum != nullptr);
    CHECK(checksum != nullptr && checksum->name == std::wstring(L"LightCompressor-v0.2.1-Setup-win64.exe.sha256"));

    // Per-app start-mode override uses the LightLink key "compressor".
    Settings s;
    s.app_start_mode[static_cast<size_t>(AppId::Compressor)] = static_cast<int>(StartMode::Silent);
    const std::string text = serialize_settings(s);
    CHECK(text.find("start_compressor=silent\n") != std::string::npos);
    const Settings round = parse_settings(text);
    CHECK(round.app_start_mode[static_cast<size_t>(AppId::Compressor)] ==
          static_cast<int>(StartMode::Silent));
    CHECK(effective_start_mode(round, AppId::Compressor) == StartMode::Silent);
    CHECK(effective_start_mode(parse_settings(""), AppId::Compressor) == StartMode::Off);
}

void test_versions() {
    Version v;
    CHECK(parse_version(L"1.7.0", v) && version_is(v, 1, 7, 0));
    CHECK(parse_version(L"v1.7.0", v) && version_is(v, 1, 7, 0));
    CHECK(parse_version(L"V2.3.4", v) && version_is(v, 2, 3, 4));
    CHECK(parse_version(L"  v2.3.4  ", v) && version_is(v, 2, 3, 4));
    CHECK(parse_version(L"1.2.34.5", v) && version_is(v, 1, 2, 34));
    CHECK(parse_version(L"2.0-beta", v) && version_is(v, 2, 0, 0));
    CHECK(parse_version(L"1.2", v) && version_is(v, 1, 2, 0));
    CHECK(parse_version(L"10.20.30", v) && version_is(v, 10, 20, 30));
    CHECK(parse_version(L"0.0.0", v) && version_is(v, 0, 0, 0));
    CHECK(parse_version(L"1.2.3rc1", v) && version_is(v, 1, 2, 3));
    CHECK(parse_version(L"1.2.", v) && version_is(v, 1, 2, 0));

    CHECK(!parse_version(L"", v));
    CHECK(!parse_version(L"   ", v));
    CHECK(!parse_version(L"v", v));
    CHECK(!parse_version(L"1", v));
    CHECK(!parse_version(L"1.", v));
    CHECK(!parse_version(L".1", v));
    CHECK(!parse_version(L"1..2", v));
    CHECK(!parse_version(L"1.a", v));
    CHECK(!parse_version(L"abc", v));
    CHECK(!parse_version(L"x1.2", v));
    CHECK(!parse_version(L"vv1.2", v));

    Version a{1, 2, 3};
    Version b{1, 2, 3};
    Version c{1, 2, 4};
    Version d{1, 3, 0};
    Version e{2, 0, 0};
    CHECK(compare_versions(a, b) == 0);
    CHECK(compare_versions(a, c) == -1);
    CHECK(compare_versions(c, a) == 1);
    CHECK(compare_versions(a, d) == -1);
    CHECK(compare_versions(d, a) == 1);
    CHECK(compare_versions(a, e) == -1);
    CHECK(compare_versions(e, a) == 1);

    CHECK(format_version(Version{1, 2, 3}) == std::wstring(L"1.2.3"));
    CHECK(format_version(Version{0, 0, 0}) == std::wstring(L"0.0.0"));
    CHECK(format_version(Version{10, 20, 30}) == std::wstring(L"10.20.30"));

    Version round;
    CHECK(parse_version(format_version(Version{4, 5, 6}), round) && version_is(round, 4, 5, 6));
}

void test_releases() {
    const std::string sample = R"json(
    {
      "url": "https://api.github.com/repos/LightSuite/LightAPM/releases/1",
      "tag_name": "v1.7.0",
      "draft": false,
      "prerelease": false,
      "author": {"login": "bot", "nested": {"deep": [1, 2, {"k": null}]}},
      "assets": [
        {
          "name": "LightAPM-Setup.exe",
          "browser_download_url": "https:\/\/github.com\/LightSuite\/LightAPM\/releases\/download\/v1.7.0\/LightAPM-Setup.exe",
          "size": 12345678901,
          "uploader": {"login": "bot", "id": 42},
          "content_type": "application/x-msdownload"
        },
        {
          "name": "LightAPM-Setup.exe.sha256",
          "browser_download_url": "https://github.com/LightSuite/LightAPM/releases/download/v1.7.0/LightAPM-Setup.exe.sha256",
          "size": 64
        },
        {
          "name": "LightAPM-win64.zip",
          "browser_download_url": "https://github.com/LightSuite/LightAPM/releases/download/v1.7.0/LightAPM-win64.zip",
          "size": 5000000
        }
      ]
    }
    )json";

    ReleaseInfo info = parse_release_json(sample);
    CHECK(info.valid);
    CHECK(info.tag == std::wstring(L"v1.7.0"));
    CHECK(version_is(info.version, 1, 7, 0));
    CHECK(info.assets.size() == 3);
    CHECK(info.assets[0].name == std::wstring(L"LightAPM-Setup.exe"));
    CHECK(info.assets[0].url ==
          std::wstring(L"https://github.com/LightSuite/LightAPM/releases/download/v1.7.0/"
                       L"LightAPM-Setup.exe"));
    CHECK(info.assets[0].size == 12345678901LL);
    CHECK(info.assets[1].name == std::wstring(L"LightAPM-Setup.exe.sha256"));
    CHECK(info.assets[1].size == 64);
    CHECK(info.assets[2].name == std::wstring(L"LightAPM-win64.zip"));

    const ReleaseInfo minimal = parse_release_json(R"({"tag_name":"1.0.0"})");
    CHECK(minimal.valid);
    CHECK(version_is(minimal.version, 1, 0, 0));
    CHECK(minimal.assets.empty());

    const ReleaseInfo flags = parse_release_json(
        R"({"tag_name":"2.0.0","draft":true,"prerelease":true,"assets":[]})");
    CHECK(flags.valid);
    CHECK(version_is(flags.version, 2, 0, 0));
    CHECK(flags.assets.empty());

    const ReleaseInfo scalar_assets =
        parse_release_json(R"({"tag_name":"1.0.0","assets":[1,2]})");
    CHECK(scalar_assets.valid);
    CHECK(scalar_assets.assets.empty());

    const std::string escaped =
        R"({"tag_name":"v1.0.0-\uD83D\uDE00","assets":[)"
        R"({"name":"caf\u00e9 \"tool\".exe","browser_download_url":"https:\/\/example.com\/a\/b","size":7},)"
        R"({"name":"line\nbreak","size":0},)"
        R"({"name":"\uD83D","size":-5},)"
        R"({"name":"\u0041\u0042","size":2.9})"
        R"(]})";
    ReleaseInfo unicode = parse_release_json(escaped);
    CHECK(unicode.valid);
    std::wstring expected_tag = L"v1.0.0-";
    expected_tag.push_back(static_cast<wchar_t>(0xD83D));
    expected_tag.push_back(static_cast<wchar_t>(0xDE00));
    CHECK(unicode.tag == expected_tag);
    CHECK(version_is(unicode.version, 1, 0, 0));
    CHECK(unicode.assets.size() == 4);
    CHECK(unicode.assets[0].name == std::wstring(L"caf\u00E9 \"tool\".exe"));
    CHECK(unicode.assets[0].url == std::wstring(L"https://example.com/a/b"));
    CHECK(unicode.assets[0].size == 7);
    CHECK(unicode.assets[1].name == std::wstring(L"line\nbreak"));
    CHECK(unicode.assets[2].name == std::wstring(L"\uFFFD"));
    CHECK(unicode.assets[2].size == 0);
    CHECK(unicode.assets[3].name == std::wstring(L"AB"));
    CHECK(unicode.assets[3].size == 2);

    const ReleaseInfo mixed_assets = parse_release_json(
        R"({"tag_name":"1.2.3","assets":[null,"x",{"size":5},{"name":42},)"
        R"({"name":"ok.exe","size":10}]})");
    CHECK(mixed_assets.valid);
    CHECK(mixed_assets.assets.size() == 1);
    CHECK(mixed_assets.assets[0].name == std::wstring(L"ok.exe"));
    CHECK(mixed_assets.assets[0].url.empty());
    CHECK(mixed_assets.assets[0].size == 10);

    const char* invalid[] = {
        "",
        "   ",
        "[]",
        "null",
        "\"1.0.0\"",
        "{",
        "{\"tag_name\":\"1.0.0\"",
        "{\"tag_name\":\"1.0.0\"} trailing",
        "{\"tag_name\":\"1.0.0\",}",
        "{tag_name:\"1.0.0\"}",
        "{\"tag_name\":\"1.0.0\",\"assets\":{}}",
        "{\"tag_name\":\"1.0.0\",\"assets\":[{\"name\":\"a\",}]}",
        "{\"tag_name\":\"\"}",
        "{\"tag_name\":123}",
        "{\"tag_name\":\"v1\"}",
        "{\"tag_name\":\"release\"}",
        "{\"assets\":[]}",
        "{\"tag_name\":\"1.0.0\",\"url\":\"\\q\"}",
        "{\"tag_name\":\"1.0.0\",\"size\":01}",
        "{\"tag_name\":\"1.0.0\",\"size\":1.}",
        "{\"tag_name\":\"1.0.0\",\"size\":+1}",
        "{\"tag_name\":\"1.0.0\",\"x\":tru}",
        "{\"tag_name\":\"1.0.0\",\"x\":\"bad\nraw\"}",
    };
    for (const char* text : invalid) {
        const ReleaseInfo bad = parse_release_json(text);
        if (bad.valid) {
            std::printf("FAIL: accepted malformed JSON: %s\n", text);
            ++g_failures;
        }
        ++g_checks;
    }
}

void test_assets() {
    CHECK(is_checksum_asset(L"LightAPM-Setup.exe.sha256"));
    CHECK(is_checksum_asset(L"FILE.SHA256"));
    CHECK(!is_checksum_asset(L"LightAPM-Setup.exe"));
    CHECK(!is_checksum_asset(L"file.sha256.txt"));
    CHECK(!is_checksum_asset(L"sha256"));

    CHECK(is_zip_asset(L"LightAPM-win64.zip"));
    CHECK(is_zip_asset(L"ARCHIVE.ZIP"));
    CHECK(!is_zip_asset(L"LightAPM-win64.zip.sha256"));
    CHECK(!is_zip_asset(L"zip"));

    {
        const ReleaseInfo release = make_release(
            {L"LightAPM-Setup.exe.sha256", L"LightAPM-win64.zip", L"LightAPM.exe",
             L"LightAPM-Setup.exe"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr);
        CHECK(picked != nullptr && picked->name == std::wstring(L"LightAPM-Setup.exe"));
    }
    {
        const ReleaseInfo release = make_release({L"LightAPM-win64.zip", L"LightAPM.exe"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr && picked->name == std::wstring(L"LightAPM.exe"));
    }
    {
        const ReleaseInfo release = make_release({L"a.exe", L"b.exe"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr && picked->name == std::wstring(L"a.exe"));
    }
    {
        const ReleaseInfo release = make_release({L"LightAPM-any.zip", L"LightAPM-win64.zip"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr && picked->name == std::wstring(L"LightAPM-win64.zip"));
    }
    {
        const ReleaseInfo release = make_release({L"LightAPM-any.zip", L"LightAPM-WIN64.zip"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr && picked->name == std::wstring(L"LightAPM-WIN64.zip"));
    }
    {
        const ReleaseInfo release = make_release({L"a.zip", L"b.zip"});
        const ReleaseAsset* picked = pick_install_asset(release);
        CHECK(picked != nullptr && picked->name == std::wstring(L"a.zip"));
    }
    {
        const ReleaseInfo release = make_release({L"LightAPM-Setup.exe.sha256", L"tools.sha256"});
        CHECK(pick_install_asset(release) == nullptr);
    }
    {
        const ReleaseInfo release = make_release({});
        CHECK(pick_install_asset(release) == nullptr);
    }

    {
        ReleaseInfo release = make_release(
            {L"LightAPM-Setup.exe", L"LightAPM-Setup.exe.sha256", L"LightAPM-win64.zip"});
        const ReleaseAsset* install = pick_install_asset(release);
        CHECK(install != nullptr);
        const ReleaseAsset* checksum = find_checksum_asset(release, *install);
        CHECK(checksum != nullptr);
        CHECK(checksum != nullptr && checksum->name == std::wstring(L"LightAPM-Setup.exe.sha256"));
        CHECK(checksum == &release.assets[1]);
    }
    {
        ReleaseInfo release = make_release({L"LightAPM-Setup.exe", L"lightapm-setup.exe.SHA256"});
        const ReleaseAsset* install = pick_install_asset(release);
        CHECK(install != nullptr);
        const ReleaseAsset* checksum = find_checksum_asset(release, *install);
        CHECK(checksum != nullptr && checksum == &release.assets[1]);
    }
    {
        ReleaseInfo release = make_release({L"LightAPM-Setup.exe", L"other.exe.sha256"});
        const ReleaseAsset* install = pick_install_asset(release);
        CHECK(install != nullptr);
        CHECK(find_checksum_asset(release, *install) == nullptr);
    }
}

void test_settings() {
    const Settings defaults = parse_settings("");
    CHECK(!defaults.start_with_windows);
    CHECK(defaults.check_updates_on_start);
    CHECK(defaults.start_mode == StartMode::Off);

    const Settings defaults_blank = parse_settings("\n\n   \r\n");
    CHECK(!defaults_blank.start_with_windows);
    CHECK(defaults_blank.check_updates_on_start);
    CHECK(defaults_blank.start_mode == StartMode::Off);

    const Settings custom =
        parse_settings("start_with_windows=1\ncheck_updates_on_start=0\nstart_mode=minimized\n");
    CHECK(custom.start_with_windows);
    CHECK(!custom.check_updates_on_start);
    CHECK(custom.start_mode == StartMode::Minimized);

    const Settings launcher = parse_settings("start_mode=off\n");
    CHECK(launcher.start_mode == StartMode::Off);
    CHECK(parse_settings("start_mode=none\n").start_mode == StartMode::Off);
    CHECK(parse_settings("start_mode=silent\n").start_mode == StartMode::Silent);
    CHECK(parse_settings("start_mode=bogus\n").start_mode == StartMode::Off);
    // Legacy boolean written by earlier builds: 0 means launcher only.
    CHECK(parse_settings("silent_background=false\n").start_mode == StartMode::Off);
    CHECK(parse_settings("silent_background=1\n").start_mode == StartMode::Silent);

    const Settings spaced =
        parse_settings("  start_with_windows = true \r\n\tcheck_updates_on_start = False \r\n");
    CHECK(spaced.start_with_windows);
    CHECK(!spaced.check_updates_on_start);

    const Settings noisy = parse_settings(
        "foo=bar\nbroken line\n\nstart_with_windows=maybe\ncheck_updates_on_start=TRUE");
    CHECK(!noisy.start_with_windows);
    CHECK(noisy.check_updates_on_start);

    const Settings numeric = parse_settings("start_with_windows=0\ncheck_updates_on_start=1");
    CHECK(!numeric.start_with_windows);
    CHECK(numeric.check_updates_on_start);

    const Settings invalid_last = parse_settings(
        "start_with_windows=true\nstart_with_windows=bogus\n"
        "check_updates_on_start=false\ncheck_updates_on_start=");
    CHECK(invalid_last.start_with_windows);
    CHECK(!invalid_last.check_updates_on_start);

    const Settings duplicate = parse_settings(
        "start_with_windows=0\nstart_with_windows=1\ncheck_updates_on_start=0");
    CHECK(duplicate.start_with_windows);
    CHECK(!duplicate.check_updates_on_start);

    const Settings unknown_value = parse_settings("start_with_windows=2\ncheck_updates_on_start=yes");
    CHECK(!unknown_value.start_with_windows);
    CHECK(unknown_value.check_updates_on_start);

    CHECK(serialize_settings(Settings{false, true, StartMode::Silent}) ==
          std::string("start_with_windows=0\ncheck_updates_on_start=1\nstart_mode=silent\n"));
    CHECK(serialize_settings(Settings{true, false, StartMode::Minimized}) ==
          std::string("start_with_windows=1\ncheck_updates_on_start=0\nstart_mode=minimized\n"));
    CHECK(serialize_settings(Settings{true, true, StartMode::Off}) ==
          std::string("start_with_windows=1\ncheck_updates_on_start=1\nstart_mode=off\n"));

    const Settings flags[] = {
        {false, false, StartMode::Silent},
        {false, true, StartMode::Minimized},
        {true, false, StartMode::Off},
        {true, true, StartMode::Silent},
    };
    for (const Settings& flag : flags) {
        const Settings round = parse_settings(serialize_settings(flag));
        CHECK(round.start_with_windows == flag.start_with_windows);
        CHECK(round.check_updates_on_start == flag.check_updates_on_start);
        CHECK(round.start_mode == flag.start_mode);
    }

    // Command-line switch detection in an exe image: narrow literal, UTF-16LE
    // literal (L"--silent") and the negative cases.
    CHECK(binary_has_switch(std::string("junk--silentjunk", 16), "--silent"));
    CHECK(binary_has_switch(std::string("junk-\0-\0s\0i\0l\0e\0n\0t\0junk", 4 + 16 + 4), "--silent"));
    CHECK(!binary_has_switch("", "--silent"));
    CHECK(!binary_has_switch("junk silent junk", "--silent"));
    CHECK(!binary_has_switch("junk -silent junk", "--silent"));
    CHECK(binary_has_switch("-x--minimized-", "--minimized"));
    CHECK(binary_has_switch("--minimized", "--minimized"));
    CHECK(!binary_has_switch("--minimized", ""));
    CHECK(!binary_has_switch("--minimized", nullptr));
}

void test_format_bytes() {
    CHECK(format_bytes(0) == std::wstring(L"0 B"));
    CHECK(format_bytes(-1) == std::wstring(L"0 B"));
    CHECK(format_bytes(-1048576) == std::wstring(L"0 B"));
    CHECK(format_bytes(1) == std::wstring(L"1 B"));
    CHECK(format_bytes(512) == std::wstring(L"512 B"));
    CHECK(format_bytes(1023) == std::wstring(L"1023 B"));
    CHECK(format_bytes(1024) == std::wstring(L"1 KB"));
    CHECK(format_bytes(1536) == std::wstring(L"1.5 KB"));
    CHECK(format_bytes(1024 * 1024) == std::wstring(L"1 MB"));
    CHECK(format_bytes(1024 * 1024 + 512 * 1024) == std::wstring(L"1.5 MB"));
    CHECK(format_bytes(1024LL * 1024 * 1024) == std::wstring(L"1 GB"));
    CHECK(format_bytes(1024LL * 1024 * 1024 * 2) == std::wstring(L"2 GB"));
    const long long gb = 1024LL * 1024 * 1024;
    CHECK(format_bytes(gb * 7 / 2) == std::wstring(L"3.5 GB"));
    CHECK(format_bytes(gb * 10) == std::wstring(L"10 GB"));
    CHECK(format_bytes(1024LL * 1024 * 1024 * 1024) == std::wstring(L"1024 GB"));
}

void test_identity() {
    auto has = [](const std::wstring& text, const wchar_t* needle) {
        return text.find(needle) != std::wstring::npos;
    };

    // Production (no DEV flag / no -DEV. exe name): every identity value is
    // identical to the historical one and carries no DEV marker.
    const SuiteIdentity prod = suite_identity(false);
    CHECK(std::wstring(prod.data_dir_name) == std::wstring(L"LightSuite"));
    CHECK(std::wstring(prod.mutex_name) == std::wstring(L"Local\\LightSuite.SingleInstance"));
    CHECK(std::wstring(prod.aumid) == std::wstring(L"LightSuite.LightSuite"));
    CHECK(std::wstring(prod.main_class) == std::wstring(L"LightSuite.MainWindow"));
    CHECK(std::wstring(prod.quick_class) == std::wstring(L"LightSuite.QuickPanel"));
    CHECK(std::wstring(prod.splash_class) == std::wstring(L"LightSuite.Splash"));
    CHECK(std::wstring(prod.dock_class) == std::wstring(L"LightSuite.SuiteDock"));
    CHECK(std::wstring(prod.dock_mutex_name) == std::wstring(L"Local\\LightSuite.DockHost"));
    CHECK(std::wstring(prod.quick_title) == std::wstring(L"LightSuite"));
    CHECK(std::wstring(prod.tray_tip_base) == std::wstring(L"LightSuite"));
    CHECK(prod.window_title == std::wstring(L"LightSuite v" LIGHTSUITE_VERSION_WIDE));
    CHECK(prod.version_label == std::wstring(L"LightSuite v" LIGHTSUITE_VERSION_WIDE));
    CHECK(!has(prod.window_title, L"DEV") && !has(std::wstring(prod.data_dir_name), L"-DEV"));
    CHECK(!has(std::wstring(prod.mutex_name), L"-DEV") && !has(std::wstring(prod.aumid), L"-DEV"));
    CHECK(!has(std::wstring(prod.main_class), L"-DEV") && !has(std::wstring(prod.quick_class), L"-DEV") &&
          !has(std::wstring(prod.splash_class), L"-DEV"));

    // DEV sandbox: isolated folders/ids/classes, "(DEV)" on every caption.
    const SuiteIdentity dev = suite_identity(true);
    CHECK(std::wstring(dev.data_dir_name) == std::wstring(L"LightSuite-DEV"));
    CHECK(std::wstring(dev.data_dir_name) != std::wstring(prod.data_dir_name));
    CHECK(has(std::wstring(dev.data_dir_name), L"-DEV"));
    CHECK(std::wstring(dev.mutex_name) == std::wstring(L"Local\\LightSuite-DEV.SingleInstance"));
    CHECK(has(std::wstring(dev.mutex_name), L"LightSuite-DEV") &&
          std::wstring(dev.mutex_name) != std::wstring(prod.mutex_name));
    CHECK(std::wstring(dev.aumid) == std::wstring(L"LightSuite.LightSuite-DEV"));
    CHECK(has(std::wstring(dev.aumid), L"-DEV") && std::wstring(dev.aumid) != std::wstring(prod.aumid));
    CHECK(std::wstring(dev.main_class) == std::wstring(L"LightSuite-DEV.MainWindow"));
    CHECK(std::wstring(dev.quick_class) == std::wstring(L"LightSuite-DEV.QuickPanel"));
    CHECK(std::wstring(dev.splash_class) == std::wstring(L"LightSuite-DEV.Splash"));
    CHECK(std::wstring(dev.dock_class) == std::wstring(L"LightSuite-DEV.SuiteDock"));
    CHECK(std::wstring(dev.dock_mutex_name) == std::wstring(L"Local\\LightSuite-DEV.DockHost"));
    CHECK(std::wstring(dev.dock_mutex_name) != std::wstring(prod.dock_mutex_name));
    CHECK(has(std::wstring(dev.main_class), L"-DEV") && has(std::wstring(dev.quick_class), L"-DEV") &&
          has(std::wstring(dev.splash_class), L"-DEV"));
    CHECK(std::wstring(dev.main_class) != std::wstring(prod.main_class) &&
          std::wstring(dev.quick_class) != std::wstring(prod.quick_class) &&
          std::wstring(dev.splash_class) != std::wstring(prod.splash_class));
    CHECK(std::wstring(dev.quick_title) == std::wstring(L"LightSuite (DEV)"));
    CHECK(std::wstring(dev.tray_tip_base) == std::wstring(L"LightSuite (DEV)"));
    CHECK(dev.window_title == std::wstring(L"LightSuite v" LIGHTSUITE_VERSION_WIDE L" (DEV)"));
    CHECK(dev.version_label == std::wstring(L"LightSuite v" LIGHTSUITE_VERSION_WIDE L" (DEV)"));
    CHECK(has(dev.window_title, L"(DEV)") && has(dev.version_label, L"(DEV)"));
    CHECK(dev.window_title != prod.window_title && dev.version_label != prod.version_label);

    // Exe-name detection: any case, only the "-DEV." marker counts.
    CHECK(exe_name_is_dev(L"C:\\Apps\\LightSuite-DEV.exe"));
    CHECK(exe_name_is_dev(L"c:\\apps\\lightsuite-dev.EXE"));
    CHECK(exe_name_is_dev(L"LightSuite-DEV.exe"));
    CHECK(!exe_name_is_dev(L"LightSuite.exe"));
    CHECK(!exe_name_is_dev(L"C:\\dev\\LightSuite.exe"));
    CHECK(!exe_name_is_dev(L"LightSuite-DEV"));
    CHECK(!exe_name_is_dev(L""));
    CHECK(!exe_name_is_dev(L"C:\\Apps\\LightSuite-Developer.exe"));

    // Fail-closed DEV data-folder predicate: absolute ...\LightSuite-DEV only.
    CHECK(dev_data_dir_is_isolated(L"C:\\Users\\x\\AppData\\Local\\LightSuite-DEV"));
    CHECK(dev_data_dir_is_isolated(L"\\\\server\\share\\LightSuite-DEV"));
    CHECK(!dev_data_dir_is_isolated(L"C:\\Users\\x\\AppData\\Local\\LightSuite"));
    CHECK(!dev_data_dir_is_isolated(L"LightSuite-DEV"));
    CHECK(!dev_data_dir_is_isolated(L""));
    CHECK(!dev_data_dir_is_isolated(L"C:\\LightSuite-DEV\\nested"));
    CHECK(!dev_data_dir_is_isolated(L"relative\\LightSuite-DEV"));
    CHECK(!dev_data_dir_is_isolated(L"C:\\LightSuite-DEV.bak"));
    CHECK(!dev_data_dir_is_isolated(L"C:\\LightSuite-DEVX\\LightSuite-DEVX"));
}

void test_dock() {
    // Settings: default off, arrangement round-trip, invalid values rejected.
    CHECK(!parse_settings("").show_dock);
    CHECK(parse_settings("show_dock=1\n").show_dock);
    CHECK(kDockDefaultDockCount == 5 && kDockMaxVisible == 6);
    CHECK(parse_settings("").dock_count == kDockDefaultDockCount);
    CHECK(parse_settings("dock_count=6\n").dock_count == 6);
    CHECK(parse_settings("dock_count=7\n").dock_count == 6); // clamps to max 6
    CHECK(parse_settings("dock_count=8\n").dock_count == 5); // v0.3.13 default migrates to 5
    CHECK(parse_settings("dock_count=9\n").dock_count == 6);
    CHECK(parse_settings("dock_count=0\n").dock_count == 0);
    CHECK(parse_settings("dock_count=x\n").dock_count == kDockDefaultDockCount);
    CHECK(parse_settings("dock_count=10\n").dock_count == kDockDefaultDockCount);
    {
        Settings s;
        s.show_dock = true;
        s.dock_order[0] = 2;
        s.dock_order[2] = 0;
        s.dock_count = 6;
        const Settings round = parse_settings(serialize_settings(s));
        CHECK(round.show_dock);
        CHECK(round.dock_order[0] == 2 && round.dock_order[2] == 0);
        CHECK(round.dock_order[1] == 1 && round.dock_order[8] == 8);
        CHECK(round.dock_count == 6);
        const Settings bad = parse_settings("dock_order=0,1,2,3,4,5,6,6,8\n");
        for (int i = 0; i < kDockItemCount; ++i)
            CHECK(bad.dock_order[i] == i);
        const Settings short_order = parse_settings("dock_order=1,0,2\n");
        CHECK(short_order.dock_order[0] == 0 && short_order.dock_order[1] == 1);
        // Default settings keep the legacy serialization untouched.
        CHECK(serialize_settings(Settings{}).find("show_dock") == std::string::npos);
        CHECK(serialize_settings(Settings{}).find("dock_order") == std::string::npos);
        CHECK(serialize_settings(Settings{}).find("dock_count") == std::string::npos);
        CHECK(serialize_settings(Settings{}).find("dock_background") == std::string::npos);
        CHECK(serialize_settings(Settings{}).find("dock_mode") == std::string::npos);
    }

    // Dock mode: default taskbar; floating persists as dock_mode=floating.
    CHECK(parse_settings("").dock_mode == 0);
    CHECK(parse_settings("dock_mode=taskbar\n").dock_mode == 0);
    CHECK(parse_settings("dock_mode=floating\n").dock_mode == 1);
    CHECK(parse_settings("dock_mode=1\n").dock_mode == 1);
    CHECK(parse_settings("dock_mode=bogus\n").dock_mode == 0);
    {
        Settings s;
        s.dock_mode = 1;
        const Settings round = parse_settings(serialize_settings(s));
        CHECK(round.dock_mode == 1);
        CHECK(serialize_settings(s).find("dock_mode=floating") != std::string::npos);
    }

    // Dock background: default None (transparent), optional subtle/solid.
    CHECK(parse_settings("").dock_background == 0);
    CHECK(parse_settings("dock_background=none\n").dock_background == 0);
    CHECK(parse_settings("dock_background=subtle\n").dock_background == 1);
    CHECK(parse_settings("dock_background=solid\n").dock_background == 2);
    CHECK(parse_settings("dock_background=bogus\n").dock_background == 0);
    {
        Settings s;
        s.dock_background = 1;
        const Settings r1 = parse_settings(serialize_settings(s));
        CHECK(r1.dock_background == 1);
        s.dock_background = 2;
        const Settings r2 = parse_settings(serialize_settings(s));
        CHECK(r2.dock_background == 2);
    }

    // Close to tray: explicit opt-in (default off), persists, migrates alias.
    CHECK(!parse_settings("").close_to_tray);
    CHECK(parse_settings("close_to_tray=1\n").close_to_tray);
    CHECK(parse_settings("close_to_tray=0\n").close_to_tray == false);
    CHECK(parse_settings("minimize_to_tray=1\n").close_to_tray);
    CHECK(serialize_settings(Settings{}).find("close_to_tray") == std::string::npos);
    {
        Settings s;
        s.close_to_tray = true;
        CHECK(parse_settings(serialize_settings(s)).close_to_tray);
    }

    // Pure animation stepping with a fake clock (dock can't regress to wall
    // clock or frame-rate dependent motion; no timer work once settled).
    {
        double hover = 0.0, overflow = 0.0;
        bool changed = false, active = false;
        dock_advance_animation(0, false, true, hover, overflow, changed, active);
        CHECK(changed && active && hover > 0.0 && hover <= 0.35);
        // 16ms fake-clock ticks settle both animations within expected frames.
        double h2 = 0.0, o2 = 0.0;
        int ticks = 0;
        for (; ticks < 60; ++ticks) {
            dock_advance_animation(16, true, true, h2, o2, changed, active);
            if (!active)
                break;
        }
        CHECK(ticks > 0 && ticks < 20);
        CHECK(h2 >= 1.0 && o2 >= 1.0);
        changed = active = true;
        dock_advance_animation(16, true, true, h2, o2, changed, active);
        CHECK(!changed && !active && h2 == 1.0 && o2 == 1.0);
        // Negative elapsed clamps to minimum step, never reverses.
        double h3 = 0.5, o3 = 0.5;
        dock_advance_animation(-50, true, true, h3, o3, changed, active);
        CHECK(changed && active && h3 > 0.5 && o3 > 0.5);
    }

    // Order helpers.
    const auto base = dock_default_order();
    CHECK(dock_order_valid(base));
    {
        auto dup = base;
        dup[3] = 2;
        CHECK(!dock_order_valid(dup));
        auto out = base;
        out[0] = kDockItemCount;
        CHECK(!dock_order_valid(out));
        const auto moved = dock_move_item(base, 2, 0);
        CHECK(moved[0] == 2 && moved[1] == 0 && moved[2] == 1 && moved[8] == 8);
        const auto tail = dock_move_item(base, 0, 8);
        CHECK(tail[0] == 1 && tail[7] == 8 && tail[8] == 0);
        CHECK(dock_move_item(base, 4, 4) == base);
        CHECK(dock_move_item(base, -1, 20) == base);
        const DockArrangement da = dock_default_arrangement();
        CHECK(da.order == base && da.dock_count == kDockDefaultDockCount);
        CHECK(dock_arrange_validate(dup, 99).dock_count == kDockMaxVisible);
        CHECK(dock_arrange_validate(dup, 4).order == base);
    }

    // 1920x1080 @ 96 DPI: taskbar-metric icons (24px), 4 icons + folder fit.
    {
        DockEnv env = DockEnv{};
        env.enabled = true;
        env.dpi = 96;
        env.icon_metric = 24;
        env.monitor = DockRect{ 0, 0, 1920, 1080 };
        env.taskbar = DockRect{ 0, 1032, 1920, 1080 };
        env.work = DockRect{ 0, 0, 1920, 1032 };
        env.taskbar_valid = true;
        env.taskbar_edge = 0;
        env.widgets_measured = true;
        env.widgets_right = 220;
        env.center_left = 760;
        env.dock_count = 4;
        const DockLayout lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Docked);
        CHECK(lay.hide_reason == DockHideReason::None);
        CHECK(lay.sizes.icon == 24);
        CHECK(lay.sizes.gap == 16);
        CHECK(lay.sizes.pad_x == 10 && lay.sizes.pad_y == 8);
        CHECK(lay.sizes.pill_h == 40 && lay.sizes.pill_h < 48);
        CHECK(lay.sizes.window_h == 47); // 31px hover icon + 2*8 pad
        CHECK(lay.sizes.hover_scale_pct == 130);
        CHECK(lay.visible_count == 4);
        CHECK(lay.folder_slot == 4 && lay.slot_count == 5);
        CHECK(lay.fit_capacity == 6); // adaptive capacity capped at 6 + folder
        CHECK(lay.width == 204); // 5*24 + 4*16 + 2*10 (40px pitch, airy taskbar rhythm)
        CHECK(lay.window.right == 752 && lay.window.left == 752 - 204); // right-aligned to center group
        CHECK(lay.window.left >= 228 && lay.window.right <= 752);
        CHECK(lay.pill.top >= env.taskbar.top && lay.pill.bottom <= env.taskbar.bottom);
        CHECK(lay.window.bottom == lay.pill.bottom && lay.window.top == lay.pill.top - 7);
        CHECK(lay.work.left == 0 && lay.work.bottom == 1032);
        for (int i = 1; i < lay.slot_count; ++i)
            CHECK(lay.slot_x[i] == lay.slot_x[i - 1] + lay.sizes.icon + lay.sizes.gap);
        CHECK(lay.slot_x[lay.slot_count - 1] + lay.sizes.icon + lay.sizes.pad_x == lay.width);
        CHECK(dock_hit_test(lay, lay.slot_x[0] + 2, lay.height - 10) == 0);
        CHECK(dock_hit_test(lay, lay.slot_x[4] + 2, lay.height - 10) == 4);
        CHECK(dock_hit_test(lay, -1, 10) == -1);
        CHECK(dock_hit_test(lay, 2, lay.height + 1) == -1);
        const DockRect rest = dock_icon_rect(lay, 1, 1.0);
        const DockRect hot = dock_icon_rect(lay, 1, 1.3);
        CHECK(dock_rect_w(rest) == 24 && dock_rect_w(hot) == 31);
        CHECK(hot.bottom == rest.bottom && hot.top < rest.top);
        CHECK(hot.top >= 0 && hot.left >= 0 && hot.right <= lay.width);
        CHECK(dock_drag_target(lay, lay.slot_x[2] + 12) == 2);
        CHECK(dock_drag_target(lay, lay.slot_x[4] + 12) == 4);
        CHECK(dock_drag_target(lay, -50) == 0);
        CHECK(dock_drag_target(lay, 100000) == lay.slot_count - 1);

        // Overflow popup: opens upward above the dock, stays on-screen.
        const DockOverflowLayout ov = compute_dock_overflow(lay, 5, 1.0);
        CHECK(ov.valid && ov.count == 5 && ov.cols == 5 && ov.rows == 1);
        CHECK(ov.icon == 24);
        CHECK(ov.panel.bottom <= lay.window.top);
        CHECK(ov.panel.left >= env.work.left + 8 && ov.panel.right <= env.work.right - 8);
        CHECK(ov.panel.top >= env.work.top + 8);
        CHECK(ov.slide_offset == 0 && ov.fade == 1.0);
        for (int i = 0; i < 5; ++i) {
            CHECK(ov.item[i].left >= ov.panel.left && ov.item[i].right <= ov.panel.right);
            CHECK(ov.item[i].top >= ov.panel.top && ov.item[i].bottom <= ov.panel.bottom);
            CHECK(dock_overflow_hit_test(ov, ov.item[i].left + 4, ov.item[i].top + 4) == i);
        }
        // Mid-animation frame: shifted down and semi-transparent.
        const DockOverflowLayout mid = compute_dock_overflow(lay, 5, 0.5);
        CHECK(mid.slide_offset > 0 && mid.fade == 0.5);
        CHECK(dock_overflow_hit_test(mid, mid.item[2].left + 4, mid.item[2].top + mid.slide_offset + 4) == 2);
        CHECK(dock_overflow_hit_test(mid, mid.item[2].left + 4, mid.item[2].top + 4) == -1);
        const DockRect union_closed = dock_paint_rect(lay, 5, 0.0);
        CHECK(union_closed.left == lay.window.left && union_closed.top == lay.window.top);
        const DockRect union_mid = dock_paint_rect(lay, 5, 0.5);
        CHECK(union_mid.top == mid.panel.top + mid.slide_offset);
        CHECK(union_mid.bottom == lay.window.bottom);
        // 9 overflow items wrap into two rows, still on-screen.
        const DockOverflowLayout big = compute_dock_overflow(lay, 9, 1.0);
        CHECK(big.cols == 5 && big.rows == 2);
        CHECK(big.panel.top >= env.work.top + 8 && big.panel.bottom <= lay.window.top);

        // Drag operations: reorder in dock, move to folder, back to dock.
        const DockArrangement d0 = dock_arrange_validate(base, 4);
        const DockArrangement reordered = dock_drop_in_dock(d0, lay, 0, 2);
        CHECK(reordered.dock_count == 4);
        CHECK(reordered.order[0] == 1 && reordered.order[2] == 0 && reordered.order[3] == 3);
        const DockArrangement to_folder = dock_drop_to_folder(d0, lay, 1);
        CHECK(to_folder.dock_count == 3);
        CHECK(to_folder.order[0] == 0 && to_folder.order[1] == 2 && to_folder.order[2] == 3);
        CHECK(to_folder.order[8] == 1);
        // Adaptive capacity (6): dropping a folder item into a 4-icon dock has
        // free room and grows the dock prefix to 5.
        const DockArrangement from_folder = dock_drop_to_dock(d0, lay, 0, 1);
        CHECK(from_folder.dock_count == 5);
        CHECK(from_folder.order[0] == 0 && from_folder.order[1] == 4 && from_folder.order[2] == 1 &&
              from_folder.order[3] == 2 && from_folder.order[4] == 3);
        // Capacity-limited slot (fit 4): full dock replaces the last visible
        // icon, which moves into the folder.
        DockEnv env_c4 = env;
        env_c4.widgets_right = 300;
        env_c4.center_left = 536; // avail 220 -> slots_fit 5 -> fit_capacity 4
        const DockLayout lay_c4 = compute_dock_layout(env_c4);
        CHECK(lay_c4.visible_count == 4 && lay_c4.fit_capacity == 4);
        const DockArrangement from_folder_full = dock_drop_to_dock(d0, lay_c4, 0, 1);
        CHECK(from_folder_full.dock_count == 4);
        CHECK(from_folder_full.order[0] == 0 && from_folder_full.order[1] == 4 &&
              from_folder_full.order[2] == 1 && from_folder_full.order[3] == 2 &&
              from_folder_full.order[4] == 3);
        // Max-selectable arrangement (6 visible + 3 overflow) moved to slot 1:
        // old slot 5 shifts into overflow, count stays 6.
        const DockArrangement d6 = dock_arrange_validate(base, 6);
        DockEnv env6 = env;
        env6.dock_count = 6;
        const DockLayout lay6 = compute_dock_layout(env6);
        CHECK(lay6.visible_count == 6 && lay6.fit_capacity == 6);
        CHECK(lay6.width == 284); // 7 slots: 7*24 + 6*16 + 2*10
        const DockArrangement full6 = dock_drop_to_dock(d6, lay6, 0, 1);
        CHECK(full6.dock_count == 6 && full6.order[1] == 6 && full6.order[6] == 5);
        // Overflow reorder keeps dock_count.
        const DockArrangement in_folder = dock_drop_in_overflow(d0, lay, 0, 1);
        CHECK(in_folder.dock_count == 4);
        CHECK(in_folder.order[4] == 5 && in_folder.order[5] == 4);
        // Dock with free room (3 assigned, capacity 6): folder item appends.
        DockEnv env3 = env;
        env3.dock_count = 3;
        const DockLayout lay3 = compute_dock_layout(env3);
        CHECK(lay3.visible_count == 3 && lay3.fit_capacity == 6);
        const DockArrangement d3 = dock_arrange_validate(base, 3);
        const DockArrangement appended = dock_drop_to_dock(d3, lay3, 0, 2);
        CHECK(appended.dock_count == 4);
        CHECK(appended.order[2] == 3 && appended.order[3] == 2);
        // Overflow reorder crossing the dock-assignment boundary updates count.
        const DockArrangement d5 = dock_arrange_validate(base, 5);
        const DockArrangement crossed = dock_drop_in_overflow(d5, lay3, 0, 2);
        CHECK(crossed.dock_count == 4);
        CHECK(crossed.order[2] == 2 && crossed.order[3] == 4 && crossed.order[5] == 3);
        // Menu move-to-dock with free room appends, full dock replaces last.
        const DockArrangement menu_app = dock_toggle_folder(d3, lay3, true, 0);
        CHECK(menu_app.dock_count == 4 && menu_app.order[3] == 3);
        const DockArrangement menu_repl = dock_toggle_folder(d0, lay_c4, true, 0);
        CHECK(menu_repl.dock_count == 4 && menu_repl.order[3] == 4 && menu_repl.order[4] == 3);
        const DockArrangement menu_fold = dock_toggle_folder(d0, lay_c4, false, 1);
        CHECK(menu_fold.dock_count == 3 && menu_fold.order[8] == 1);
    }

    // Resolution/DPI sweep with the native small-icon metric.
    auto env_for = [](int w, int h, int dpi, int tb_h, int widgets_right, int center_left,
                      int dock_count) {
        DockEnv env = DockEnv{};
        env.enabled = true;
        env.dpi = dpi;
        env.icon_metric = 24 * dpi / 96;
        env.monitor = DockRect{ 0, 0, w, h };
        env.taskbar = DockRect{ 0, h - tb_h, w, h };
        env.work = DockRect{ 0, 0, w, h - tb_h };
        env.taskbar_valid = true;
        env.taskbar_edge = 0;
        env.widgets_measured = true;
        env.widgets_right = widgets_right;
        env.center_left = center_left;
        env.dock_count = dock_count;
        return env;
    };
    {
        const DockLayout qhd = compute_dock_layout(env_for(2560, 1440, 96, 48, 220, 1080, 6));
        CHECK(qhd.placement == DockPlacement::Docked);
        CHECK(qhd.sizes.icon == 24 && qhd.visible_count == 6 && qhd.fit_capacity == 6);
        CHECK(qhd.window.right == 1072 && qhd.window.left == 1072 - qhd.width);
        CHECK(qhd.window.left >= 228 && qhd.window.right <= 1072);
        CHECK(qhd.width == 284); // 7 slots: 7*24 + 6*16 + 2*10
        const DockLayout qhd125 = compute_dock_layout(env_for(2560, 1440, 120, 60, 275, 1030, 6));
        CHECK(qhd125.placement == DockPlacement::Docked);
        CHECK(qhd125.sizes.icon == 30 && qhd125.visible_count == 6 && qhd125.fit_capacity == 6);
        CHECK(dock_rect_h(qhd125.pill) == 50 && dock_rect_h(qhd125.pill) <= 60);
        CHECK(qhd125.window.right == 1020 && qhd125.window.left == 1020 - qhd125.width);
        CHECK(qhd125.window.left >= 285 && qhd125.window.right <= 1020);
        CHECK(qhd125.width == 356);
        const DockLayout uhd = compute_dock_layout(env_for(3840, 2160, 192, 96, 440, 1520, 6));
        CHECK(uhd.placement == DockPlacement::Docked);
        CHECK(uhd.sizes.icon == 48 && uhd.visible_count == 6 && uhd.fit_capacity == 6);
        CHECK(uhd.width == 568); // 7*48 + 6*32 + 2*20
        CHECK(uhd.window.right == 1504 && uhd.window.left == 1504 - uhd.width);
        CHECK(uhd.window.left >= 456 && uhd.window.right <= 1504);
        CHECK(uhd.window.bottom <= 2160 && uhd.pill.top >= 2064);
        // 1920x1080 @96: default 5 icons + folder right-aligned; selectable
        // 1..6 all fit, >6 settings clamp to max 6.
        const DockLayout fhd5 = compute_dock_layout(env_for(1920, 1080, 96, 48, 220, 760, 5));
        CHECK(fhd5.visible_count == 5 && fhd5.fit_capacity == 6);
        CHECK(fhd5.width == 244 && fhd5.window.right == 752 && fhd5.window.left == 508);
        CHECK(kDockItemCount - fhd5.visible_count == 4);
        for (int c = 1; c <= kDockMaxVisible; ++c) {
            const DockLayout lc = compute_dock_layout(env_for(1920, 1080, 96, 48, 220, 760, c));
            CHECK(lc.visible_count == c && lc.fit_capacity == 6);
            CHECK(lc.width == (c + 1) * 24 + c * 16 + 20);
            CHECK(lc.window.right == 752 && lc.window.left == 752 - lc.width);
            CHECK(lc.window.left >= 228 && lc.window.right <= 752);
            CHECK(kDockItemCount - lc.visible_count >= 3);
        }
        const DockLayout clamped = compute_dock_layout(env_for(1920, 1080, 96, 48, 220, 760, 8));
        CHECK(clamped.visible_count == 6 && clamped.fit_capacity == 6 && clamped.window.right == 752);
        // 1366x768 notebook at 100/125/150%: capacity adapts/caps at <=6.
        for (int dpi : { 96, 120, 144 }) {
            const int tb_h = 48 * dpi / 96;
            const int margin = (8 * dpi + 48) / 96;
            const int widgets_right = 170 * dpi / 96;
            const int center_left = 533;
            DockEnv env = env_for(1366, 768, dpi, tb_h, widgets_right, center_left, 6);
            const DockLayout lay = compute_dock_layout(env);
            CHECK(lay.placement == DockPlacement::Docked);
            CHECK(lay.sizes.icon == 24 * dpi / 96);
            if (dpi == 96) {
                CHECK(lay.visible_count == 6 && lay.fit_capacity == 6);
                CHECK(lay.width == 284);
            } else if (dpi == 120) {
                CHECK(lay.visible_count == 4 && lay.fit_capacity == 4);
                CHECK(lay.width == 256);
            } else {
                CHECK(lay.visible_count == 3 && lay.fit_capacity == 3);
                CHECK(lay.width == 246);
            }
            CHECK(lay.window.right == center_left - margin);
            CHECK(lay.window.left == lay.window.right - lay.width);
            CHECK(lay.window.left >= std::max(widgets_right, env.taskbar.left) + margin);
            CHECK(lay.window.right <= center_left - margin);
            CHECK(lay.pill.top >= env.taskbar.top && lay.pill.bottom <= env.taskbar.bottom);
        }
        // Narrow slot: only 2 icons fit beside the folder with the airy pitch.
        DockEnv narrow = env_for(1920, 1080, 96, 48, 300, 466, 4); // avail 150
        const DockLayout lay3v = compute_dock_layout(narrow);
        CHECK(lay3v.placement == DockPlacement::Docked);
        CHECK(lay3v.visible_count == 2 && lay3v.folder_slot == 2);
        CHECK(lay3v.fit_capacity == 2);
        CHECK(lay3v.width == 124); // 3 slots: 3*24 + 2*16 + 20
        CHECK(lay3v.window.right == 458 && lay3v.window.left == 334);
        CHECK(lay3v.window.left >= 308 && lay3v.window.right <= 458);
        // User asks for only 2 dock icons: folder holds 7.
        DockEnv two = env_for(1920, 1080, 96, 48, 220, 760, 2);
        const DockLayout lay_two = compute_dock_layout(two);
        CHECK(lay_two.visible_count == 2);
        CHECK(lay_two.width == 3 * 24 + 2 * 16 + 20);
        // All dock items moved to the folder: folder button only.
        DockEnv zero = env_for(1920, 1080, 96, 48, 220, 760, 0);
        const DockLayout lay_zero = compute_dock_layout(zero);
        CHECK(lay_zero.placement == DockPlacement::Docked);
        CHECK(lay_zero.visible_count == 0 && lay_zero.folder_slot == 0 && lay_zero.slot_count == 1);
        CHECK(lay_zero.width == 44); // folder only: 24 + 2*10
        // Max 6 visible at 1080p: 3 remaining items stay in the overflow.
        DockEnv many = env_for(1920, 1080, 96, 48, 220, 760, 8);
        const DockLayout lay_many = compute_dock_layout(many);
        CHECK(lay_many.visible_count == 6 && kDockItemCount - lay_many.visible_count == 3);
        // Narrow free slot limits capacity: assigned 6 but only 4 fit, so the
        // overflow holds the other 5 items.
        DockEnv limited = env_for(1920, 1080, 96, 48, 300, 536, 6); // avail 220
        const DockLayout lay_limited = compute_dock_layout(limited);
        CHECK(lay_limited.visible_count == 4 && lay_limited.fit_capacity == 4);
        CHECK(kDockItemCount - lay_limited.visible_count == 5);
        CHECK(lay_limited.window.right == 528);
        CHECK(lay_limited.window.left >= 308 && lay_limited.window.right <= 528);
        // Slot too narrow for even one icon + folder -> floating fallback
        // anchored above the system tray (bottom-right of the work area).
        DockEnv tiny_slot = env_for(1920, 1080, 96, 48, 300, 350, 4); // avail 34 < 42
        const DockLayout lay_float = compute_dock_layout(tiny_slot);
        CHECK(lay_float.placement == DockPlacement::Floating);
        CHECK(lay_float.visible_count == 4);
        CHECK(lay_float.window.right == 1920 - 8 && lay_float.window.left == 1920 - 8 - 204);
        CHECK(lay_float.window.bottom == lay_float.work.bottom - 8);
        CHECK(lay_float.window.right <= 1920 - 8);
    }

    // Docked-right placement across free-gap sizes, adaptive capacity,
    // floating bottom-right fallback and return to docked when space returns.
    {
        const DockEnv few = env_for(1920, 1080, 96, 48, 220, 760, 5);
        const DockLayout few_lay = compute_dock_layout(few);
        CHECK(few_lay.placement == DockPlacement::Docked && few_lay.visible_count == 5 &&
              few_lay.width == 244 && few_lay.window.right == 752 && few_lay.window.left == 508);
        DockEnv many = few;
        many.center_left = 430; // many centered taskbar icons shrink the free gap
        const DockLayout many_lay = compute_dock_layout(many);
        CHECK(many_lay.placement == DockPlacement::Docked && many_lay.visible_count == 3 &&
              many_lay.width == 164 && many_lay.window.right == 422 && many_lay.window.left == 258);
        CHECK(kDockItemCount - many_lay.visible_count == 6);
        DockEnv one = few;
        one.center_left = 340; // fits exactly 1 icon + folder
        const DockLayout one_lay = compute_dock_layout(one);
        CHECK(one_lay.placement == DockPlacement::Docked && one_lay.visible_count == 1 &&
              one_lay.width == 84 && one_lay.window.right == 332 && one_lay.window.left == 248);
        DockEnv tiny = few;
        tiny.center_left = 300; // < 1 icon + folder -> floating bottom-right
        const DockLayout fl = compute_dock_layout(tiny);
        CHECK(fl.placement == DockPlacement::Floating && fl.visible_count == 5 && fl.width == 244);
        CHECK(fl.window.right == 1912 && fl.window.left == 1668 && fl.window.top == 977 &&
              fl.window.bottom == 1024);
        DockEnv fl6 = tiny;
        fl6.dock_count = 6;
        const DockLayout fl6_lay = compute_dock_layout(fl6);
        CHECK(fl6_lay.placement == DockPlacement::Floating && fl6_lay.visible_count == 6 &&
              fl6_lay.width == 284 && fl6_lay.window.right == 1912 && fl6_lay.window.left == 1628);
        // Left-aligned taskbar / no free left gap -> floating bottom-right.
        DockEnv left = few;
        left.widgets_right = 0;
        left.center_left = 60;
        const DockLayout left_lay = compute_dock_layout(left);
        CHECK(left_lay.placement == DockPlacement::Floating && left_lay.window.right == 1912);
        // Space frees up again -> docked right-aligned again.
        const DockLayout back_lay = compute_dock_layout(few);
        CHECK(back_lay.placement == DockPlacement::Docked && back_lay.window.right == 752);
        // Z-order layers: docked uses the taskbar topmost band; floating uses
        // the non-topmost desktop layer (normal app windows cover it naturally,
        // no foreground/intersection hide rule). Fullscreen/taskbar-hidden rules
        // still hide both placements.
        CHECK(dock_uses_topmost_layer(DockPlacement::Docked));
        CHECK(!dock_uses_topmost_layer(DockPlacement::Floating));
        CHECK(!dock_uses_topmost_layer(DockPlacement::Hidden));
        CHECK(compute_dock_layout(tiny).placement == DockPlacement::Floating);
        DockEnv docked_fs = few;
        docked_fs.fullscreen = true;
        CHECK(compute_dock_layout(docked_fs).hide_reason == DockHideReason::Fullscreen);
        DockEnv float_mode = few;
        float_mode.dock_mode = static_cast<int>(DockMode::Floating);
        const DockLayout fm = compute_dock_layout(float_mode);
        CHECK(fm.placement == DockPlacement::Floating && fm.visible_count == 5 &&
              fm.window.right == 1912 && fm.window.left == 1668 && fm.window.bottom == 1024);
        CHECK(!dock_uses_topmost_layer(fm.placement));
        // Floating still hides for fullscreen/borderless monitor cover and
        // hidden/auto-hidden taskbar, then returns on exposed desktop.
        DockEnv fl_fs = float_mode;
        fl_fs.fullscreen = true;
        CHECK(compute_dock_layout(fl_fs).hide_reason == DockHideReason::Fullscreen);
        DockEnv fl_tb = float_mode;
        fl_tb.taskbar_visible = false;
        CHECK(compute_dock_layout(fl_tb).hide_reason == DockHideReason::TaskbarNotVisible);
        fl_tb.taskbar_auto_hide = true;
        CHECK(compute_dock_layout(fl_tb).hide_reason == DockHideReason::AutoHideTaskbar);
        DockEnv fl_back = float_mode;
        CHECK(compute_dock_layout(fl_back).placement == DockPlacement::Floating);
        DockEnv tab_mode = tiny;
        tab_mode.dock_mode = static_cast<int>(DockMode::Taskbar);
        CHECK(compute_dock_layout(tab_mode).placement == DockPlacement::Floating);
        DockEnv tab_room = few;
        tab_room.dock_mode = static_cast<int>(DockMode::Taskbar);
        CHECK(compute_dock_layout(tab_room).placement == DockPlacement::Docked);
        CHECK(dock_uses_topmost_layer(compute_dock_layout(tab_room).placement));
        // Repeated Taskbar -> Floating -> Taskbar switches keep the expected
        // placement/layer in both directions (space is sufficient here).
        for (int round = 0; round < 3; ++round) {
            DockEnv sw = few;
            sw.dock_mode = static_cast<int>(DockMode::Floating);
            const DockLayout fl_sw = compute_dock_layout(sw);
            CHECK(fl_sw.placement == DockPlacement::Floating && fl_sw.window.right == 1912 &&
                  !dock_uses_topmost_layer(fl_sw.placement));
            sw.dock_mode = static_cast<int>(DockMode::Taskbar);
            const DockLayout tb_sw = compute_dock_layout(sw);
            CHECK(tb_sw.placement == DockPlacement::Docked && tb_sw.window.right == 752 &&
                  dock_uses_topmost_layer(tb_sw.placement));
        }
    }

    // Fullscreen foreground, auto-hide taskbar, disabled and no-space.
    {
        DockEnv env = env_for(1920, 1080, 96, 48, 220, 760, 4);
        env.fullscreen = true;
        DockLayout lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Hidden);
        CHECK(lay.hide_reason == DockHideReason::Fullscreen);
        CHECK(lay.width == 0 && lay.height == 0);
        env = env_for(1920, 1080, 96, 48, 220, 760, 4);
        env.taskbar_auto_hide = true;
        env.taskbar_visible = false;
        lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Hidden);
        CHECK(lay.hide_reason == DockHideReason::AutoHideTaskbar);
        env = env_for(1920, 1080, 96, 48, 220, 760, 4);
        env.enabled = false;
        lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Hidden);
        CHECK(lay.hide_reason == DockHideReason::Disabled);
        env = env_for(120, 80, 96, 48, 0, 20, 4);
        env.work = DockRect{ 0, 0, 34, 32 };
        lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Hidden);
        CHECK(lay.hide_reason == DockHideReason::NoSpace);
    }

    // Taskbar visibility + foreground coverage rules (structural, no game names).
    {
        const DockRect monitor{ 0, 0, 1920, 1080 };
        const DockRect taskbar{ 0, 1032, 1920, 1080 };
        const DockRect work_max{ 0, 0, 1920, 1032 };
        const DockRect normal{ 100, 100, 1100, 700 };
        const DockRect borderless{ 0, 0, 1920, 1080 };
        const DockRect topmost_game{ 0, 0, 1920, 1080 };
        CHECK(dock_taskbar_is_visible(true, true, false, taskbar, monitor));
        CHECK(!dock_taskbar_is_visible(false, true, false, taskbar, monitor));
        CHECK(!dock_taskbar_is_visible(true, false, false, taskbar, monitor));
        // An active shell overlay (Start/Search/taskbar flyout) keeps the
        // taskbar visually present even if Shell_TrayWnd is transiently hidden
        // or restyled; an auto-hidden off-screen taskbar still hides.
        CHECK(dock_taskbar_is_visible(true, true, false, taskbar, monitor, true));
        CHECK(dock_taskbar_is_visible(true, false, false, taskbar, monitor, true));
        CHECK(!dock_taskbar_is_visible(true, false, true, DockRect{ 0, 1080, 1920, 1120 },
                                       monitor, true));
        // QUNS + geometry fullscreen decision: Start/Search (QUNS_APP) and
        // locked/screensaver never hide; D3D fullscreen hides; other apps hide
        // only when their foreground window covers the whole monitor.
        CHECK(dock_quns_is_shell_overlay_state(kDockQunsApp));
        CHECK(!dock_quns_is_shell_overlay_state(kDockQunsBusy));
        CHECK(!dock_fullscreen_should_hide(true, true, kDockQunsBusy));
        CHECK(!dock_fullscreen_should_hide(true, false, kDockQunsApp));
        CHECK(!dock_fullscreen_should_hide(true, false, kDockQunsNotPresent));
        CHECK(dock_fullscreen_should_hide(true, false, kDockQunsBusy));
        CHECK(dock_fullscreen_should_hide(true, false, kDockQunsAcceptsNotifications));
        CHECK(dock_fullscreen_should_hide(false, false, kDockQunsRunningD3dFullScreen));
        CHECK(!dock_fullscreen_should_hide(false, false, kDockQunsBusy));
        CHECK(dock_fullscreen_should_hide(true, false, kDockQunsRunningD3dFullScreen));
        // Fullscreen latch: stays hidden across shell blips while the latched
        // fullscreen window covers; releases for normal foreground/no cover.
        CHECK(dock_fullscreen_latch_holds(true, true, false, false));
        CHECK(dock_fullscreen_latch_holds(true, false, true, false));
        CHECK(dock_fullscreen_latch_holds(true, false, false, true));
        CHECK(!dock_fullscreen_latch_holds(true, false, false, false));
        CHECK(!dock_fullscreen_latch_holds(false, false, true, false));
        // Auto-hide against the taskbar's actual window rect: fully off-monitor
        // and a thin slid-away sliver both hide; revealed/hovered shows.
        const DockRect auto_hidden{ 0, 1080, 1920, 1120 };
        const DockRect auto_sliver{ 0, 1074, 1920, 1122 };
        CHECK(!dock_taskbar_is_visible(true, true, true, auto_hidden, monitor));
        CHECK(!dock_taskbar_is_visible(true, true, true, auto_sliver, monitor));
        CHECK(dock_taskbar_is_visible(true, true, true, taskbar, monitor));

        // Only a genuine full-monitor foreground app hides the dock.
        CHECK(dock_window_hides_dock(true, false, false, false, false, borderless, monitor));
        CHECK(dock_window_hides_dock(true, false, false, false, false, topmost_game, monitor));
        // Larger-than-monitor borderless window covers the entire monitor.
        CHECK(dock_window_hides_dock(true, false, false, false, false,
                                     DockRect{ -10, -10, 1930, 1090 }, monitor));
        // A window covering only the taskbar strip (not the monitor) or a
        // normal maximized window respecting the work area keeps the dock.
        const DockRect taskbar_only{ 0, 1032, 1920, 1080 };
        CHECK(!dock_window_hides_dock(true, false, false, false, false, taskbar_only, monitor));
        CHECK(!dock_window_hides_dock(true, false, false, false, false, normal, monitor));
        CHECK(!dock_window_hides_dock(true, false, false, false, false, work_max, monitor));
        CHECK(!dock_window_hides_dock(false, false, false, false, false, borderless, monitor));
        CHECK(!dock_window_hides_dock(true, true, false, false, false, borderless, monitor));
        CHECK(!dock_window_hides_dock(true, false, true, false, false, borderless, monitor));
        CHECK(!dock_window_hides_dock(true, false, false, true, false, borderless, monitor));
        CHECK(!dock_window_hides_dock(true, false, false, false, true, borderless, monitor));
        // Shell overlays (taskbar/Start/Search/tray/menus/Task View) are
        // classified structurally and never hide the dock.
        CHECK(dock_class_is_shell_overlay(L"Shell_TrayWnd"));
        CHECK(dock_class_is_shell_overlay(L"Shell_SecondaryTrayWnd"));
        CHECK(dock_class_is_shell_overlay(L"#32768"));
        CHECK(dock_class_is_shell_overlay(L"Windows.UI.Core.CoreWindow"));
        CHECK(dock_class_is_shell_overlay(L"XamlExplorerHostIslandWindow"));
        CHECK(dock_class_is_shell_overlay(L"MultitaskingViewFrame"));
        CHECK(dock_class_is_shell_overlay(L"Progman"));
        CHECK(dock_class_is_shell_overlay(L"WorkerW"));
        CHECK(dock_class_is_shell_overlay(L"StartMenuExperienceHost"));
        CHECK(dock_class_is_shell_overlay(L"NotifyIconOverflowWindow"));
        CHECK(dock_class_is_shell_overlay(L"TopLevelWindowForOverflowXamlIsland"));
        CHECK(dock_class_is_shell_overlay(L"Windows.UI.Composition.DesktopWindowContentBridge"));
        CHECK(dock_class_is_shell_overlay(L"SHELLDLL_DefView"));
        CHECK(!dock_class_is_shell_overlay(L"UnityWndClass"));
        CHECK(!dock_class_is_shell_overlay(L"Chrome_WidgetWin_1"));
        CHECK(!dock_class_is_shell_overlay(nullptr));

        // Dock-host lifecycle: helper spawns iff enabled (never in DEV), stops
        // iff disabled and running; command line quotes path and selects DEV.
        CHECK(dock_host_action(false, false, false) == DockHostAction::None);
        CHECK(dock_host_action(true, false, false) == DockHostAction::Start);
        CHECK(dock_host_action(true, false, true) == DockHostAction::None);
        CHECK(dock_host_action(false, false, true) == DockHostAction::Stop);
        CHECK(dock_host_action(true, true, false) == DockHostAction::None);
        CHECK(dock_host_action(false, true, false) == DockHostAction::None);
        CHECK(dock_host_action(false, true, true) == DockHostAction::Stop);
        CHECK(dock_host_command_line(L"C:\\Program Files\\LightSuite\\LightSuite.exe", false) ==
              std::wstring(L"\"C:\\Program Files\\LightSuite\\LightSuite.exe\" --dock-host"));
        CHECK(dock_host_command_line(L"C:\\x\\LightSuite-DEV.exe", true) ==
              std::wstring(L"\"C:\\x\\LightSuite-DEV.exe\" --dock-host --dev"));
        CHECK(dock_host_command_line(L"", false).empty());

        // Layout hides for taskbar hidden/auto-hide, shows when taskbar returns.
        DockEnv hidden_tb = env_for(1920, 1080, 96, 48, 220, 760, 4);
        hidden_tb.taskbar_visible = false;
        CHECK(compute_dock_layout(hidden_tb).hide_reason == DockHideReason::TaskbarNotVisible);
        hidden_tb.taskbar_auto_hide = true;
        CHECK(compute_dock_layout(hidden_tb).hide_reason == DockHideReason::AutoHideTaskbar);
        hidden_tb.taskbar_visible = true;
        CHECK(compute_dock_layout(hidden_tb).placement == DockPlacement::Docked);
        DockEnv game = env_for(1920, 1080, 96, 48, 220, 760, 4);
        game.fullscreen = true;
        CHECK(compute_dock_layout(game).hide_reason == DockHideReason::Fullscreen);
        DockEnv desktop = env_for(1920, 1080, 96, 48, 220, 760, 4);
        CHECK(compute_dock_layout(stabilize_dock_env(desktop, &game)).placement == DockPlacement::Docked);
    }

        // Fullscreen decision + transient taskbar stabilization.
    {
        DockEnv good = env_for(1920, 1080, 96, 48, 220, 760, 4);
        // State sequence: normal -> Start shell overlay -> back -> Show desktop
        // (desktop raised/foreground) -> back. Shell overlays/desk peek keep the
        // same visible docked/floating placement (no hide/show blink); a real
        // fullscreen app still hides both.
        const DockLayout base_tb = compute_dock_layout(good);
        CHECK(base_tb.placement == DockPlacement::Docked && base_tb.visible_count == 4);
        DockEnv shell = good;
        shell.shell_overlay = true;
        const DockLayout shell_tb = compute_dock_layout(shell);
        CHECK(shell_tb.placement == DockPlacement::Docked && shell_tb.visible_count == 4 &&
              shell_tb.window.left == base_tb.window.left &&
              shell_tb.window.top == base_tb.window.top);
        DockEnv peek = good;
        peek.shell_overlay = true;
        peek.desktop_active = true;
        const DockLayout peek_tb = compute_dock_layout(peek);
        CHECK(peek_tb.placement == DockPlacement::Docked && peek_tb.visible_count == 4 &&
              peek_tb.window.left == base_tb.window.left &&
              peek_tb.window.top == base_tb.window.top);
        DockEnv fmode = good;
        fmode.dock_mode = static_cast<int>(DockMode::Floating);
        const DockLayout base_fl = compute_dock_layout(fmode);
        fmode.shell_overlay = true;
        fmode.desktop_active = true;
        const DockLayout peek_fl = compute_dock_layout(fmode);
        CHECK(base_fl.placement == DockPlacement::Floating &&
              peek_fl.placement == DockPlacement::Floating &&
              peek_fl.window.left == base_fl.window.left &&
              peek_fl.window.top == base_fl.window.top);
        DockEnv fs_peek = peek;
        fs_peek.shell_overlay = false;
        fs_peek.fullscreen = true;
        CHECK(compute_dock_layout(fs_peek).hide_reason == DockHideReason::Fullscreen);
        DockEnv bad = good;
        bad.taskbar_valid = false;
        bad.taskbar = DockRect{};
        bad.work = DockRect{};
        const DockEnv held = stabilize_dock_env(bad, &good);
        CHECK(held.taskbar_valid && held.taskbar.left == good.taskbar.left &&
              held.taskbar.bottom == good.taskbar.bottom && held.work.bottom == good.work.bottom &&
              held.widgets_measured && held.center_left == good.center_left);
        CHECK(compute_dock_layout(held).placement == DockPlacement::Docked);
        DockEnv nom = good;
        nom.widgets_measured = false;
        const DockEnv kept = stabilize_dock_env(nom, &good);
        CHECK(kept.widgets_measured && kept.center_left == good.center_left);
        DockEnv moved = good;
        moved.taskbar = DockRect{ 0, 1032, 1600, 1080 };
        moved.widgets_measured = false;
        const DockEnv remeasured = stabilize_dock_env(moved, &good);
        CHECK(!remeasured.widgets_measured); // taskbar changed: do not reuse stale slot
        // Shell overlay/Show Desktop keep the proven slot even if the taskbar
        // probe momentarily changes/hides or the centered group is missing;
        // a real fullscreen app still hides.
        DockEnv overlay_bad = good;
        overlay_bad.shell_overlay = true;
        overlay_bad.desktop_active = true;
        overlay_bad.taskbar = DockRect{ 0, 1020, 1600, 1080 };
        overlay_bad.widgets_measured = false;
        overlay_bad.taskbar_visible = false;
        const DockEnv held_overlay = stabilize_dock_env(overlay_bad, &good);
        const DockLayout overlay_lay = compute_dock_layout(held_overlay);
        CHECK(held_overlay.taskbar_visible && held_overlay.widgets_measured &&
              held_overlay.center_left == good.center_left &&
              overlay_lay.placement == DockPlacement::Docked &&
              overlay_lay.window.left == compute_dock_layout(good).window.left);
        DockEnv overlay_fs = good;
        overlay_fs.desktop_active = true;
        overlay_fs.fullscreen = true;
        CHECK(compute_dock_layout(stabilize_dock_env(overlay_fs, &good)).hide_reason ==
              DockHideReason::Fullscreen);
        DockEnv fs = good;
        fs.fullscreen = true;
        CHECK(compute_dock_layout(fs).hide_reason == DockHideReason::Fullscreen);
        DockEnv back = good;
        back.fullscreen = false;
        CHECK(compute_dock_layout(stabilize_dock_env(back, &fs)).placement == DockPlacement::Docked);
        // enabled/fullscreen always come from fresh state (never sticky/auto-flipped).
        DockEnv disabled = good;
        disabled.enabled = false;
        CHECK(compute_dock_layout(disabled).hide_reason == DockHideReason::Disabled);
    }

    // Unmeasured center group -> floating bottom-right fallback (never covers
    // the centered group); overflow popup stays clamped on-screen.
    {
        DockEnv env = env_for(1920, 1080, 96, 48, 220, 760, 4);
        env.widgets_measured = false;
        const DockLayout lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Floating);
        CHECK(lay.window.right == env.work.right - 8 && lay.window.left == 1920 - 8 - 204);
        CHECK(lay.window.bottom == env.work.bottom - 8);
        const DockOverflowLayout ov = compute_dock_overflow(lay, 5, 1.0);
        CHECK(ov.panel.left >= env.work.left + 8);
        CHECK(ov.panel.right <= env.work.right - 8);
    }

    // Vertical/left taskbar: floating bottom-right of the work area.
    {
        DockEnv env = DockEnv{};
        env.enabled = true;
        env.dpi = 96;
        env.icon_metric = 24;
        env.monitor = DockRect{ 0, 0, 1920, 1080 };
        env.taskbar = DockRect{ 0, 0, 64, 1080 };
        env.work = DockRect{ 64, 0, 1920, 1080 };
        env.taskbar_valid = true;
        env.taskbar_edge = 1;
        const DockLayout lay = compute_dock_layout(env);
        CHECK(lay.placement == DockPlacement::Floating);
        CHECK(lay.window.right == 1920 - 8);
        CHECK(lay.window.left == 1920 - 8 - lay.width);
        CHECK(lay.window.bottom == 1080 - 8);
        CHECK(lay.window.top >= 0);
    }
}

void test_ui_scale() {
    CHECK(resolve_ui_dpi(96, 1920, 1040, 960, 698) == 96);
    CHECK(resolve_ui_dpi(96, 2560, 1400, 960, 698) == 129);
    CHECK(resolve_ui_dpi(96, 3840, 2120, 960, 698) == 196);
    CHECK(resolve_ui_dpi(144, 3840, 2120, 960, 698) == 196);
    CHECK(resolve_ui_dpi(96, 1280, 672, 960, 698) == 82);
    CHECK(resolve_ui_dpi(0, 1920, 1040, 960, 698) == 96);
    CHECK(resolve_ui_dpi(120, 0, 0, 960, 698) == 120);
}

} // namespace

int main() {
    test_catalog();
    test_taskmgr_release();
    test_explorer_release();
    test_compressor_release();
    test_versions();
    test_releases();
    test_assets();
    test_settings();
    test_format_bytes();
    test_identity();
    test_dock();
    test_ui_scale();

    if (g_failures != 0) {
        std::printf("TEST_FAIL %d of %d checks failed\n", g_failures, g_checks);
        return 1;
    }
    std::printf("TEST_OK %d checks\n", g_checks);
    return 0;
}
