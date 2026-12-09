/**
 * @file intro06.cpp
 * @author Pedro Perez
 * @brief Demonstrates a reusable multi-phase thread barrier synchronization strategy in C++.
 *
 * @details Coordinates a fixed group of worker threads across multiple sequential execution phases,
 *          requiring every participating thread to reach the synchronization point before any thread
 *          proceeds to the next phase (implemented via a mutex, condition variable, and generation counter).
 *          Compilation command: `g++ -std=c++11 intro06.cpp -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>
#include <vector>
#include <chrono>

/**
 * @brief Total number of worker threads participating in the barrier synchronization.
 */
constexpr int MAX_THREADS = 4;

/**
 * @brief Number of sequential barrier phases each worker thread executes.
 */
constexpr int MAX_ITERATIONS = 3;

/**
 * @class Barrier
 * @brief Reusable sense/generation-based thread barrier for synchronizing a fixed number of threads across phases.
 *
 * Uses a `std::mutex`, `std::condition_variable`, and a monotonically increasing generation counter
 * to block arriving threads until all `threshold` threads reach `wait()`, preventing both spurious
 * wakeups and premature re-entry across consecutive iterations.
 */
class Barrier {
private:
    std::mutex mtx;               ///< Protects `count` and `generation`.
    std::condition_variable cv;   ///< Wakes waiting threads when `count` reaches `threshold`.
    int threshold;                ///< Total number of threads required to trip the barrier.
    int count;                    ///< Number of threads currently waiting in the active phase.
    int generation;               ///< Phase counter incremented each time all threads arrive.

public:
    /**
     * @brief Constructs a reusable `Barrier` for a fixed participant count.
     *
     * @param[in] threshold Number of threads that must call `wait()` before any are released.
     * @pre `threshold >= 1`.
     */
    explicit Barrier(int threshold)
        : threshold(threshold), count(0), generation(0) {}

    Barrier(const Barrier&) = delete;
    Barrier& operator=(const Barrier&) = delete;

    /**
     * @brief Blocks the calling thread until all `threshold` threads have invoked `wait()`.
     *
     * The first `threshold - 1` threads block on `cv` waiting for `generation` to advance.
     * The final thread resets `count`, increments `generation`, and notifies all waiting threads.
     * Releases `mtx` immediately upon return so downstream work or I/O does not contend on the barrier lock.
     */
    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        int current_gen = generation;
        count++;

        if (count == threshold) {
            count = 0;
            generation++;
            cv.notify_all();
        } else {
            cv.wait(lock, [this, current_gen] { return current_gen != generation; });
        }
    }
};

/**
 * @brief Worker thread routine executing simulated work followed by multi-phase barrier synchronization.
 *
 * Generates a thread-local random sleep offset without data races, then loops `MAX_ITERATIONS` times:
 * 1. Logs pre-barrier arrival under `display_mtx` via RAII `std::lock_guard`.
 * 2. Simulates variable-duration work with `std::this_thread::sleep_for()`.
 * 3. Synchronizes at `barrier.wait()` (releasing the barrier mutex before console I/O).
 * 4. Logs post-barrier progress under `display_mtx`.
 *
 * @param[in]      id          Zero-based logical thread identifier in `[0, MAX_THREADS - 1]`.
 * @param[in,out]  barrier     Shared reusable `Barrier` instance coordinating all worker threads.
 * @param[in,out]  display_mtx Shared `std::mutex` serializing `std::cout` output across threads.
 */
void task(int id, Barrier& barrier, std::mutex& display_mtx) {
    thread_local std::mt19937 rng(std::random_device{}() + static_cast<unsigned int>(id));
    std::uniform_int_distribution<int> dist(0, 4);
    int sleep_sec = dist(rng) + id;

    for (int i = 0; i < MAX_ITERATIONS; i++) {
        {
            std::lock_guard<std::mutex> io_lock(display_mtx);
            std::cout << "id = " << id << " before the barrier.\n"
                      << "Thread " << id << " going to sleep for " << sleep_sec << " seconds\n\n";
        }

        std::this_thread::sleep_for(std::chrono::seconds(sleep_sec));

        barrier.wait();

        {
            std::lock_guard<std::mutex> io_lock(display_mtx);
            std::cout << "\t\tid = " << id << " step=" << i << " after the barrier.\n";
        }
    }
}

/**
 * @brief Entry point of the application.
 *
 * Instantiates the shared `Barrier` and output mutex, spawns `MAX_THREADS` worker threads
 * executing `task()`, waits for all threads to complete all `MAX_ITERATIONS` synchronized
 * phases via `std::thread::join()`, and exits cleanly.
 *
 * @return int Returns 0 upon successful completion of all worker threads.
 */
int main() {
    Barrier barrier(MAX_THREADS);
    std::mutex display_mtx;
    std::thread tids[MAX_THREADS];

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i] = std::thread(task, i, std::ref(barrier), std::ref(display_mtx));
    }

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i].join();
    }

    return 0;
}