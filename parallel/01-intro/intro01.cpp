/**
 * @file intro01.cpp
 * @author Pedro Perez
 * @brief Demonstrates how to create and synchronize a basic execution thread in C++.
 *
 * @details Contains an introductory multithreading example showing thread creation
 *          and lifecycle management.
 *          Compilation command: `g++ -std=c++11 -o app intro01.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Inclusive upper bound controlling the number of iterations in `task()`.
 */
const int LIMIT = 10;

/**
 * @brief Worker function executed concurrently in a separate thread.
 *
 * Iterates from `1` through `LIMIT` inclusive and prints each integer separated by a space
 * to standard output (`std::cout`), followed by a trailing newline character.
 *
 * @note Writing to `std::cout` is not synchronized with an external mutex; if multiple
 *       threads execute concurrently and write to standard output, characters may interleave.
 * @note Time complexity is O(LIMIT) and auxiliary space complexity is O(1).
 */
void task () {
    for (int i = 1; i <= LIMIT; i++) {
        std::cout << i << " ";
    }
    std::cout << "\n";
}

/**
 * @brief Entry point of the application.
 *
 * Spawns a new worker thread executing `task()` via direct `std::thread` construction
 * and blocks the main thread using `join()` until the worker thread completes.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of both the worker and main threads.
 *
 * @throws std::system_error If the operating system cannot spawn a new thread or if `join()` fails.
 */
int main(int argc, char* argv[]) {
    std::thread t(task);

    t.join();

    return 0;
}
