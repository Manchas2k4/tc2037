/**
 * @file intro04.cpp
 * @author Pedro Perez
 * @brief Demonstrates how to partition and pass a contiguous block/range of data to a `std::thread`.
 *
 * @details Contains an introductory multithreading example illustrating static block decomposition
 *          across worker threads in C++11 or later.
 *          Compilation command: `g++ -std=c++11 -o app intro04.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>

/**
 * @brief Total number of worker threads to spawn for parallel block processing.
 */
const int THREADS = 4;

/**
 * @brief Number of consecutive elements (chunk size) assigned to each worker thread.
 */
const int BLOCK = 100;

/**
 * @brief Worker function executed concurrently by each thread over a half-open integer interval `[start, end)`.
 *
 * Logs the start of execution for thread `id`, prints all integers in the range `[start, end)`
 * separated by spaces to standard output (`std::cout`), and logs completion.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (`0` to `THREADS - 1`).
 * @param start Inclusive lower bound of the integer block assigned to this thread.
 * @param end Exclusive upper bound of the integer block assigned to this thread.
 *
 * @warning Unsynchronized concurrent writes to `std::cout` from multiple threads will cause
 *          interleaved and non-deterministic console output.
 * @note Time complexity is O(max(0, end - start)) per thread (specifically O(BLOCK)) and auxiliary space complexity is O(1).
 */
void task (int id, int start, int end) {
    std::cout << "id " << id << " has started.\n";
    for (int i = start; i < end; i++) {
        std::cout << i << " ";
    }
    std::cout << "\n";
    std::cout << "id " << id << " has ended.\n";
}

/**
 * @brief Entry point of the application.
 *
 * Partitions the global range `[0, THREADS * BLOCK)` into `THREADS` disjoint blocks of size `BLOCK`
 * (`[0, 100)`, `[100, 200)`, `[200, 300)`, `[300, 400)`), spawns one `std::thread` per block
 * executing `task(id, start, end)`, and blocks until all threads finish via `join()`.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @throws std::system_error If the operating system fails to spawn any thread or if `join()` fails.
 */
int main(int argc, char* argv[]) {
    std::thread threads[THREADS];

    for (int i = 0; i < THREADS; i++) {
        int id = i; 
        int start = i * BLOCK; 
        int end = (i + 1) * BLOCK; 
        threads[i] = std::thread(task, id, start, end);
    }

    for (int i = 0; i < THREADS; i++) {
        threads[i].join();
    }

    return 0;
}