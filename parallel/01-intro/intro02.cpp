/**
 * @file intro02.cpp
 * @author Pedro Perez
 * @brief Demonstrates how to pass arguments to a worker function executed by a `std::thread`.
 *
 * @details Contains an introductory multithreading example illustrating parameter forwarding
 *          during thread construction in C++11 or later.
 *          Compilation command: `g++ -std=c++11 -o app intro02.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Worker function executed concurrently in a separate thread, printing a sequence of integers.
 *
 * Iterates from `1` through `limit` inclusive and writes each integer separated by a space
 * to standard output (`std::cout`), followed by a trailing newline character. If `limit < 1`,
 * the loop body is skipped and only a newline is printed.
 *
 * @param limit The inclusive upper bound of the integer sequence to output.
 *
 * @note Writing to `std::cout` is not synchronized with an external mutex; if multiple threads
 *       write concurrently to standard output, output characters may interleave.
 * @note Time complexity is O(max(0, limit)) and auxiliary space complexity is O(1).
 */
void task (int limit) {
    for (int i = 1; i <= limit; i++) {
        std::cout << i << " ";
    }
    std::cout << "\n";
}

/**
 * @brief Entry point of the application.
 *
 * Spawns a worker thread executing `task(20)` via direct `std::thread` construction
 * and blocks the calling thread via `join()` until the worker thread finishes execution.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of both the worker and main threads.
 *
 * @throws std::system_error If the operating system cannot spawn a new thread or if `join()` fails.
 */
int main(int argc, char* argv[]) {
    std::thread t(task, 20);

    t.join();

    return 0;
}
