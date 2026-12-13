// The names of a call (S2's C++ items): a word the wire spells is the records' enum and goes as its wire word (preview(Side::sell, ...),
// pending(OrderKind::sell_stop, ...)); an Answer's reason, kind, remedy, docs, ticket and order are std::optional; a refusal raised says the
// venue's own sentence; the waits are std::chrono durations, and the old spellings - a number of seconds, a number of milliseconds, a record
// read by its key - still compile (with a warning) and do what the new ones do.
//
//   g++ -std=c++17 -I sdk/cpp/mcp sdk/cpp/mcp/names_test.cpp -o /tmp/names_test && /tmp/names_test
//
// Mutations, each red: wire(Side) answering the other side; the word typed back to a std::string; the Answer's ticket read as the order; Refused saying the outcome in place of the
// reason; a record's deprecated operator[] reading another key; the deprecated Job::wait(double) removed (the static_assert below fails to compile).
#include <cstdio>
#include <type_traits>

#include "bentrix_bench.hpp"

using namespace bentrix::mcp;

// The old spellings are still there: warnings on purpose, silenced here so the test can use them.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#pragma warning(disable : 4996)
#endif

static int failed = 0;
static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        failed++;
    }
}

// A door that answers a canned workbench and keeps what it was asked.
struct Recording {
    std::vector<std::pair<std::string, Json>> asked;
    Json answer = Json(Object{{"outcome", Json(std::string("sent"))}});

    Door door() {
        return [this](const std::string &name, const Json &args) -> Json {
            asked.emplace_back(name, args);
            if (name == "resource_read") return Json(Object{{"engine", Json(std::string("mounted"))}, {"markets", Json(Array{Json(std::string("XAUUSD"))})}, {"items", Json(Array{})}});
            return answer;
        };
    }

    // What the workbench asked of the tools - the reads of its own state left out.
    std::vector<std::pair<std::string, Json>> tools() const {
        std::vector<std::pair<std::string, Json>> out;
        for (const auto &a : asked)
            if (a.first != "resource_read") out.push_back(a);
        return out;
    }
};

// The waits: the old and the new spelling are both there, and each is the one it says.
static_assert(std::is_same_v<decltype(std::declval<Job &>().wait(std::chrono::seconds(60))), Json>, "a Job waits for a chrono duration");
static_assert(std::is_same_v<decltype(std::declval<Job &>().wait(60.0)), Json>, "a Job still waits for a number of seconds");
static_assert(std::is_same_v<decltype(std::declval<Client &>().wait_for("t", Json(), "", std::chrono::seconds(5))), Json>, "a wait_for takes a chrono duration");
static_assert(std::is_same_v<decltype(std::declval<Client &>().wait_for("t", Json(), "", int64_t(5000))), Json>, "a wait_for still takes milliseconds");

int main() {
    {
        Recording r;
        Bench b(r.door(), "bentrix://lab/1/bench/2");
        Answer a = b.buy(0.1);
        (void)a;
        auto sent = r.tools();
        check(sent.size() == 1 && sent[0].second["volume"].num() == 0.1, "buy(0.1) sends one order of 0.1");
    }
    {
        Recording r;
        Bench b(r.door(), "bentrix://lab/1/bench/2");
        (void)b.pending(OrderKind::sell_stop, 2290, 0.1);
        (void)b.preview(Side::sell, 0.2);
        auto sent = r.tools();
        check(sent.size() == 2, "two tool calls");
        check(sent.size() == 2 && sent[0].second["kind"].str() == "sell_stop", "a pending order's kind is sent as its wire word");
        check(sent.size() == 2 && sent[1].second["side"].str() == "sell", "a preview's side is sent as its wire word");
    }
    {
        Recording r;
        r.answer = Json(Object{{"outcome", Json(std::string("refused"))}, {"reason", Json(std::string("no money"))}, {"kind", Json(std::string("margin"))}, {"ticket", Json(int64_t(7))}, {"order", Json(int64_t(9))}});
        Bench b(r.door(), "bentrix://lab/1/bench/2");
        Answer a = b.buy(0.1);
        check(!a.ok() && a.reason && *a.reason == "no money" && a.kind && *a.kind == "margin", "a refusal's words are optional strings");
        check(a.ticket && *a.ticket == 7 && a.order && *a.order == 9 && !a.remedy && !a.docs, "a ticket and an order are optional numbers, an absent word is empty");
        Bench raising(r.door(), "bentrix://lab/1/bench/2", "", true);
        std::string said;
        try {
            (void)raising.buy(0.1);
        } catch (const Refused &e) {
            said = e.what();
        }
        check(said == "no money", "a refusal raised says the venue's own sentence");
    }
    {
        // A record read by its key, as it was before its fields were members: for one MINOR, with a warning, and the same value.
        Position p = Position::from(Json(Object{{"ticket", Json(int64_t(7))}, {"volume", Json(0.5)}}));
        check(p["volume"].num() == p.volume && p["ticket"].num() == double(p.ticket), "a record read by its key answers what its member holds");
        Candle c = Candle::from_row(Json(Array{Json(int64_t(1700000000000LL)), Json(1.5), Json(2.5), Json(1.0), Json(2.0), Json(int64_t(40))}));
        check(c["close"].num() == c.close && c["volume"].num() == 40, "a candle read by its key");
    }
    std::printf(failed == 0 ? "PASS\n" : "%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
