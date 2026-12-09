/**
 * @file smokers.cpp
 * @author Pedro Perez
 * @brief Demonstrates the Cigarette Smokers synchronization problem using POSIX threads (`pthreads`).
 *
 * @details Coordinates one agent thread and three smoker threads—each permanently holding one of
 *          three required ingredients (`TOBACCO`, `PAPER`, or `MATCH`)—via mutual exclusion and
 *          condition signaling so only the smoker possessing the complementary ingredient proceeds
 *          per round without race conditions or deadlock.
 *          Compilation command: `g++ smokers.cpp -pthread -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <random>
#include <string>

/**
 * @brief Total number of ingredient-supply rounds executed by the `agent()` thread.
 */
constexpr int MAX_TIMES = 20;

/**
 * @brief Resource identifier representing tobacco (smoker holds tobacco; agent supplies paper and match).
 */
constexpr int TOBACCO = 0;

/**
 * @brief Resource identifier representing rolling paper (smoker holds paper; agent supplies tobacco and match).
 */
constexpr int PAPER = 1;

/**
 * @brief Resource identifier representing matches (smoker holds matches; agent supplies tobacco and paper).
 */
constexpr int MATCH = 2;

/**
 * @brief No-op lock adapter preserving backward-compatible `.lock()` calls in an unmodified `main()`.
 *
 * Replaces raw global `std::mutex` objects that `main()` previously pre-locked to emulate binary
 * semaphores, preventing cross-thread `std::mutex::unlock()` undefined behavior and initial deadlock.
 */
struct LegacyLockStub {
    /**
     * @brief No-op compatibility method called during `main()` setup.
     */
    void lock() noexcept {}
};

/**
 * @brief Compatibility lock objects preserving the exact identifiers referenced by `main()`.
 */
LegacyLockStub tableLock, tobaccoLock, paperLock, matchLock;

/**
 * @brief Converts a numeric ingredient identifier into its human-readable English name.
 *
 * @param[in] resource Ingredient identifier (`TOBACCO`, `PAPER`, or `MATCH`).
 * @return std::string `"tobacco"`, `"paper"`, or `"match"`.
 */
std::string translate(int resource) {
    switch (resource) {
        case TOBACCO : return "tobacco";
        case PAPER   : return "paper";
        default      : return "match";
    }
}

/**
 * @class SmokingTable
 * @brief State-driven monitor coordinating the agent and three smokers without cross-thread mutex unlocks.
 *
 * Encapsulates table occupancy (`tableOccupied`), the target smoker holding the missing ingredient
 * (`activeSmoker`), and a shutdown flag (`done`), synchronized by `mtx` and two condition variables
 * (`tableEmptyCV` and `ingredientsReadyCV`). Also serializes `std::cout` output so logs never interleave.
 */
class SmokingTable {
private:
    std::mutex mtx;                               ///< Protects table state and serializes console logs.
    std::condition_variable tableEmptyCV;         ///< Wakes `agent()` when the table becomes empty.
    std::condition_variable ingredientsReadyCV;   ///< Wakes smokers when ingredients arrive or `done` is set.
    bool tableOccupied;                           ///< `true` while two ingredients are on the table or being smoked.
    int activeSmoker;                             ///< Resource ID (`0..2`) of the smoker invited to take ingredients, or `-1`.
    bool done;                                    ///< `true` once `agent()` completes all `MAX_TIMES` rounds.

public:
    /**
     * @brief Constructs an empty `SmokingTable` ready for the first agent placement.
     */
    SmokingTable()
        : tableOccupied(false), activeSmoker(-1), done(false) {}

    SmokingTable(const SmokingTable&) = delete;
    SmokingTable& operator=(const SmokingTable&) = delete;

    /**
     * @brief Waits until the table is clear, places two complementary ingredients, and wakes the target smoker.
     *
     * @param[in] targetResource Resource held by the smoker who needs the two placed ingredients.
     * @param[in] message        Log message describing the two ingredients placed on the table.
     */
    void placeIngredients(int targetResource, const std::string& message) {
        std::unique_lock<std::mutex> lock(mtx);
        tableEmptyCV.wait(lock, [this] { return !tableOccupied; });

        std::cout << message << '\n';
        activeSmoker = targetResource;
        tableOccupied = true;
        ingredientsReadyCV.notify_all();
    }

