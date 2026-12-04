# Bounded channel candidate

**Try it:** Follow the [bounded quick start](README.md#bounded-quick-start) for a complete C++11 program. For the executable checks, run `bash tests/run-bounded-close.sh` from this repository on Linux or WSL (tested with `wsl -d Ubuntu-26.04 --exec bash tests/run-bounded-close.sh`, GCC 15.3.0). This candidate is pinned locally on `cppchan-bounded-candidate`; it has not been published.

**Observed:** The exact README C++ example compiled and checked `17`, `29`, then EOF. All four existing scenarios passed: same-thread FIFO, partial-buffer drain and EOF, full-buffer drain and EOF, and one-slot release between a producer and consumer followed by drain and EOF. See [the test notes](tests/README.md) for the two failures on baseline `c89c800`, negative controls, and deadlines.

**Scope:** For `N > 1`, finish sending before `end()`, then drain through EOF. Transfer uses assignment rather than swapping with potentially uninitialized scalar storage; see the README for type requirements and source semantics. The threaded check does not prove that a waiter parked before notification or cover multiple producers or consumers. The sample uses one translation unit; multi-translation-unit linking is outside the verified scope. Zero-capacity channels and pipelines remain experimental and unchanged.
