#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "core/lightlink.h"

namespace {

int g_pass = 0;
int g_fail = 0;

void check(bool cond, const char* what)
{
    if (cond) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("FAIL %s\n", what);
    }
}

void check_str(const char* actual, const char* expected, const char* what)
{
    check(actual != nullptr && std::strcmp(actual, expected) == 0, what);
}

#define CHECK_STR(actual, expected, what) check_str((actual), (expected), (what))

struct Collector {
    std::vector<std::string> calls;
};

void on_command(const char* cmd, const char* arg, void* user)
{
    auto* c = static_cast<Collector*>(user);
    c->calls.push_back(std::string(cmd) + ":" + (arg ? arg : ""));
}

std::string local_app_data()
{
    char buf[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", buf, MAX_PATH);
    return n > 0 && n < MAX_PATH ? std::string(buf) : std::string();
}

void remove_tree_a(const std::string& dir)
{
    WIN32_FIND_DATAA fd{};
    HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (std::strcmp(fd.cFileName, ".") == 0 || std::strcmp(fd.cFileName, "..") == 0)
                continue;
            const std::string child = dir + "\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_tree_a(child);
            else
                DeleteFileA(child.c_str());
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryA(dir.c_str());
}

} // namespace

int main()
{
    // Isolate the test from the real user LightLink folder: point
    // LOCALAPPDATA at a unique temp sandbox before any lightlink_* call.
    char temp_base[MAX_PATH] = {};
    const DWORD temp_len = GetTempPathA(MAX_PATH, temp_base);
    std::string sandbox;
    if (temp_len > 0 && temp_len < MAX_PATH) {
        sandbox = std::string(temp_base) + "LightSuite-lltest-" + std::to_string(GetCurrentProcessId());
        SetEnvironmentVariableA("LOCALAPPDATA", sandbox.c_str());
    }
    const std::string key = "lltest";
    const std::string state_path = local_app_data() + "\\LightSuite\\link\\state\\" + key + ".state";
    const std::string cmd_dir = local_app_data() + "\\LightSuite\\link\\cmd\\" + key;

    // Clean any leftovers from a previous aborted run.
    DeleteFileA(state_path.c_str());
    WIN32_FIND_DATAA fd{};
    HANDLE ff = FindFirstFileA((cmd_dir + "\\*.cmd").c_str(), &fd);
    if (ff != INVALID_HANDLE_VALUE) {
        do {
            DeleteFileA((cmd_dir + "\\" + fd.cFileName).c_str());
        } while (FindNextFileA(ff, &fd));
        FindClose(ff);
    }

    const int init_ok = lightlink_init(key.c_str());
    if (!init_ok)
        std::printf("init failed: LOCALAPPDATA=%s temp=%s err=%lu\n", local_app_data().c_str(), temp_base,
                    static_cast<unsigned long>(GetLastError()));
    check(init_ok == 1, "init creates link directories");

    LightLinkState st;
    lightlink_state_clear(&st);
    lightlink_state_set(&st, "preset", "Rock & Roll");
    lightlink_state_set(&st, "multiline", "first\nsecond\r\nthird");
    lightlink_state_set_int(&st, "count", 42);
    lightlink_state_set(&st, "flag", "1");
    lightlink_state_set(&st, "Bad Key", "ignored");
    lightlink_state_set_int(&st, "count", 43); // replaces instead of duplicating
    check(lightlink_publish(key.c_str(), &st) == 1, "publish state");

    LightLinkState rd;
    check(lightlink_read_state(key.c_str(), &rd) == 1, "read state");
    CHECK_STR(lightlink_get_value(&rd, "preset"), "Rock & Roll", "string value round-trips");
    CHECK_STR(lightlink_get_value(&rd, "multiline"), "first second  third", "newlines are sanitized to spaces");
    check(lightlink_get_int(&rd, "count", -1) == 43, "int value replaces previous value");
    check(lightlink_get_bool(&rd, "flag", 0) == 1, "bool value parses");
    check(lightlink_get_bool(&rd, "missing", 1) == 1, "bool fallback");
    check(lightlink_get_int(&rd, "missing", -7) == -7, "int fallback");
    check(lightlink_get_value(&rd, "Bad Key") == nullptr, "invalid key is dropped");
    check(lightlink_get_value(&rd, "app") && std::strcmp(lightlink_get_value(&rd, "app"), key.c_str()) == 0,
          "reserved app field is written");
    check(lightlink_get_int(&rd, "version", 0) == LIGHTLINK_VERSION, "reserved version field is written");
    check(lightlink_get_int(&rd, "pid", 0) == static_cast<long long>(GetCurrentProcessId()), "reserved pid field");
    check(lightlink_get_int(&rd, "updated", 0) > 1600000000000LL, "updated timestamp is unix ms");

    Collector collector;
    check(lightlink_send_command(key.c_str(), "alpha", "first arg") == 1, "send first command");
    check(lightlink_send_command(key.c_str(), "beta", nullptr) == 1, "send second command");
    check(lightlink_send_command(key.c_str(), "bad cmd", "x") == 0, "invalid command name rejected");
    check(lightlink_send_command("Bad Key", "alpha", "x") == 0, "invalid app key rejected");
    const int delivered = lightlink_poll_commands(key.c_str(), on_command, &collector);
    check(delivered == 2, "two commands delivered");
    check(collector.calls.size() == 2 && collector.calls[0] == "alpha:first arg", "first command in order");
    check(collector.calls.size() == 2 && collector.calls[1] == "beta:", "second command in order (empty arg)");
    check(lightlink_poll_commands(key.c_str(), on_command, &collector) == 0, "mailbox is drained");

    check(lightlink_read_state("llmissing", &rd) == 0, "unknown app has no state");
    check(lightlink_read_state("Bad Key", &rd) == 0, "invalid app key has no state");

    DeleteFileA(state_path.c_str());
    DeleteFileA((state_path + ".tmp" + std::to_string(GetCurrentProcessId())).c_str());
    {
        WIN32_FIND_DATAA d{};
        HANDLE h = FindFirstFileA((cmd_dir + "\\*.tmp").c_str(), &d);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                DeleteFileA((cmd_dir + "\\" + d.cFileName).c_str());
            } while (FindNextFileA(h, &d));
            FindClose(h);
        }
    }
    RemoveDirectoryA(cmd_dir.c_str());
    RemoveDirectoryA((local_app_data() + "\\LightSuite\\link\\cmd").c_str());
    if (!sandbox.empty())
        remove_tree_a(sandbox);

    if (g_fail == 0) {
        std::printf("LIGHTLINK_TEST_OK %d checks\n", g_pass);
        return 0;
    }
    std::printf("LIGHTLINK_TEST_FAIL %d passed, %d failed\n", g_pass, g_fail);
    return 1;
}
