/**
 * @file main.cpp
 * @brief Example driver demonstrating concurrent task submission and mutex-synchronized console logging using a 4-worker `ThreadPool`.
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include "pool.h"

/**
 * @brief Entry point that instantiates a 4-thread `ThreadPool`, enqueues 20 simulated tasks, and waits for completion via RAII destruction.
 *
 * Submits 20 lambda tasks capturing loop index `i` by value and `cout_mutex` by reference. Each
 * worker serializes its status line to `std::cout` under `std::lock_guard<std::mutex>` so
 * concurrent logs never interleave, then sleeps for 100 ms to simulate CPU/I/O work. When `main()`
 * returns, `pool`'s destructor (`~ThreadPool()`) drains all remaining queued tasks and joins all
 * 4 worker threads before process exit.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 *
 * @note Total wall-clock runtime for 20 tasks of 100 ms across 4 worker threads is approximately
 *       500 ms (5 waves of 4 concurrent tasks).
 */
int main(int argc, char* argv[]) {
    // Create a thread pool with 4 threads
    ThreadPool pool(4);
    std::mutex cout_mutex;

    // Enqueue tasks for execution
    for (int i = 0; i < 20; ++i) {
        pool.enqueue([i, &cout_mutex] {
            {
                std::lock_guard<std::mutex> lock(cout_mutex);
                std::cout << "Task " << i << " is running on thread "
                          << std::this_thread::get_id() << '\n';
            }
            // Simulate some work
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        });
    }

    return 0;
}