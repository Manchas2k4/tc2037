// =================================================================
//
// File: dinning-philosophers.cpp
// Author: Pedro Perez
// Description: This file implements the dining philosophers
//              synchronization problem using pthreads.
//              To compile: g++ dinning-philosophers.cpp -lpthread
//
// Copyright (c) 2024 by Tecnologico de Monterrey.
// All Rights Reserved. May be reproduced for any non-commercial
// purpose.
//
// =================================================================

#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <random>
#include <chrono>
#include <string>

/**
 * @brief Total number of philosopher threads seated around the circular table.
 */
constexpr int MAX_PHILOSOPHERS = 5;

/**
 * @brief Number of think-eat cycles each philosopher executes before leaving the table.
 */
constexpr int MAX_ITERATIONS = 5;

/**
 * @brief Upper bound (in milliseconds) for randomized thinking and eating durations (`1 .. MAX_SLEEP_TIME`).
 */
constexpr int MAX_SLEEP_TIME = 5000;

/**
 * @class DiningTable
 * @brief Deadlock-free monitor managing philosopher states and chopstick synchronization (Tanenbaum's solution).
 *
 * Encapsulates philosopher activity states (`THINKING`, `HUNGRY`, `EATING`), a monitor mutex
 * (`mutex_lock_`), per-philosopher condition variables (`chopsticks_`), and a dedicated output
 * mutex (`display_mtx_`) so state transitions are atomic and console logs never interleave.
 */
class DiningTable {
private:
    /**
     * @brief Possible activity states of a philosopher at the table.
     */
    enum class State { THINKING, HUNGRY, EATING };

    State state_[MAX_PHILOSOPHERS];                        ///< Current state of each philosopher (`0 .. MAX_PHILOSOPHERS - 1`).
    std::mutex mutex_lock_;                                ///< Serializes access to `state_[]` and condition waits.
    std::condition_variable chopsticks_[MAX_PHILOSOPHERS]; ///< Wakes hungry philosopher `i` when both neighbors stop eating.
    std::mutex display_mtx_;                               ///< Serializes `std::cout` output across concurrent threads.

    /**
     * @brief Returns the circular table index of the philosopher immediately to the left of `i`.
     *
     * @param[in] i Zero-based philosopher index in `[0, MAX_PHILOSOPHERS - 1]`.
     * @return int Left neighbor index `(i - 1 + MAX_PHILOSOPHERS) % MAX_PHILOSOPHERS`.
     */
    int left(int i) const noexcept {
        return (i == 0) ? (MAX_PHILOSOPHERS - 1) : (i - 1);
    }

    /**
     * @brief Returns the circular table index of the philosopher immediately to the right of `i`.
     *
     * @param[in] i Zero-based philosopher index in `[0, MAX_PHILOSOPHERS - 1]`.
     * @return int Right neighbor index `(i + 1) % MAX_PHILOSOPHERS`.
     */
    int right(int i) const noexcept {
        return (i == MAX_PHILOSOPHERS - 1) ? 0 : (i + 1);
    }

    /**
     * @brief Promotes philosopher `i` to `State::EATING` and notifies their condition variable if eligible.
     *
     * @param[in] i Zero-based philosopher index in `[0, MAX_PHILOSOPHERS - 1]`.
     *
     * @pre The caller must hold `mutex_lock_`.
     */
    void test(int i) {
        if (state_[i] == State::HUNGRY &&
            state_[left(i)] != State::EATING &&
            state_[right(i)] != State::EATING) {
            state_[i] = State::EATING;
            chopsticks_[i].notify_one();
        }
    }

public:
    /**
     * @brief Constructs a `DiningTable` with all philosophers initialized to `State::THINKING`.
     */
    DiningTable() {
        for (int i = 0; i < MAX_PHILOSOPHERS; i++) {
            state_[i] = State::THINKING;
        }
    }

    DiningTable(const DiningTable&) = delete;
    DiningTable& operator=(const DiningTable&) = delete;

