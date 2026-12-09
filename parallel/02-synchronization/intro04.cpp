/**
 * @file intro04.cpp
 * @author Pedro Perez
 * @brief Demonstrates synchronized turn-taking alternation between increment and decrement threads on a shared variable.
 *
 * @details Contrasts with `intro03.cpp` by enforcing strict alternation between producer/incrementer
 *          and consumer/decrementer worker threads in C++11 or later.
 *          Compilation command: `g++ -std=c++11 intro04.cpp -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>

/**
 * @brief Shared global counter alternating between `0` and `-1` across synchronized turn-taking steps.
 */
int counter = 0;

/**
 * @brief Total number of worker threads spawned (split evenly between incrementers and decrementers).
 */
const int MAX_THREADS = 4;

/**
 * @brief Number of increment or decrement operations performed per worker thread.
 */
const int MAX_ITERATIONS = 5;

/**
 * @brief Mutual exclusion primitive protecting `counter`, `can_decrement`, and `std::cout`.
 */
std::mutex mtx;

/**
 * @brief Condition variable used to coordinate turn-taking between `increment()` and `decrement()` threads.
 */
std::condition_variable cv;

/**
 * @brief Turn flag indicating whether a `decrement()` thread (`true`) or an `increment()` thread (`false`) may proceed.
 */
bool can_decrement = true;

/**
 * @brief Worker function that waits for the increment turn, increments `counter`, and notifies waiting threads.
 *
 * Executes `MAX_ITERATIONS` iterations. On each iteration, acquires `mtx` via `std::unique_lock`,
 * blocks on `cv` until `can_decrement` becomes `false` (guarding against spurious wakeups),
 * increments `counter`, logs the transition to `std::cout`, sets `can_decrement = true`,
 * unlocks `mtx`, and wakes all waiting threads via `cv.notify_all()`.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (even indices in `0..MAX_THREADS - 1`).
 *
 * @note Time complexity is O(MAX_ITERATIONS) per thread (serialized at the critical section) and
 *       auxiliary space complexity is O(1).
 */
void increment(int id) {
    for (int i = 0; i < MAX_ITERATIONS; i++) {
        std::unique_lock<std::mutex> lock(mtx);
        // Wait until it is increment's turn (can_decrement == false)
        cv.wait(lock, [] { return !can_decrement; });

        int prev = counter++;
        std::cout << "incrementing id = " << id << ", previous = "
                  << prev << " current = " << counter << "\n";

        can_decrement = true;
        lock.unlock();
        cv.notify_all();
    }
}

/**
 * @brief Worker function that waits for the decrement turn, decrements `counter`, and notifies waiting threads.
 *
 * Executes `MAX_ITERATIONS` iterations. On each iteration, acquires `mtx` via `std::unique_lock`,
 * blocks on `cv` until `can_decrement` becomes `true` (guarding against spurious wakeups),
 * decrements `counter`, logs the transition to `std::cout`, sets `can_decrement = false`,
 * unlocks `mtx`, and wakes all waiting threads via `cv.notify_all()`.
 *
 * @param id Logical zero-based identifier assigned to the worker thread (odd indices in `0..MAX_THREADS - 1`).
 *
 * @note Time complexity is O(MAX_ITERATIONS) per thread (serialized at the critical section) and
 *       auxiliary space complexity is O(1).
 */
void decrement(int id) {
    for (int i = 0; i < MAX_ITERATIONS; i++) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [] { return can_decrement; });

        int prev = counter--;
        std::cout << "decrementing id = " << id << ", previous = "
                  << prev << " current = " << counter << "\n";

        can_decrement = false;
        lock.unlock();
        cv.notify_all();
    }
}

/**
 * @brief Entry point of the application.
 *
 * Intended to spawn `MAX_THREADS` worker threads (even IDs executing `increment()`, odd IDs executing
 * `decrement()`) and block until all threads finish via `join()`.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all worker threads.
 *
 * @warning Contains a leftover call to `add_lock.lock()`, which is undeclared in this translation unit
 *          and prevents compilation.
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