/**
 * @file intro02.cpp
 * @author Pedro Perez
 * @brief Demonstrates a race condition caused by unsynchronized concurrent modifications to a shared variable.
 *
 * @details Contains a multithreading example illustrating non-deterministic behavior and
 *          data races across concurrent threads in C++11 or later.
 *          Compilation command: `g++ -std=c++11 intro02.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Shared global counter modified concurrently by both `increment()` and `decrement()` threads without synchronization.
 *
 * @warning Unprotected concurrent read-modify-write operations (`counter++`, `counter--`) and reads
 *          (`<< counter`) constitute a data race, resulting in undefined behavior in C++11 and later.
 */
int counter = 0;

/**
 * @brief Total number of worker threads spawned (split evenly between incrementers and decrementers).
 */
const int MAX_THREADS = 4;

/**
 * @brief Number of increment or decrement iterations executed by each worker thread.
 */
const int MAX_ITERATIONS = 5;

/**
 * @brief Worker function that repeatedly increments the shared global `counter` and logs its state.
 *
 * Runs `MAX_ITERATIONS` iterations. On each iteration, captures the prior value via an
 * unsynchronized post-increment (`prev = counter++`) and writes the thread `id`, `prev`,
 * and current `counter` value to `std::cout`.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (even indices in `0..MAX_THREADS - 1`).
 *
 * @warning Exhibits a data race on `counter` (undefined behavior under the C++ memory model, causing
 *          lost updates and inconsistent `previous`/`current` log pairs).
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
 * @brief Worker function that repeatedly decrements the shared global `counter` and logs its state.
 *
 * Runs `MAX_ITERATIONS` iterations. On each iteration, captures the prior value via an
 * unsynchronized post-decrement (`prev = counter--`) and writes the thread `id`, `prev`,
 * and current `counter` value to `std::cout`.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (odd indices in `0..MAX_THREADS - 1`).
 *
 * @warning Exhibits a data race on `counter` (undefined behavior under the C++ memory model, causing
 *          lost updates and inconsistent `previous`/`current` log pairs).
 * @warning Unsynchronized concurrent writes to `std::cout` from multiple threads will interleave
 *          and garble console output.
 * @note Time complexity is O(MAX_ITERATIONS) per thread and auxiliary space complexity is O(1).
 */
void decrement(int id) {
    int prev;

    for (int i = 0; i < MAX_ITERATIONS; i++) {
        prev = counter--;
        std::cout << "decrementing id = " << id << ", previous = " 
             << prev << " current = " << counter << "\n";
    }
}

/**
 * @brief Entry point of the application.
 *
 * Spawns `MAX_THREADS` worker threads: threads with even IDs execute `increment(i)`, while
 * threads with odd IDs execute `decrement(i)`. Blocks until all threads complete via `join()`.
 * Because increments and decrements are balanced in count (`2 * 5` vs. `2 * 5`), a race-free
 * execution would leave `counter == 0`, whereas the actual final value is non-deterministic.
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
        if (i % 2 == 0) {
            tids[i] = std::thread(increment, i);
        } else {
            tids[i] = std::thread(decrement, i);
        }
    }

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i].join();
    }

    return 0;
}