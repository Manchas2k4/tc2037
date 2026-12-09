/**
 * @file readers-writers.cpp
 * @author Pedro Perez
 * @brief Demonstrates the Readers-Writers synchronization problem using POSIX threads (`pthreads`).
 *
 * @details Coordinates concurrent reader and writer threads accessing a shared resource
 *          through mutual exclusion (`pthread_mutex_t`) and condition variables (`pthread_cond_t`),
 *          allowing simultaneous shared reads while enforcing exclusive write access without
 *          race conditions or starvation.
 *          Compilation command: `g++ readers-writers.cpp -pthread -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <random>

/**
 * @brief Total number of concurrent reader threads spawned by `main()`.
 */
constexpr int MAX_READERS = 15;

/**
 * @brief Total number of concurrent writer threads spawned by `main()`.
 */
constexpr int MAX_WRITERS = 5;

/**
 * @brief Number of read or write cycles each thread performs before terminating.
 */
constexpr int MAX_TIMES = 5;

/**
 * @brief Upper bound (in seconds) for the random idle interval between consecutive read/write attempts.
 */
constexpr int MAX_SLEEP_TIME = 5;

/**
 * @class RWMonitor
 * @brief Starvation-free Readers-Writers synchronization monitor using a mutex and two condition variables.
 *
 * Encapsulates active/waiting reader and writer counters protected by `condLock_`:
 * - Writers wait while another writer is active (`writers == 1`) or readers are reading (`readers > 0`).
 * - Arriving readers yield to active or waiting writers (`writers == 1 || waitingwriters > 0`) to prevent
 *   writer starvation, while `endWriting()` wakes all queued readers (`canRead.notify_all()`) when available
 *   to prevent reader starvation.
 */
class RWMonitor {
private:
    int readers;                        ///< Number of threads currently holding shared read access (`>= 0`).
    int writers;                        ///< Number of threads currently holding exclusive write access (`0` or `1`).
    int waitingreaders;                 ///< Number of reader threads currently blocked on `canRead`.
    int waitingwriters;                 ///< Number of writer threads currently blocked on `canWrite`.
    std::mutex condLock_;                ///< Serializes all access to monitor counters and `std::cout` logs.
    std::condition_variable canRead;    ///< Condition variable on which blocked readers wait.
    std::condition_variable canWrite;   ///< Condition variable on which blocked writers wait.

public:
    /**
     * @brief Constructs an idle `RWMonitor` with zero active or waiting threads.
     */
    RWMonitor()
        : readers(0), writers(0), waitingreaders(0), waitingwriters(0) {}

    RWMonitor(const RWMonitor&) = delete;
    RWMonitor& operator=(const RWMonitor&) = delete;

    /**
     * @brief Acquires shared read access in the monitor.
     *
     * Logs a waiting notice only if the reader must block on `canRead` due to an active or
     * queued writer; once admitted, increments `readers` and logs read entry.
     *
     * @param[in] id Logical identifier of the calling reader thread.
     */
    void beginReading(int id) {
        std::unique_lock<std::mutex> lock(condLock_);
        while (writers == 1 || waitingwriters > 0) {
            std::cout << "Reader " << id << " is waiting to read\n";
            waitingreaders++;
            canRead.wait(lock);
            waitingreaders--;
        }

        /****** CRITICAL SECTION ******/
        readers++;
        std::cout << "Reader " << id << " is now reading\n";
    }

    /**
     * @brief Releases shared read access in the monitor.
     *
     * Decrements `readers` under `condLock_`. Wakes one queued writer via `canWrite.notify_one()`
     * when the last active reader exits (`readers == 0`).
     *
     * @param[in] id Logical identifier of the calling reader thread.
     *
     * @pre The calling thread must have previously acquired read access via `beginReading(id)`.
     */
    void endReading(int id) {
        std::unique_lock<std::mutex> lock(condLock_);
        readers--;
        if (readers == 0) {
            canWrite.notify_one();
        }
        std::cout << "Reader " << id << " has finished reading\n";
    }