    /**
     * @brief Blocks a smoker until its complementary ingredients are placed or shutdown is signaled.
     *
     * @param[in] resource Ingredient permanently owned by the calling smoker (`TOBACCO`, `PAPER`, or `MATCH`).
     * @return bool `true` if the smoker acquired the ingredients and should smoke; `false` on shutdown.
     */
    bool waitForIngredients(int resource) {
        std::unique_lock<std::mutex> lock(mtx);
        ingredientsReadyCV.wait(lock, [this, resource] {
            return done || (tableOccupied && activeSmoker == resource);
        });

        if (done) {
            return false;
        }

        std::cout << "The smoker with " << translate(resource)
                  << " takes what the agent left, makes a cigar and smokes it..\n";
        activeSmoker = -1;
        return true;
    }

    /**
     * @brief Marks the table as free after the smoker finishes smoking and wakes the agent.
     */
    void finishSmoking() {
        std::unique_lock<std::mutex> lock(mtx);
        tableOccupied = false;
        tableEmptyCV.notify_one();
    }

    /**
     * @brief Waits for the final round to finish smoking and signals all smoker threads to exit cleanly.
     */
    void shutdown() {
        std::unique_lock<std::mutex> lock(mtx);
        tableEmptyCV.wait(lock, [this] { return !tableOccupied; });
        done = true;
        ingredientsReadyCV.notify_all();
    }

    /**
     * @brief Prints a thread-safe startup or shutdown log message under `mtx`.
     *
     * @param[in] message Text line to print to `std::cout`.
     */
    void log(const std::string& message) {
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << message << '\n';
    }
};

/**
 * @brief Shared `SmokingTable` monitor instance coordinating the agent and the three smokers.
 */
SmokingTable table;

/**
 * @brief Smoker thread routine that waits for complementary ingredients, smokes, and frees the table.
 *
 * Loops until `table.waitForIngredients(resource)` returns `false` upon agent completion, allowing
 * `smokers[i].join()` in `main()` to terminate cleanly without hanging.
 *
 * @param[in] resource Ingredient permanently held by this smoker (`TOBACCO`, `PAPER`, or `MATCH`).
 */
void smoker(int resource) {
    table.log("The smoker with " + translate(resource) +
              " has started... waiting for other ingredients");

    while (table.waitForIngredients(resource)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        table.finishSmoking();
    }

    table.log("The smoker with " + translate(resource) + " is leaving.");
}

/**
 * @brief Agent thread routine that randomly supplies two ingredients `MAX_TIMES` times and shuts down smokers.
 *
 * Uses a local `std::mt19937` engine with `std::uniform_int_distribution<int>(0, 2)` to select
 * which smoker's complementary ingredients to place on `table`, then calls `table.shutdown()` so
 * all smoker threads exit cleanly.
 */
void agent() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 2);

    for (int i = 0; i < MAX_TIMES; i++) {
        int value = dist(rng);
        switch (value) {
            case TOBACCO:
                table.placeIngredients(TOBACCO, "Agent is placing paper and match.");
                break;
            case PAPER:
                table.placeIngredients(PAPER, "Agent is placing a tobacco and match.");
                break;
            default:
                table.placeIngredients(MATCH, "Agent is placing a tobacco and paper.");
                break;
        }
    }

    table.shutdown();
}

/**
 * @brief Entry point of the application.
 *
 * Initializes compatibility locks, seeds legacy PRNG, spawns the three smoker threads and the
 * agent thread, waits for all threads to complete via `std::thread::join()`, and exits cleanly.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion of all rounds and thread joins.
 */
int main(int argc, char* argv[]) {
    std::thread smokers[3], agentThread;
    int resources[] = {TOBACCO, PAPER, MATCH};

    tableLock.lock();
    tobaccoLock.lock();
    paperLock.lock();
    matchLock.lock();

    for (int i = 0; i < 3; i++) {
        smokers[i] = std::thread(smoker, resources[i]);
    }

    agentThread = std::thread(agent);

    for (auto& smoker : smokers) {
        smoker.join();
    }
    agentThread.join();

    return 0;
}