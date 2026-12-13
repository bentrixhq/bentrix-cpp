// The C++ Bench's walk against a running Bentrix (bentrix --serve over a practice tape): the common tasks - a refusal
// read as an answer, a step, a buy with a stop and a target, a modify, a part closed, close_all, the account and the
// deals - through bentrix_bench.hpp, the layer generated from the Bench table. What it saw is printed as JSON for
// sdk/python/tests/test_bench.py, which holds it to the engine's own walk over the same tape.
//
//   c++ -std=c++17 -I<bentrix-ffi/include> sdk/cpp/mcp/benchwalk.cpp -L<dir> -lbentrix -o benchwalk   (Windows: -lws2_32)
//   LOCALAPPDATA=<the serve's> ./benchwalk                  (a running Bentrix)
//   BENTRIX_PRACTICE=<a practice folder> ./benchwalk        (the engine in this process)
#include <cmath>
#include <cstdio>

#include <cstdlib>
#include <memory>

#include "bentrix_bench.hpp"
#include "bentrix_engine_door.hpp"
#include "bentrix_mcp_generated.hpp"

using namespace bentrix::mcp;

static void check(bool held, const std::string &what) {
    if (!held) throw Error("FAILED: " + what);
}

static bool has(const std::optional<std::string> &v, const std::string &needle) { return v && v->find(needle) != std::string::npos; }

