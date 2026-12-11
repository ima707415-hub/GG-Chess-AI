# GG Chess AI

Independent chess-engine research project created by **777GDONLINE**.

GG Chess AI is an experimental chess engine with a C++20/UCI core, alpha-beta
search, iterative deepening, quiescence search, a transposition table, and a
browser-based chess interface.

Current milestone: **0.2.0 — search foundation**.

## Build

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/ggchess
```

The engine uses UCI. Example:

```
uci
isready
position startpos
go depth 8
quit
```

Run the engine self-tests:

```bash
./build/ggchess --selftest
```

Or calculate a perft count:

```bash
./build/ggchess --perft 4
```

## Current search

- Iterative deepening
- Alpha-beta negamax with Principal Variation Search (PVS)
- Quiescence search, including check evasions
- Transposition table with Zobrist hashing and exact/lower/upper bounds
- TT move ordering, MVV-LVA capture ordering, killer moves, and history heuristic
- Late Move Reductions (LMR) and aspiration windows
- Material and positional evaluation with pawn-structure penalties, passed-pawn bonuses, bishop-pair bonuses, rook-file activity, and phase-aware king placement
- Fifty-move rule handling in search; halfmove clock is included in the transposition-table key

## Browser version

The `web/` directory contains a browser interface. The browser build compiles
the C++ engine to WebAssembly using Emscripten. The current interface uses
chess.js for browser-side chess rules and legal-move handling, while GG Chess AI
provides engine move selection.

## Limitations

GG Chess AI is experimental and is not claimed to be stronger than Stockfish.
Its playing strength has not yet been established by reproducible Elo testing.
Clock-based time management, reliable asynchronous stop handling, repetition-draw detection, and a neural-network evaluation are future work. Playing strength remains unmeasured; no claim of Stockfish-level strength is made.

## License and attribution

GG Chess AI is created by **777GDONLINE**.

This project is distributed under the **GG Chess AI Custom License 1.0**.
Non-commercial use is allowed only under the license terms. Commercial use
requires prior written permission from 777GDONLINE. Any use or redistribution
must retain the license and clearly credit 777GDONLINE as the original author.

See [LICENSE](LICENSE) for the complete terms.

Original repository:
https://github.com/ima707415-hub/GG-Chess-AI
