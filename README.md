# GG Chess AI

Independent chess-engine research project by **777GDONLINE**.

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

Run start-position move-generation checks:

```bash
./build/ggchess --selftest
```

Or calculate a perft count:

```bash
./build/ggchess --perft 4
```

## Current search

- Iterative deepening
- Alpha-beta negamax
- Quiescence search, including check evasions
- Transposition table with exact/lower/upper bounds
- TT move ordering, MVV-LVA capture ordering, killer moves and history heuristic
- Basic material and piece-square evaluation

## Limitations

This remains an experimental engine, not a competitive Stockfish replacement. The current position code and special-move handling still need broader validation. Search does not yet support clock-based time management, asynchronous stop, repetition/fifty-move draw detection, null-move pruning, aspiration windows, or NNUE. The transposition table currently uses a fixed in-process size. Elo strength has not been measured.

## Roadmap

- [x] C++20 UCI prototype
- [x] Iterative deepening and alpha-beta search
- [x] Transposition table and basic move ordering
- [x] Start-position perft regression test
- [ ] Kiwipete and special-move perft suite
- [ ] Time controls and reliable stop handling
- [ ] Repetition and fifty-move draw handling
- [ ] Stronger evaluation and NNUE
- [ ] Self-play training pipeline
- [ ] Browser GUI and engine bridge
- [ ] Reproducible Elo testing

## License

MIT. See [LICENSE](LICENSE).
