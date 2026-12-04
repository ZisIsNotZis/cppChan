# Bounded channel close check

From the repository root, run `bash tests/run-bounded-close.sh` on Linux or WSL with a C++11 compiler and GNU `timeout`. For the tested Windows setup, run `wsl -d Ubuntu-26.04 --exec bash tests/run-bounded-close.sh` from the repository root. Set `CXX` to a compiler executable if `c++` is not on your path. The runner has separate compile and scenario deadlines, cleans up its binary, and returns nonzero if any case fails.

The README permits pushes and pulls in the same thread when the buffer has room, and says a pull returns `false` when an ended channel is empty. These are the results on WSL with GCC 15.3.0:

| Scenario | Checks | Baseline `c89c800` | Local fix |
| --- | --- | --- | --- |
| `transfer` | Two writes yield the two expected values in order (no close or EOF check). | Pass | Pass |
| `partial-close` | Write two values, call `end()`, read both in order, then get `false`. | Both values match; EOF check times out (124). | Pass |
| `full-close` | Write three values, call `end()`, read all three in order, then get `false`. | First pull returns `false` (0 of 3 read). | Pass |
| `threaded-release` | A producer fills a one-slot buffer and signals the consumer. The first pull frees capacity for the second send. The producer closes and signals completion; the consumer then checks the second value and EOF. | Not run | Pass |

The three original cases use `chan<int, 4>` with three usable slots. They were run against the baseline with `<system_error>` supplied before `chan.hpp` to work around the original header's missing include. The candidate is tested with `chan.hpp` first.

The threaded check uses promises rather than sleeps and verifies ordering and progress across two threads. It does not establish that a particular thread parked before a notification, and does not test a send racing with close, multiple producers or consumers, capacity-zero rendezvous, or pipelines.

Two negative controls were run in scratch copies using the same command: removing `eof||` from the bounded reader's wait predicate blocks at the EOF check (`partial-close`, 124); changing its empty check to `if(i==t||(eof&&i==j))return false;` causes premature EOF (`full-close`, 0 of 3 read, exit 1). Neither mutation is in the candidate.
