/**
 * @file intro03.cpp
 * @author Pedro Perez
 * @brief Demonstrates mutual exclusion synchronization to resolve a race condition across concurrent threads.
 *
 * @details Contains a multithreading example illustrating thread-safe access to shared state
 *          using synchronization primitives (such as `std::mutex`) in C++11 or later.
 *          Compilation command: `g++ -std=c++11 intro03.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>
#include <mutex>

/**
 * @brief Total number of concurrent worker threads spawned by the application.
 */
const int MAX_THREADS = 4;

/**
 * @brief Number of synchronized increment iterations performed per worker thread.
 */
const int MAX_ITERATIONS = 5;

/**
 * @brief Shared global counter incremented exclusively inside the critical section guarded by `m`.
 */
int counter = 0;

/**
 * @brief Mutual exclusion primitive synchronizing concurrent access to both `counter` and `std::cout`.
 */
std::mutex m;

/**
 * @brief Worker function that safely increments the shared global `counter` using RAII mutex locking.
 *
 * Executes `MAX_ITERATIONS` loop iterations. On each iteration, acquires `m` via
 * `std::lock_guard<std::mutex>`, performs a race-free post-increment (`prev = counter++`),
 * logs thread `id`, `prev`, and the updated `counter` to `std::cout` without interleaving,
 * and automatically releases `m` when `lock` goes out of scope at the end of the iteration.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (`0` to `MAX_THREADS - 1`).
 *
 * @note Both `counter` modifications and `std::cout` writes are serialized by `m`, preventing
 *       data races and interleaved console output, while guaranteeing exception-safe unlocking.
 * @note Time complexity is O(MAX_ITERATIONS) per thread (serialized at the critical section) and
 *       auxiliary space complexity is O(1).
 */
void increment(int id) {
    int prev;

    for (int i = 0; i < MAX_ITERATIONS; i++) {
        std::lock_guard<std::mutex> lock(m);
        prev = counter++;
        std::cout << "id=" << id << ", previous = " 
             << prev << " current = " << counter << "\n";
    }
}

/**
 * @brief Entry point of the application.
 *
 * Spawns `MAX_THREADS` worker threads executing `increment(i)` concurrently and blocks until
 * all threads finish via `join()`. Because `m` serializes every increment, the final value
 * of `counter` is deterministically `MAX_THREADS * MAX_ITERATIONS` (`20`).
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @throws std::system_error If the operating system fails to spawn any thread, if `join()` fails,
 *                           or if acquiring `m` throws an exception.
 */
int main(int argc, char* argv[]) {
    std::thread tids[MAX_THREADS];

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i] = std::thread(increment, i);
    }

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i].join();
    }

    return 0;
}