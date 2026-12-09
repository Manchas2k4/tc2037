/**
 * @file intro03.cpp
 * @author Pedro Perez
 * @brief Demonstrates concurrency hazards and race conditions when multiple threads access a shared variable without synchronization.
 *
 * @details Contains a multithreading example illustrating non-deterministic behavior caused by
 *          unsynchronized concurrent read/write operations on shared state in C++11 or later.
 *          Compilation command: `g++ -std=c++11 -o app intro03.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Total number of worker threads to create and run concurrently.
 */
const int THREADS = 4;

/**
 * @brief Worker function executed concurrently by each spawned thread.
 *
 * Logs the start of execution for the given thread `id`, prints the integers from `1` to `20`
 * separated by spaces to standard output (`std::cout`), and logs completion.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (`0` to `THREADS - 1`).
 *
 * @warning Unsynchronized concurrent writes to `std::cout` from multiple threads will cause
 *          interleaved and garbled console output.
 * @note Time complexity is O(1) (fixed 20 iterations per thread) and auxiliary space complexity is O(1).
 */
void task (int id) {
    std::cout << "id = " << id << " has started.\n";
    for (int i = 1; i <= 20; i++) {
        std::cout << i << " ";
    }
    std::cout << "\n";
    std::cout << "id " << id << " has ended.\n";
}

/**
 * @brief Entry point of the application.
 *
 * Allocates an array of `THREADS` `std::thread` objects, launches each thread running `task(i)`
 * with its corresponding index `i`, and blocks until all worker threads complete via `join()`.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @throws std::system_error If the operating system fails to spawn any thread or if `join()` fails.
 */
int main(int argc, char* argv[]) {
    std::thread threads[THREADS];
    int limit = 20;

    for (int i = 0; i < THREADS; i++) {
        threads[i] = std::thread(task, i);
    }

    for (int i = 0; i < THREADS; i++) {
        threads[i].join();
    }

    return 0;
}
