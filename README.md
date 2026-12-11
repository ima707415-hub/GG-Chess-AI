# GG Chess AI

Independent chess-engine research project by **777GDONLINE**.

Current milestone: **0.1.0 — first playable UCI prototype**.

## Goals

Build an original chess engine and evaluate it rigorously against strong reference engines. Exceeding Stockfish 19 is a long-term research target, not a claimed result.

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

The engine speaks the UCI protocol. Example:

```
uci
isready
position startpos
go depth 5
quit
```

Perft:

```bash
./build/ggchess --perft 4
```

## Current limitations

This is an early prototype, not a competitive engine. It currently uses a simple 0x88 board representation, legal move filtering, material-only evaluation, and basic alpha-beta negamax. Search time management, repetition/fifty-move draw handling, transposition tables, move ordering, NNUE, and a graphical interface are not implemented yet. Do not use its output for serious play.

## Roadmap

- [x] Initial C++20 project and UCI shell
- [x] Basic position representation and move generation
- [ ] Expanded perft and special-position tests
- [ ] Search improvements and time controls
- [ ] Transposition table and move ordering
- [ ] NNUE training pipeline
- [ ] Browser GUI and engine bridge
- [ ] Reproducible Elo testing

## License

MIT. See [LICENSE](LICENSE).
