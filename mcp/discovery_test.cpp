// discovery_test.cpp - a signed-in Bentrix is found with no argument (F-1, 2026-12-03): the pointer at the well-known folder names
// the account's folder; current_agents_dir follows it only while its process lives and the folder holds an endpoint file.
//
//   g++ -std=c++17 -I sdk/cpp/mcp sdk/cpp/mcp/discovery_test.cpp -o /tmp/discovery_test -ldl && /tmp/discovery_test
//
// The checks of a key for another computer ("bxr_...") run on POSIX when BENTRIX_FFI_DIR names a folder holding a libbentrix.so that answers the link's two doors; sdk/c/linkstub.c is such a stand-in:
//   cc -fPIC -shared sdk/c/linkstub.c -o /tmp/bxstub/libbentrix.so && BENTRIX_FFI_DIR=/tmp/bxstub BX_STUB_LOG=/tmp/bxstub/log /tmp/discovery_test
// **They are written for that stand-in and its fake key, not for a real library** (a real libbentrix refuses the key: `PairingRefused`), so CTest runs this test with the stand-in built
// beside it and its own environment naming it (sdk/cpp/CMakeLists.txt): the BENTRIX_FFI_DIR a developer has set is overridden for this test, and where the stand-in cannot be built
// the variable is emptied and the checks say they were not run.
//
// Mutation: current_agents_dir returning its argument -> the second check red. And the test's environment left to the caller's BENTRIX_FFI_DIR (the property taken out of CMakeLists.txt)
// with a real libbentrix named -> the checks of a key for another computer red.
#include <cstdio>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#include <process.h>
#define BX_GETPID _getpid
#else
#include <unistd.h>
#define BX_GETPID getpid
#endif

#include "bentrix_mcp.hpp"

namespace fs = std::filesystem;
using namespace bentrix::mcp;

static int failed = 0;
#define CHECK(c, what)                          \
    do {                                        \
        if (!(c)) {                             \
            std::printf("FAIL: %s\n", what);    \
            failed++;                           \
        }                                       \
    } while (0)

static void put(const fs::path &p, const std::string &text) {
    std::ofstream f(p, std::ios::binary);
    f << text;
}

int main() {
    fs::path d = fs::temp_directory_path() / ("bx-cpp-disc-" + std::to_string(BX_GETPID()));
    fs::remove_all(d);
    fs::path well_known = d / "BENTRIX" / "agents";
    fs::path account = d / "BENTRIX" / "workspace" / "accounts" / "c2474b6b928b71f5" / "agents";
    fs::create_directories(well_known);
    fs::create_directories(account);
    const std::string wk = well_known.generic_string(), acc = account.generic_string();
    const fs::path pointer = well_known / "agents-folder.json";
    put(pointer, "{\"folder\":\"" + acc + "\",\"pid\":" + std::to_string(BX_GETPID()) + "}");
    CHECK(current_agents_dir(wk) == wk, "the folder holds no endpoint file");
    put(account / "endpoint.json", "{}");
    CHECK(current_agents_dir(wk) == acc, "the pointer was not followed");
    put(pointer, "not json");
    CHECK(current_agents_dir(wk) == wk, "a pointer that does not read");
    fs::remove(pointer);
    CHECK(current_agents_dir(wk) == wk, "no pointer");
    // A key is the bearer and pairs with nothing: with an endpoint file and NO local.secret, discover answers the key as the token. An explicit key wins over the
    // environment, a blank one is none (and then it pairs, and there is no secret here).
    //
    // Mutation: discover pairing though it holds a key -> these checks red (it throws for the missing local.secret).
    {
        fs::path folder = d / "keyed";
        fs::create_directories(folder);
        put(folder / "endpoint.json", "{\"url\":\"http://127.0.0.1:1/mcp\",\"pid\":" + std::to_string(BX_GETPID()) + "}");
        const std::string f = folder.generic_string();
        const std::string key = "bxk_7_" + std::string(43, 'A');
#ifdef _WIN32
        _putenv("BENTRIX_AGENT_KEY=bxk_env");
#else
        setenv("BENTRIX_AGENT_KEY", "bxk_env", 1);
#endif
        auto [url, token] = discover(f, "", "");
        CHECK(url == "http://127.0.0.1:1/mcp" && token == "bxk_env", "the environment's key was not the token");
        CHECK(discover(f, "", key).second == key, "an explicit key did not win over the environment");
#ifdef _WIN32
        _putenv("BENTRIX_AGENT_KEY=   ");
#else
        setenv("BENTRIX_AGENT_KEY", "   ", 1);
#endif
        bool threw = false;
        try {
            discover(f, "", "");
        } catch (const std::exception &) {
            threw = true;
        }
        CHECK(threw, "a blank key paired (it should have asked for the missing local.secret)");
    }
#ifndef _WIN32
    // A key for another computer goes to the engine library's link and never becomes a bearer: there is no application on this computer here (no endpoint file), and the door the library answers is what comes back.
    //
    // Mutation: discover reading the endpoint before it looks at the key's kind -> the first check red (NotRunning).
    if (const char *dir = std::getenv("BENTRIX_FFI_DIR"); dir && *dir) {
        // The stand-in's log is this run's own: the check below counts what it was told twice.
        if (const char *log = std::getenv("BX_STUB_LOG")) {
            std::error_code ignored;
            fs::remove(log, ignored);
        }
        const std::string rk = "bxr_" + std::string(135, 'A');
        setenv("BENTRIX_AGENT_KEY", "", 1);
        auto door = discover((d / "nowhere").generic_string(), "", "  " + rk);
        CHECK(door.first == "http://127.0.0.1:9/mcp" && door.second == "door-token", "a key for another computer was not carried by the link");
        setenv("BENTRIX_AGENT_KEY", rk.c_str(), 1);
        auto env_door = discover((d / "nowhere").generic_string(), "", "");
        CHECK(env_door.first == "http://127.0.0.1:9/mcp" && env_door.second == "door-token", "the environment's key for another computer was not carried by the link");
        if (const char *log = std::getenv("BX_STUB_LOG")) {
            std::ifstream f(log);
            std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            std::size_t first = text.find("opened " + rk);
            CHECK(first != std::string::npos && text.find("opened " + rk, first + 1) != std::string::npos, "the key did not reach the link whole, twice");
        }
    } else {
        std::printf("note: BENTRIX_FFI_DIR is not set, the checks of a key for another computer were not run\n");
    }
#endif
    fs::remove_all(d);
    std::printf("%s\n", failed == 0 ? "ok" : "failed");
    return failed == 0 ? 0 : 1;
}
