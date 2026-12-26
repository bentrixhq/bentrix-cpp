// The workbench's records, read as a C++ user reads them: typed members, std::optional where the engine may answer none, NaN for a number
// it did not answer, an enumerated word and one this SDK does not know, a candle from a row of bars_get, a position standing in for its ticket.
//
// Mutations, each red: number() answering 0 for an absent number; side_of mapping "sell" to buy; a candle row's volume read from index 4.
#include <clocale>
#include <cstdio>

#include "bentrix_bench.hpp"

using namespace bentrix::mcp;

static int failed = 0;
static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        failed++;
    }
}

int main() {
    Position p = Position::from(Json(Object{{"ticket", Json(int64_t(7))}, {"symbol", Json(std::string("XAUUSD"))}, {"side", Json(std::string("buy"))}, {"volume", Json(0.5)}, {"price_open", Json(2000.5)}, {"tag", Json(std::string("t"))}, {"group", Json(int64_t(3))}}));
    check(p.ticket == 7 && p.symbol == "XAUUSD" && p.side == Side::buy && p.volume == 0.5 && p.price_open == 2000.5, "a position's typed members");
    check(p.lots() == 0.5 && p.entry() == 2000.5, "the short names read the members they name");
    check(p.tag && *p.tag == "t" && p.group && *p.group == 3 && !p.trail && !p.best, "an answered member is read, an unanswered one is empty");
    check(std::isnan(p.profit), "a number the engine did not answer is NaN, never a made-up zero");
    Json as_ticket = p;
    check(as_ticket["ticket"].num() == 7, "a position stands in for its ticket");
    Deal d = Deal::from(Json(Object{{"ticket", Json(int64_t(1))}, {"side", Json(std::string("sell"))}, {"entry", Json(std::string("out_by"))}, {"reason", Json(std::string("stop_out"))}}));
    check(d.side == Side::sell && d.entry == DealEntry::out_by && d.reason && *d.reason == DealReason::stop_out, "enumerated words");
    check(std::string(wire(DealEntry::out_by)) == "out_by" && std::string(wire(Side::buy)) == "buy", "a word is written back as the engine writes it");
    Deal future = Deal::from(Json(Object{{"side", Json(std::string("sideways"))}, {"entry", Json(std::string("in"))}}));
    check(future.side == Side::unknown && future.entry == DealEntry::in && !future.reason, "an unknown word is unknown, an absent one empty");
    Candle c = Candle::from_row(Json(Array{Json(int64_t(1700000000000LL)), Json(1.5), Json(2.5), Json(1.0), Json(2.0), Json(int64_t(40))}));
    check(c.time == 1700000000000LL && c.open == 1.5 && c.high == 2.5 && c.low == 1.0 && c.close == 2.0 && c.volume == 40 && c.time_ms() == c.time, "a candle from a bars_get row");
    Quote q = Quote::from(Json(Object{{"symbol", Json(std::string("EURUSD"))}, {"bid", Json(1.1)}, {"ask", Json(1.2)}, {"digits", Json(int64_t(5))}}));
    check(!q.at_ms && !q.time() && q.ask > q.bid, "a quote before the first tick has no moment");
    Account a = Account::from(Json(Object{{"bench", Json(std::string("b"))}, {"balance", Json(int64_t(10000))}, {"equity", Json(10050.5)}, {"free_margin", Json(int64_t(9000))}, {"leverage", Json(int64_t(500))}}));
    check(a.free() == 9000 && a.equity == 10050.5 && a.leverage && *a.leverage == 500 && !a.peak(), "the account");
    // **A number is the same under a locale that writes 1,5** (2026-12-25), where this computer has one.
    for (const char *name : {"de_DE.UTF-8", "de_DE.utf8", "de_DE", "fr_FR.UTF-8", "German_Germany.1252"}) {
        if (!std::setlocale(LC_NUMERIC, name) || std::string(std::localeconv()->decimal_point) != ",") continue;
        const Json read = Json::parse("[1.5,-0.25,1e3,7]");
        check(read[0].num() == 1.5 && read[1].num() == -0.25 && read[2].num() == 1000 && read[3].num() == 7, "numbers read under a comma");
        check(Json(Array{Json(1.5), Json(2103.103)}).dump() == "[1.5,2103.103]", "numbers written under a comma");
        std::printf("comma: %s\n", name);
        break;
    }
    std::setlocale(LC_NUMERIC, "C");
    std::printf(failed == 0 ? "PASS\n" : "%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
