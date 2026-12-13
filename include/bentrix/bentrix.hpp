// <bentrix/bentrix.hpp> - the client of a running Bentrix in one include: every capability (b.workspace, b.trade, ...), a workbench (Bench), its
// records, and the builders for scenarios, copies, forecasts and outputs. The engine in your own process is "bentrix.hpp" at the root of the SDK
// (a C ABI to link) and is not in this one.
//
//   #include <bentrix/bentrix.hpp>
//   auto b = bentrix::mcp::Bentrix::connect();
#pragma once

#include "bentrix_mcp_generated.hpp"
#include "bentrix_bench.hpp"
#include "bentrix_scenario.hpp"
#include "bentrix_copy.hpp"
#include "bentrix_forecast.hpp"
#include "bentrix_output.hpp"
