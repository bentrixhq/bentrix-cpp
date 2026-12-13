// <bentrix/bentrix.hpp> is the whole client in one include: a translation unit that includes it and nothing else reaches the capabilities'
// catalogue version and a workbench's record.
//
//   g++ -std=c++17 -I sdk/cpp/mcp -I sdk/cpp/include sdk/cpp/mcp/umbrella_test.cpp -o /tmp/umbrella_test && /tmp/umbrella_test
//
// Mutation: the umbrella leaving out bentrix_mcp_generated.hpp -> this file does not compile.
#include <cstdio>

#include <bentrix/bentrix.hpp>

int main() {
    using namespace bentrix::mcp;
    Position p = Position::from(Json(Object{{"ticket", Json(int64_t(1))}, {"volume", Json(0.1)}}));
    const bool ok = std::string(CATALOGUE_VERSION).size() > 0 && p.ticket == 1 && p.volume == 0.1;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
