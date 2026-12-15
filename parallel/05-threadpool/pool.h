/**
 * @file pool.h
 * @brief Fixed-size C++11 thread pool implementation backed by a mutex-synchronized FIFO task queue and condition variable.
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

/**
 * @class ThreadPool
 * @brief Manages a fixed pool of worker threads that asynchronously execute submitted callable tasks.
 *
 * Workers block on a `std::condition_variable` until tasks are enqueued via `enqueue()` or the
 * pool is shut down in `~ThreadPool()`. Tasks are popped in FIFO order under `queue_mutex` and
 * invoked outside the critical section so producers and sibling workers do not contend on the
 * queue lock during task execution.
 *
 * @note Thread-safety: `enqueue()` is safe to call concurrently from multiple producer threads.
 *       Destruction (`~ThreadPool()`) must not run concurrently with `enqueue()` and must not be
 *       invoked from inside one of the pool's own worker threads (which would deadlock on `join()`).
 */
class ThreadPool {
private:
    /** @brief Container holding the pool's worker `std::thread` instances. */
    std::vector<std::thread> threads;

    /** @brief Shutdown flag guarded by `queue_mutex`; when `true`, workers drain remaining tasks and exit. */
    bool stop;

    /** @brief FIFO queue of pending nullary callable tasks (`std::function<void()>`). */
    std::queue<std::function<void()>> tasks;

    /** @brief Mutual-exclusion lock protecting access to `tasks` and `stop`. */
    std::mutex queue_mutex;

    /** @brief Condition variable used to wake idle worker threads when new tasks arrive or shutdown begins. */
    std::condition_variable cv;

public:
    /**
     * @brief Constructs a `ThreadPool` and spawns at least one worker thread.
     *
     * Clamps `num_threads` to a minimum of `1` so the pool always has at least one active worker
     * even if `std::thread::hardware_concurrency()` returns `0`.
     *
     * @param[in] num_threads Requested number of worker threads to create (defaults to
     *                        `std::thread::hardware_concurrency()`).
     *
     * @post `threads` contains `std::max<std::size_t>(1, num_threads)` active joinable worker threads.
     * @throws std::system_error If the OS fails to spawn any worker thread.
     */
    explicit ThreadPool(std::size_t num_threads = std::thread::hardware_concurrency());

    /**
     * @brief Deleted copy constructor (thread pools manage unique OS thread and mutex handles).
     */
    ThreadPool(const ThreadPool&) = delete;

    /**
     * @brief Deleted copy assignment operator.
     */
    ThreadPool& operator=(const ThreadPool&) = delete;

    /**
     * @brief Signals all worker threads to stop, drains pending tasks, and joins every worker thread.
     *
     * Acquires `queue_mutex` to set `stop = true`, wakes all waiting workers via `cv.notify_all()`,
     * and blocks on `thread.join()` for each worker in `threads` until all queued tasks complete.
     *
     * @post All worker threads have terminated and been joined.
     * @warning If any enqueued task throws an uncaught exception, `std::terminate()` is called by the
     *          worker `std::thread`.
     */
    ~ThreadPool();

    /**
     * @brief Enqueues a nullary callable task for asynchronous execution by an available worker thread.
     *
     * Moves `task` into the internal FIFO queue under `queue_mutex` and notifies one waiting
     * worker via `cv.notify_one()`.
     *
     * @param[in] task Callable target with signature `void()` to execute asynchronously.
     *
     * @pre The pool destructor `~ThreadPool()` has not yet been entered (`stop == false`).
     * @throws std::runtime_error If called after the pool has begun shutting down (`stop == true`).
     * @note Enqueueing is O(1) amortized (excluding `std::function` heap allocation if the callable
     *       exceeds small-buffer optimization) and requires O(1) auxiliary space per task node.
     */
    void enqueue(std::function<void()> task);
};

/**
 * @brief Out-of-line inline constructor definition that initializes `threads` and launches the worker loop.
 *
 * Each worker thread loops indefinitely: acquires `queue_mutex`, sleeps on `cv.wait()` until
 * `!tasks.empty() || stop`, exits if `stop && tasks.empty()`, otherwise moves the front task out
 * of `tasks`, releases `queue_mutex`, and executes `task()`.
 *
 * @param[in] num_threads Requested number of worker threads to spawn (clamped to at least `1`).
 */
inline ThreadPool::ThreadPool(std::size_t num_threads)
    : threads(std::max<std::size_t>(1, num_threads)), stop(false) {
    const std::size_t worker_count = threads.size();
    for (std::size_t i = 0; i < worker_count; ++i) {
        threads[i] = std::thread([this] {
            while (true) {
                std::function<void()> task;
                // Unlock the queue before executing the task so other threads
                // can enqueue or dequeue concurrently.
                {
                    std::unique_lock<std::mutex> lock(queue_mutex);
                    cv.wait(lock, [this] {
                        return !tasks.empty() || stop;
                    });

                    if (stop && tasks.empty()) {
                        return;
                    }

                    task = std::move(tasks.front());
                    tasks.pop();
                }
                task();
            }
        });
    }
}

/**
 * @brief Out-of-line inline destructor definition that stops the pool and joins all worker threads.
 */
inline ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }

    cv.notify_all();

    for (std::thread& worker : threads) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

/**
 * @brief Out-of-line inline definition of `ThreadPool::enqueue()` that pushes `task` and wakes one worker.
 *
 * @param[in] task Callable object (`void()`) moved into the task queue.
 * @throws std::runtime_error If `stop` is already `true`.
 */
inline void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        if (stop) {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }
        tasks.emplace(std::move(task));
    }
    cv.notify_one();
}

#endif // THREAD_POOL_H

ThreadPool::~ThreadPool() {
    { 
        // Lock the queue to update the stop flag safely 
        unique_lock<mutex> lock(queue_mutex); 
        stop = true; 
    }

    // Notify all threads 
    cv.notify_all(); 

    // Joining all worker threads to ensure they have completed 
    // their tasks 
    for (auto& thread : threads) { 
        thread.join(); 
    } 
}

void ThreadPool::enqueue(function<void()> task) { 
    { 
        unique_lock<std::mutex> lock(queue_mutex); 
        tasks.emplace(move(task)); 
    } 
    cv.notify_one(); 
} 

#endif