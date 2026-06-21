# MT5 Execution Rules Engine (Demo)

A simulated broker-side trade processing engine in C++17 that mirrors how a
real **MT5 Manager API** plugin evaluates incoming orders: rule checks →
risk evaluation → APPROVE / REJECT / MODIFY → structured audit log.

> **What this is, and isn't:** This is a clean-room architecture demo, not
> a wrapper around the proprietary MetaQuotes Manager API SDK (that SDK is
> licensed and NDA'd to brokers/vendors, so it can't live in a public repo).
> The point of this project is to show how I structure broker-side
> execution logic, risk controls, and audit logging in C++ — the same
> design patterns apply directly to a real Manager API plugin.

## Why this exists

I'm putting this together as a focused example of broker-side plugin
architecture for MT5 Manager API work: dynamic rule evaluation, risk
state tracking, and a compliance-grade audit trail — the same shape as
an Execution Rules Plugin, and a foundation that extends naturally into
things like a Dynamic Leverage Plugin or Swap Management Plugin (see
[Roadmap](#roadmap-how-this-maps-to-a-real-plugin-suite)).

## Features

- **Trade Request Handler** — models an incoming order (symbol, side, volume, price, client ID)
- **Execution Rules Engine** — chained, independent checks:
  - symbol whitelist / blacklist
  - max lot size
  - spread filter (per-symbol)
  - trading hours window
- **Risk Management Module**
  - max exposure per symbol (with automatic volume trimming → `MODIFIED`)
  - max total open trades
  - daily loss limit (simulated P/L feed)
- **Decision Engine** — returns `APPROVED`, `REJECTED`, or `MODIFIED` with a reason
- **Structured audit logging** — every step written to console + `logs.txt`
- **JSON config** — all limits editable without recompiling, parsed with a small dependency-free JSON reader (STL only — no external libraries to install)

## Architecture

```mermaid
flowchart TB
    subgraph Input
        SIM["Simulator (main.cpp)<br/>generates TradeRequest objects"]
    end

    subgraph Engine["Trade Engine"]
        direction TB
        RULES["Execution Rules<br/>symbol • lot size • spread • trading hours"]
        RISK["Risk Manager<br/>exposure • open trades • daily loss"]
        DECIDE["Decision<br/>APPROVE / REJECT / MODIFY"]
        RULES -->|pass| RISK
        RISK --> DECIDE
        RULES -->|fail| DECIDE
    end

    CFG["config.json"] -.-> RULES
    CFG -.-> RISK

    SIM --> RULES
    DECIDE --> LOG["Logger<br/>console + logs.txt audit trail"]

    style CFG fill:#eef,stroke:#88a
    style LOG fill:#efe,stroke:#8a8
```

Every `TradeRequest` flows through the rules layer first (cheap, stateless
checks); only requests that pass go on to the stateful risk layer, which
can approve, reject, or trim the volume and approve as `MODIFIED`. Every
step — received, rule check, decision — is logged with a timestamp.

## Project structure

```
mt5-execution-engine-demo/
├── src/
│   ├── main.cpp           # simulator / runner
│   ├── TradeEngine.cpp     # rules pipeline + decision logic
│   ├── RiskManager.cpp     # exposure / open-trades / daily-loss tracking
│   ├── Logger.cpp          # structured audit logging
│   ├── Config.cpp          # loads + validates config.json
│   └── Json.cpp            # minimal dependency-free JSON parser
├── include/                 # matching headers
├── logs/
│   └── sample_run.log      # example audit trail from a real run
├── config.json              # editable rule limits
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Config schema

```json
{
  "max_lot": 5.0,
  "max_spread_points": 20,
  "max_leverage": 500,
  "max_daily_loss": 1000.0,
  "max_exposure_per_symbol": 10.0,
  "max_open_trades": 12,
  "allowed_symbols": ["EURUSD", "GBPUSD", "XAUUSD", "USDJPY"],
  "blocked_symbols": ["BTCUSD"],
  "trading_hours": { "start": "00:00", "end": "23:59" },
  "simulated_spreads": { "EURUSD": 12, "GBPUSD": 15, "XAUUSD": 35, "USDJPY": 10 }
}
```

## Build & run

**Option A — CMake**

```bash
mkdir build && cd build
cmake ..
cmake --build .
cd ..
./build/mt5_execution_engine_demo
```

**Option B — direct g++ (no CMake required)**

```bash
g++ -std=c++17 -O2 -Iinclude -o mt5_demo \
    src/main.cpp src/TradeEngine.cpp src/RiskManager.cpp \
    src/Logger.cpp src/Config.cpp src/Json.cpp
./mt5_demo
```

Run it from the project root so `config.json` resolves correctly. Each
run writes a fresh `logs.txt` and prints a summary to the console.

## Sample output

```
[2026-06-21 13:04:01] ORDER RECEIVED: client=1001 SELL XAUUSD 1.37 lot @ 1598.59
[2026-06-21 13:04:01] RULE CHECK: FAIL (spread 35pts exceeds max_spread_points 20)
[2026-06-21 13:04:01] DECISION: REJECTED (spread 35pts exceeds max_spread_points 20)
---
[2026-06-21 13:04:01] ORDER RECEIVED: client=1004 SELL BTCUSD 0.49 lot @ 1480.38
[2026-06-21 13:04:01] RULE CHECK: FAIL (BTCUSD is on the blocked symbol list)
[2026-06-21 13:04:01] DECISION: REJECTED (BTCUSD is on the blocked symbol list)
---
[2026-06-21 13:04:01] ORDER RECEIVED: client=1016 SELL USDJPY 3.03 lot @ 427.07
[2026-06-21 13:04:01] RULE CHECK: PASS (symbol OK, lot size OK, spread OK, trading hours OK)
[2026-06-21 13:04:01] DECISION: MODIFIED (volume reduced to stay within symbol exposure limit)
---
================ SUMMARY ================
Total requests processed : 22
Approved                 : 7
Modified                 : 2
Rejected                 : 13
------------------------------------------
Final risk state:
  Total open trades       : 9
  Daily realized P/L      : -66.15
  Exposure per symbol     :
    EURUSD : 5.20 lots
    GBPUSD : 10.00 lots
    USDJPY : 10.00 lots
===========================================
```

Full trail in [`logs/sample_run.log`](logs/sample_run.log).

## Roadmap: how this maps to a real plugin suite

The rules pipeline here is deliberately modular so each check is its own
function with a single responsibility — that's what makes it extend
cleanly into a broader plugin suite:

| Demo module | Extends into |
|---|---|
| `check_lot_size` / `Config` limits | **Dynamic Leverage Plugin** — swap the static `max_lot`/`max_leverage` for per-client or per-symbol leverage tiers pulled from account data |
| `RiskManager` daily P/L tracking | **Swap Management Plugin** — same "accumulate a running figure per session/day, compare to a limit" pattern, applied to swap/rollover instead of realized loss |
| `TradeEngine` rule chain | **Execution Rules Plugin** — this demo *is* the shape of that plugin; a real one reads live account/symbol data from the Manager API instead of `config.json` |

## License

MIT — use freely as a reference or starting point.
