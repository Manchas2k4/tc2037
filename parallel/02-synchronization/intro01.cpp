/**
 * @file intro01.cpp
 * @author Pedro Perez
 * @brief Demonstrates a race condition caused by unsynchronized concurrent access to shared state.
 *
 * @details Contains an introductory multithreading example illustrating non-deterministic
 *          behavior and data races in C++11 or later.
 *          Compilation command: `g++ -std=c++11 intro01.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Total number of concurrent worker threads spawned by the application.
 */
const int MAX_THREADS = 4;

/**
 * @brief Number of increment iterations performed per worker thread.
 */
const int MAX_ITERATIONS = 5;

/**
 * @brief Shared global counter accessed concurrently by all worker threads without synchronization.
 *
 * @warning Unprotected concurrent reads and writes (`counter++` and reading `counter`) constitute
 *          a data race, which causes undefined behavior in C++11 and later.
 */
int counter = 0;

/**
 * @brief Worker function that repeatedly increments the shared global `counter` and logs its state.
 *
 * Executes `MAX_ITERATIONS` loop iterations. On each iteration, atomically-unprotected post-increment
 * (`prev = counter++`) captures the prior value and increments `counter`, then writes the thread `id`,
 * `prev`, and the current value of `counter` to `std::cout`.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (`0` to `MAX_THREADS - 1`).
 *
 * @warning Exhibits a severe data race on the shared global variable `counter` (undefined behavior
 *          under the C++ memory model, leading to lost updates and inconsistent `previous`/`current` pairs).
 * @warning Unsynchronized concurrent writes to `std::cout` from multiple threads will interleave
 *          and garble console output.
 * @note Time complexity is O(MAX_ITERATIONS) per thread and auxiliary space complexity is O(1).
 */
void increment(int id) {
    int prev;

    for (int i = 0; i < MAX_ITERATIONS; i++) {
        prev = counter++;
        std::cout << "id=" << id << ", previous = " 
             << prev << " current = " << counter << "\n";
    }
}

/**
 * @brief Entry point of the application.
 *
 * Spawns `MAX_THREADS` worker threads executing `increment(i)` concurrently and blocks until
 * all threads complete via `join()`. Because `counter` lacks synchronization, the final value
 * is non-deterministic and may be less than `MAX_THREADS * MAX_ITERATIONS` (`20`).
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @throws std::system_error If the operating system fails to spawn any thread or if `join()` fails.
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