int main() {
    try {
        // One walk, either door: the engine in this process over a practice folder, or the running Bentrix.
        const char *practice = std::getenv("BENTRIX_PRACTICE");
        std::unique_ptr<bentrix::Local> local;
        std::unique_ptr<Bentrix> b;
        if (practice && *practice) {
            local = std::make_unique<bentrix::Local>(std::string(practice) + "/ws", std::string(practice) + "/store");
        } else {
            auto [url, token] = discover("", "cpp-bench");
            b = std::make_unique<Bentrix>(url, token);
        }
        Bench bench = local ? Bench::open(engine_door(*local)) : Bench::open(*b);
        auto markets = bench.markets();
        check(markets.size() == 1 && markets[0] == "XAUUSD", "the markets");
        Answer refused = bench.buy(0.001);
        check(!refused.ok() && refused.kind && *refused.kind == "volume_out_of_range", "the refusal: " + refused.raw.dump());
        const std::string docs = refused.docs.value_or("");
        const std::string tail = "go/concept.volume/";
        check(refused.reason && has(refused.remedy, "volume_min") && docs.size() >= tail.size() && docs.compare(docs.size() - tail.size(), tail.size(), tail) == 0, "the refusal's words: " + refused.raw.dump());
        std::optional<Candle> first = bench.step(StepOptions().interval("H1"));
        check(first && first->time > 0 && first->close > 0, "the first step");
        std::optional<int64_t> group = bench.group("walk");
        check(group && *group == 1, "a group's number");
        std::vector<Candle> closed = bench.bars(BarsOptions().interval("H1").limit(5));
        check(closed.size() == 1 && closed[0].time == first->time, "the closed candles");
        std::optional<Quote> q = bench.quote();
        check(q && q->ask > q->bid, "the quote");
        double sl = std::nearbyint(q->ask - 30.0), tp = std::nearbyint(q->ask + 30.0);
        check(bench.buy(0.1, BuyOptions().sl(sl).tp(tp)).ok(), "the buy");
        bench.step(StepOptions().interval("H1"));
        std::vector<Position> positions = bench.positions();
        check(positions.size() == 1, "the positions");
        Position p = positions[0];
        check(p.side == Side::buy && p.volume == 0.1 && p.sl == sl && p.tp == tp, "the position");
        check(bench.modify(p, ModifyOptions().sl(sl + 5.0)).ok(), "the modify");
        Position moved = bench.positions()[0];
        check(moved.sl == sl + 5.0 && moved.tp == tp, "only what was named changes");
        check(bench.close(moved, CloseOptions().lots(0.04)).ok(), "the part closed");
        bench.step(StepOptions().interval("H1"));
        Position rest = bench.positions()[0];
        check(rest.volume == 0.06, "the rest");
        check(bench.close_all().ok(), "close_all");
        bench.step(StepOptions().interval("H1"));
        check(bench.positions().empty(), "a position stayed");
        // A resting order, read typed, then cancelled: the book is empty again.
        check(bench.pending(OrderKind::buy_limit, std::nearbyint(q->bid - 20), 0.1).ok(), "the pending order");
        std::vector<Order> resting = bench.orders();
        check(resting.size() == 1 && resting[0].kind == OrderKind::buy_limit && resting[0].volume == 0.1 && resting[0].price == std::nearbyint(q->bid - 20) && resting[0].ticket > 0, "the resting order");
        check(bench.cancel(resting[0]).ok() && bench.orders().empty(), "the order cancelled");
        Answer nothing = bench.close_all();
        check(nothing.ok() && nothing.raw["closed"].is_number() && nothing.raw["closed"].num() == 0, "close_all with nothing open: " + nothing.raw.dump());
        Account account = bench.account();
        check(account.equity == account.balance && account.balance != 10000.0, "the account");
        std::vector<Deal> deals = bench.deals();
        // Every record kind read typed: no field the walk's own state fills is missing (an absent number reads NaN, a whole one 0).
        check(!std::isnan(account.balance) && !std::isnan(account.equity) && !std::isnan(account.margin) && !std::isnan(account.free_margin), "the account's numbers");
        check(!deals.empty(), "the deals");
        for (const auto &d : deals)
            check(d.ticket > 0 && d.price > 0 && d.volume > 0 && d.time_ms > 0 && !std::isnan(d.profit) && !std::isnan(d.commission) && !std::isnan(d.swap) && d.symbol == "XAUUSD" && d.side != Side::unknown && d.entry != DealEntry::unknown, "the deal's fields");
        std::vector<Event> log = bench.events();
        check(!log.empty() && log[0].seq >= 0 && log[0].time_ms > 0 && !log[0].type.empty(), "the events' fields");
        check(p.ticket > 0 && p.price_open > 0 && p.price_current > 0 && p.opened_ms > 0 && !std::isnan(p.commission) && !std::isnan(p.swap) && !std::isnan(p.profit) && p.symbol == "XAUUSD", "the position's fields");
        check(q->bid > 0 && q->ask > 0 && q->digits > 0 && q->at_ms && *q->at_ms > 0 && first->open > 0 && first->high > 0 && first->low > 0, "the quote's and the candle's fields");
        int ins = 0, outs = 0;
        Array seen_deals;
        for (const auto &d : deals) {
            if (d.entry == DealEntry::in) ins++;
            if (d.entry == DealEntry::out) outs++;
            seen_deals.push_back(Json(Array{Json(std::string(wire(d.entry))), Json(std::string(wire(d.side))), Json(d.volume)}));
        }
        check(ins == 1 && outs == 2, "the deals");
        // A value read off an answer that is not kept: the loop a person writes first. The answer is a temporary, and
        // what is read from it must not be a reference into it.
        size_t logged = 0;
        for (const auto &event : bench.events()) logged += event.seq > 0 ? 1 : 0;
        check(logged >= 6 && bench.account().currency == "USD", "the events of an answer not kept");
        Bench kept = bench.keep("kept");
        check(kept.positions().empty(), "the kept workbench reads");
        // Past the days' end, advance stands at their last moment, by either door.
        std::optional<int64_t> end = bench.advance(Json(int64_t(4102444800000LL)));
        check(end && *end > 0 && *end < 4102444800000LL, "the days' end");
        if (b) {
            // A workbench resource by its address: the same book as by its three parts.
            std::vector<std::string> p;
            std::istringstream in(bench.uri.substr(std::string("bentrix://").size()));
            for (std::string s; std::getline(in, s, '/');) p.push_back(s);
            std::string by_parts = b->trade.book(TradeApi::BookArgs(p[0], p[1], p[3])).dump();
            check(b->trade.book(TradeApi::BookArgs(bench.uri)).dump() == by_parts, "the book by its address");
        }
        Json seen(Object{{"refused", Json(Array{Json(refused.outcome), refused.kind ? Json(*refused.kind) : Json(), refused.reason ? Json(*refused.reason) : Json()})}, {"first", Json(Object{{"time", Json(first->time)}, {"open", Json(first->open)}, {"high", Json(first->high)}, {"low", Json(first->low)}, {"close", Json(first->close)}, {"volume", Json(first->volume)}})}, {"group", Json(*group)}, {"bars", Json(Array{Json(closed[0].time)})}, {"deals", Json(seen_deals)}, {"balance", Json(account.balance)}, {"end", Json(*end)}});
        std::printf("%s\nPASS\n", seen.dump().c_str());
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
