#include "core/catalog.h"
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
    test_ui_scale();

    if (g_failures != 0) {
        std::printf("TEST_FAIL %d of %d checks failed\n", g_failures, g_checks);
        return 1;
    }
    std::printf("TEST_OK %d checks\n", g_checks);
    return 0;
}
