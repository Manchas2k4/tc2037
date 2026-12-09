/**
 * @file intro05.cpp
 * @author Pedro Perez
 * @brief Demonstrates barrier synchronization where multiple threads wait at a common rendezvous point before proceeding.
 *
 * @details Implements a multi-threaded barrier pattern in C++11 or later so that all participating
 *          worker threads reach the synchronization point prior to continuing execution.
 *          Compilation command: `g++ -std=c++11 intro05.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>

/**
 * @brief Total number of worker threads that must reach the barrier before any can proceed.
 */
const int MAX_THREADS = 4;

/**
 * @class Barrier
 * @brief Reusable multi-phase synchronization barrier for a fixed number of threads.
 *
 * Blocks arriving threads until all expected participants invoke `arrive_and_wait()`,
 * then increments the internal phase `generation` and resets the arrival `count` so the
 * barrier can be safely reused across consecutive synchronization phases without race conditions.
 */
class Barrier {
private:
    std::mutex mtx_;               ///< Protects internal arrival count and generation phase.
    std::condition_variable cv_;   ///< Signals waiting threads when the current phase completes.
    int threshold_;                ///< Number of threads required to trip the barrier.
    int count_;                    ///< Current number of threads waiting in the active phase.
    int generation_;               ///< Phase counter distinguishing consecutive barrier cycles.

public:
    /**
     * @brief Constructs a reusable barrier for `num_threads` participants.
     * @param num_threads Total number of threads that must arrive at each phase.
     */
    explicit Barrier(int num_threads)
        : threshold_(num_threads), count_(0), generation_(0) {}

    /**
     * @brief Blocks the calling thread until all `threshold_` threads have reached this point.
     *
     * Captures the active `generation_` prior to waiting so that fast threads entering a
     * subsequent barrier phase cannot interfere with threads still waking up from the current phase.
     * The final thread to arrive resets `count_`, advances `generation_`, unlocks `mtx_`, and
     * notifies all waiting threads via `cv_.notify_all()`.
     */
    void arrive_and_wait() {
        std::unique_lock<std::mutex> lock(mtx_);
        int gen = generation_;
        count_++;

        if (count_ == threshold_) {
            count_ = 0;
            generation_++;
            lock.unlock();
            cv_.notify_all();
        } else {
            cv_.wait(lock, [this, gen] { return gen != generation_; });
        }
    }
};

/**
 * @brief Global reusable barrier coordinating all `MAX_THREADS` worker threads.
 */
Barrier barrier(MAX_THREADS);

/**
 * @brief Mutual exclusion primitive guarding console output (`std::cout`).
 */
std::mutex display;

/**
 * @brief Worker function simulating variable-duration work followed by a thread synchronization barrier.
 *
 * Uses a `thread_local` Mersenne Twister PRNG (`std::mt19937`) seeded with `std::random_device` to compute
 * a thread-safe random sleep duration in `[id, id + 4]` seconds. Logs pre-barrier status under
 * `std::lock_guard<std::mutex>`, sleeps, synchronizes at `barrier.arrive_and_wait()`, and logs
 * post-barrier completion under `display` protection.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (`0` to `MAX_THREADS - 1`).
 *
 * @note Time complexity is O(1) excluding sleep and barrier wait times; auxiliary space complexity is O(1).
 */
void task(int id) {
    thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 4);
    int sleep = dist(rng) + id;

    {
        std::lock_guard<std::mutex> lock(display);
        std::cout << "id=" << id << " before the barrier.\n"
                  << "Thread " << id << " going to sleep for " << sleep << " seconds\n\n";
    }

    std::this_thread::sleep_for(std::chrono::seconds(sleep));

    barrier.arrive_and_wait();

    {
        std::lock_guard<std::mutex> lock(display);
        std::cout << "id=" << id << " after the barrier.\n";
    }
}

/**
 * @brief Entry point of the application.
 *
 * Spawns `MAX_THREADS` worker threads executing `task(i)` concurrently and blocks until all
 * threads pass the barrier and terminate via `join()`.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @throws std::system_error If the operating system fails to spawn any thread, if `join()` fails,
 *                           or if mutex locking fails.
 */
int main(int argc, char* argv[]) {
    std::thread tids[MAX_THREADS];

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i] = std::thread(task, i);
    }

    for (int i = 0; i < MAX_THREADS; i++) {
        tids[i].join();
    }

    return 0;
}