    /**
     * @brief Atomically acquires both adjacent chopsticks for philosopher `i`.
     *
     * Marks philosopher `i` as `State::HUNGRY`, evaluates `test(i)`, and blocks on `chopsticks_[i]`
     * until neither adjacent neighbor is eating.
     *
     * @param[in] i Zero-based philosopher index in `[0, MAX_PHILOSOPHERS - 1]`.
     */
    void pickupChopsticks(int i) {
        std::unique_lock<std::mutex> lock(mutex_lock_);
        state_[i] = State::HUNGRY;
        test(i);
        while (state_[i] != State::EATING) {
            chopsticks_[i].wait(lock);
        }
    }

    /**
     * @brief Releases both chopsticks after philosopher `i` finishes eating and wakes eligible neighbors.
     *
     * Resets `state_[i]` to `State::THINKING` and invokes `test(left(i))` and `test(right(i))`.
     *
     * @param[in] i Zero-based philosopher index in `[0, MAX_PHILOSOPHERS - 1]`.
     *
     * @pre Philosopher `i` must currently be in `State::EATING`.
     */
    void returnChopsticks(int i) {
        std::unique_lock<std::mutex> lock(mutex_lock_);
        state_[i] = State::THINKING;
        test(left(i));
        test(right(i));
    }

    /**
     * @brief Prints a thread-safe status line to `std::cout` under `display_mtx_`.
     *
     * @param[in] message Status message to write to standard output.
     */
    void log(const std::string& message) {
        std::lock_guard<std::mutex> io_lock(display_mtx_);
        std::cout << message << '\n';
    }
};

/**
 * @brief Simulates a philosopher thinking for `sleepTime` milliseconds.
 *
 * @param[in] sleepTime Duration to sleep in milliseconds.
 */
void thinking(int sleepTime) {
    std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
}

/**
 * @brief Simulates a philosopher eating for `sleepTime` milliseconds.
 *
 * @param[in] sleepTime Duration to sleep in milliseconds.
 */
void eating(int sleepTime) {
    std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
}

/**
 * @brief Philosopher thread routine executing `MAX_ITERATIONS` cycles of thinking and eating.
 *
 * Uses a `thread_local` Mersenne Twister generator (`std::mt19937`) to sample random thinking
 * and eating durations in `[1, MAX_SLEEP_TIME]` ms without data races, coordinating chopstick
 * acquisition and console logging through `table`.
 *
 * @param[in]     id    Zero-based philosopher identifier in `[0, MAX_PHILOSOPHERS - 1]`.
 * @param[in,out] table Shared `DiningTable` monitor coordinating all philosophers.
 */
void philosopher(int id, DiningTable& table) {
    thread_local std::mt19937 rng(std::random_device{}() + static_cast<unsigned int>(id));
    std::uniform_int_distribution<int> dist(1, MAX_SLEEP_TIME);

    table.log("Philosopher " + std::to_string(id) + " is starting...");
    for (int i = 0; i < MAX_ITERATIONS; i++) {
        thinking(dist(rng));

        table.pickupChopsticks(id);
        table.log("Philosopher " + std::to_string(id) + " is eating");
        eating(dist(rng));
        table.returnChopsticks(id);

        table.log("Philosopher " + std::to_string(id) + " is thinking");
    }
}

/**
 * @brief Entry point of the application.
 *
 * Instantiates the shared `DiningTable` monitor, spawns `MAX_PHILOSOPHERS` concurrent threads
 * executing `philosopher()`, waits for all threads to finish via `std::thread::join()`, and exits.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all philosopher threads.
 */
int main(int argc, char* argv[]) {
    DiningTable table;
    std::vector<std::thread> threads;
    threads.reserve(MAX_PHILOSOPHERS);

    for (int i = 0; i < MAX_PHILOSOPHERS; i++) {
        threads.emplace_back(philosopher, i, std::ref(table));
    }

    for (auto& th : threads) {
        th.join();
    }

    return 0;
}