    /**
     * @brief Acquires exclusive write access in the monitor.
     *
     * Logs a waiting notice only if the writer must block on `canWrite` due to an active writer
     * or active readers; once admitted, sets `writers = 1` and logs write entry.
     *
     * @param[in] id Logical identifier of the calling writer thread.
     */
    void beginWriting(int id) {
        std::unique_lock<std::mutex> lock(condLock_);
        while (writers == 1 || readers > 0) {
            std::cout << "Writer " << id << " is waiting to write\n";
            waitingwriters++;
            canWrite.wait(lock);
            waitingwriters--;
        }

        /****** CRITICAL SECTION ******/
        writers = 1;
        std::cout << "Writer " << id << " is writing\n";
    }

    /**
     * @brief Releases exclusive write access in the monitor.
     *
     * Resets `writers = 0` under `condLock_`. Wakes all queued readers if any are waiting
     * (`waitingreaders > 0`), or wakes one queued writer otherwise.
     *
     * @param[in] id Logical identifier of the calling writer thread.
     *
     * @pre The calling thread must have previously acquired exclusive write access via `beginWriting(id)`.
     */
    void endWriting(int id) {
        std::unique_lock<std::mutex> lock(condLock_);
        writers = 0;
        if (waitingreaders > 0) {
            canRead.notify_all();
        } else {
            canWrite.notify_one();
        }
        std::cout << "Writer " << id << " has finished writing\n";
    }
};

/**
 * @brief Shared Readers-Writers monitor instance coordinating all reader and writer threads.
 */
RWMonitor monitor;

/**
 * @brief Computes a thread-safe random sleep duration in `[1, MAX_SLEEP_TIME]` seconds.
 *
 * Uses a `thread_local` Mersenne Twister engine seeded per thread to avoid data races
 * inherent to concurrent `std::rand()` calls.
 *
 * @param[in] id Logical thread identifier mixed into the per-thread PRNG seed.
 * @return int Random idle interval in seconds (`1 .. MAX_SLEEP_TIME`).
 */
int randomSleepSeconds(int id) {
    thread_local std::mt19937 rng(std::random_device{}() + static_cast<unsigned int>(id));
    std::uniform_int_distribution<int> dist(1, MAX_SLEEP_TIME);
    return dist(rng);
}

/************* CODE FOR READERS *************/

/**
 * @brief Reader thread routine executing `MAX_TIMES` simulated read cycles.
 *
 * @param[in] id Logical identifier of the reader thread.
 */
void reader(int id) {
    for (int i = 0; i < MAX_TIMES; i++) {
        monitor.beginReading(id);
        std::this_thread::sleep_for(std::chrono::seconds(1));
        monitor.endReading(id);
        std::this_thread::sleep_for(std::chrono::seconds(randomSleepSeconds(id)));
    }
}
/************* CODE FOR READERS *************/

/************* CODE FOR WRITERS *************/

/**
 * @brief Writer thread routine executing `MAX_TIMES` simulated exclusive write cycles.
 *
 * @param[in] id Logical identifier of the writer thread.
 */
void writer(int id) {
    for (int i = 0; i < MAX_TIMES; i++) {
        monitor.beginWriting(id);
        std::this_thread::sleep_for(std::chrono::seconds(3));
        monitor.endWriting(id);
        std::this_thread::sleep_for(std::chrono::seconds(randomSleepSeconds(id)));
    }
}
/************* CODE FOR WRITERS *************/

/**
 * @brief Entry point of the application.
 *
 * Seeds the C pseudo-random generator, spawns `MAX_READERS` reader threads and `MAX_WRITERS`
 * writer threads with unique sequential IDs (`0 .. MAX_READERS + MAX_WRITERS - 1`), waits for
 * all threads to finish via `std::thread::join()`, and exits.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all reader and writer threads.
 */
int main(int argc, char* argv[]) {
    std::thread threads[MAX_READERS + MAX_WRITERS];
    int ids[MAX_READERS + MAX_WRITERS];

    for (int i = 0; i < MAX_READERS + MAX_WRITERS; i++) {
        ids[i] = i;
    }

    int j = 0;
    for (int i = 0; i < MAX_READERS; i++) {
        threads[j] = std::thread(reader, ids[j]);
        j++;
    }

    for (int i = 0; i < MAX_WRITERS; i++) {
        threads[j] = std::thread(writer, ids[j]);
        j++;
    }

    for (int i = 0; i < MAX_READERS + MAX_WRITERS; i++) {
        threads[i].join();
    }

    return 0;
}