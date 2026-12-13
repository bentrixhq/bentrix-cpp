# Bentrix SDK for C++

The C++ client of [Bentrix](https://bentrix.net) — charts, a replay laboratory and trading through your own MetaTrader — for a program or an agent.

It finds the Bentrix running on this computer through the agents folder Bentrix writes at every start, pairs with it under the name you give — the name you see in ☰ › Settings › **Agents**, where the pairing's permissions are set — and calls every tool of Bentrix's capability catalogue over MCP. Nothing is typed: no address, no key.

The client is generated from the catalogue of the Bentrix release it came with, and checks when it connects that the running Bentrix serves the same major version.

## What you need

A C++17 compiler, and Bentrix open on the same computer.

## Install

The client is header-only. With CMake, link the target (it carries the include folder, C++17, the threads library and, on Windows, `ws2_32`):

```cmake
find_package(bentrix REQUIRED)        # after `cmake --install`, or add_subdirectory(bentrix-cpp)
target_link_libraries(my_agent PRIVATE bentrix::bentrix)
```

Without it, include `<bentrix/bentrix.hpp>` (the whole client) and compile:

```bash
c++ -std=c++17 -I bentrix-cpp/mcp -I bentrix-cpp/include my_agent.cpp -o my_agent        # on Windows add -lws2_32
```

## Connect

```cpp
#include <bentrix/bentrix.hpp>
using namespace bentrix::mcp;

int main() {
    auto b = Bentrix::connect();          // Bentrix::connect("my-agent") to pair under a name
    Json state = b.workspace.get_state();
    std::string bench = state["laboratories"][0]["benches"][0]["uri"].str();
    Bench w = Bench::open(b);
    Answer a = w.buy(0.1, BuyOptions().sl(2300));
    if (!a.ok()) std::printf("%s\n", a.reason.value_or(a.outcome).c_str());
}
```

A tool is called by its required arguments (`b.strategy.env_close(env)`, `b.trade.book(home, owner, bench)`); its arguments object is how a call gives the optional ones (`b.strategy.env_make(StrategyApi::EnvMakeArgs(bench).window(8))`). A `Client` is used from one thread at a time unless you guard it; give each thread its own `Bentrix`, or serialise the calls.

`Bentrix::connect("my-agent", "", key)` - or `BENTRIX_AGENT_KEY` - presents a key made on this computer (Settings › Agents › Add an agent, or one made on your account page): the key is the bearer, nothing is paired and `local.secret` is not read. Keep a key in your own secret store, never in a repository; it is the whole of the agent's access, and Settings › Agents lists it, narrows it and revokes it.

A key made on **another** computer (`bxr_...`, from that computer's Settings › Agents › Add an agent) goes through the engine library, `libbentrix`, which Bentrix's installer puts in its folder (`BENTRIX_FFI` names the file and `BENTRIX_FFI_DIR` its folder, if it is elsewhere): the library opens a sealed link to that computer and this client talks to it through a door on this one, so no application needs to run here. The same `key` argument and `BENTRIX_AGENT_KEY` carry it; the link ends with the process.

## The engine in your own process

`bentrix.hpp` (the in-process engine) runs Bentrix's engine inside your program, with no window. A C program has its own package, [bentrix-c](https://github.com/bentrixhq/bentrix-c). The engine is Bentrix's own library, `libbentrix`, which Bentrix's installer puts in its folder (`%LOCALAPPDATA%\Programs\BENTRIX\libbentrix.dll` on Windows) and the binding finds there; `BENTRIX_FFI` (the file) or `BENTRIX_FFI_DIR` (its folder) names another. It runs for a computer signed in to Bentrix with Plus or Pro; with Free, connect to the running application as above.

## Changes

**0.3.906** - the workbench answers in types and a call reads as C++. The old spellings that can stay do, with a compiler warning, for this one MINOR; what cannot is a break, named here.

Breaks:

- A workbench's reads answer types where they answered a bare `Json`: `positions()` is `std::vector<Position>`, `orders()` `std::vector<Order>`, `deals()` `std::vector<Deal>`, `events()` `std::vector<Event>`, `bars()` `std::vector<Candle>` (the rows are read into candles), `account()` `Account`, `quote()` `std::optional<Quote>` (empty before the first tick) and `step()` `std::optional<Candle>` (empty where the clock moves no further). A record (`Position`, `Order`, `Deal`, `Candle`, ...) is a struct of members, with `std::optional` where the engine may leave a field out and `NaN` for a number it did not answer; an enumerated word is an `enum class` with `unknown` first and `wire(...)` back to the engine's text. `position["volume"]` still compiles, with a warning, and reads the same value: read `position.volume`. Code that kept an answer in a `Json` variable does not compile.
- `Answer`'s `reason`, `kind`, `remedy`, `docs` are `std::optional<std::string>` and `ticket`, `order` are `std::optional<int64_t>` (they were `Json`): `a.reason.value_or(a.outcome)`. `a.reason.str()` no longer compiles. `Answer` is `[[nodiscard]]`.
- `bench.preview(Side::buy, 0.1)` and `bench.pending(OrderKind::buy_limit, 2290, 0.1)` take the enumerated word; they took the wire's text (`"buy_limit"`). A string argument no longer compiles.
- The application's catalogue is on a new major line (5; it was 4), and a client refuses an application on another major line (`verify_catalogue`): install the headers that match the application. In the new line a few arguments of `marketwatch_set_view`, `settings_set` and `settings_get` that served a market view Bentrix no longer offers were removed; the methods this SDK generates follow, and the application refuses a removed argument.

Still works for one MINOR, with a warning:

- A wait is a `std::chrono` duration: `job.wait(std::chrono::seconds(60))`, and an event's `timeout`. The numbers of seconds and milliseconds (`job.wait(60.0)`, `wait_for(..., 30000)`) still compile, with a warning.

New:

- A tool with arguments has an overload of its required arguments alone: `get_state()`, `env_step(env, Json(0))`. The overload taking an arguments object is unchanged.
- `<bentrix/bentrix.hpp>` is the whole client in one include; `CMakeLists.txt` provides `bentrix::bentrix` and registers the tests with CTest.
- `discover(folder, name, key)` and `Bentrix::connect` take a key (or read `BENTRIX_AGENT_KEY`): the key is the bearer and nothing is paired. A key for another computer (`bxr_...`) is carried by the engine library's link. `connect` follows the account's agents folder when a signed-in Bentrix points at it (`current_agents_dir()`).
- The C client is a repository of its own, `bentrix-c`; the C example that used to be in `c/` here went with it.

## Documentation

Every method, its arguments, the permission it needs and what it answers: **https://bentrix.net/en/docs/sdk/cpp/**

## Licence

MIT — see [LICENSE](https://github.com/bentrixhq/bentrix-cpp/blob/main/LICENSE). It covers this source code only: Bentrix's engine library (`libbentrix`) and the Bentrix application are Bentrix's own, under their own terms.
