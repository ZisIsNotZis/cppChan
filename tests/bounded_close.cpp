#include "../chan.hpp"

#include <cstdlib>
#include <cstring>
#include <future>
#include <iostream>

int threaded_release() {
    chan<int, 2> channel; // One usable slot, so the second send needs a pull.
    std::promise<void> filled, closed;
    auto first_slot_full = filled.get_future();
    auto producer_closed = closed.get_future();
    std::thread producer([&] {
        channel << 17;
        filled.set_value();
        channel << 29;
        channel.end();
        closed.set_value();
    });

    first_slot_full.get();
    int received;
    if (!(channel >> received) || received != 17) {
        std::cerr << "expected first value 17 after the one-slot buffer filled\n";
        std::exit(1);
    }
    producer_closed.get();
    producer.join();
    if (!(channel >> received) || received != 29) {
        std::cerr << "expected second value 29 still buffered after close\n";
        return 1;
    }
    if (channel >> received) {
        std::cerr << "expected EOF after draining the second value\n";
        return 1;
    }
    std::cout << "verified cross-thread slot release, drain and EOF\n";
    return 0;
}

// Use the documented same-thread push/pull path so the close result does
// not depend on a scheduler or on cross-thread synchronization.
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    if (std::strcmp(argv[1], "threaded-release") == 0) return threaded_release();
    const bool transfer_only = std::strcmp(argv[1], "transfer") == 0;
    const bool partial = std::strcmp(argv[1], "partial-close") == 0;
    const bool full = std::strcmp(argv[1], "full-close") == 0;
    if (!transfer_only && !partial && !full) return 2;

    chan<int, 4> channel; // Current ring layout reserves one of four slots.
    const int values[] = {17, -4, 29};
    const int count = full ? 3 : 2;
    for (int index = 0; index < count; ++index) channel << values[index];
    if (!transfer_only) channel.end();

    for (int index = 0; index < count; ++index) {
        int received = 0;
        if (!(channel >> received)) {
            std::cerr << "premature EOF after " << index << '/' << count << " values\n";
            return 1;
        }
        if (received != values[index]) {
            std::cerr << "value " << index << ": expected " << values[index]
                      << ", got " << received << '\n';
            return 1;
        }
    }
    std::cout << "verified " << count << " values in order" << std::endl;
    if (transfer_only) return 0;

    std::cout << "checking for EOF after drain" << std::endl;
    int extra = 0;
    if (channel >> extra) {
        std::cerr << "expected EOF, got extra value " << extra << '\n';
        return 1;
    }
    std::cout << "verified EOF after drain\n";
}
