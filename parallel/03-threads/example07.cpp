/**
 * @file example07.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel bottom-up Merge Sort using ping-pong buffers and C++11 `std::thread` workers.
 *
 * @details Sorts an integer array of size $N$ in ascending order via iterative bottom-up merge passes
 *          (`block_size = 2, 4, 8, ...`) across up to `std::thread::hardware_concurrency()` worker threads.
 *          In each pass, workers merge disjoint strided pairs of adjacent sorted runs between alternating
 *          ping-pong buffers (`A` and `B`) without lock contention, join before advancing to the next
 *          run width, and report the average sorting runtime across `N` benchmark iterations.
 *          Compilation command: `g++ -std=c++11 -o app example07.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <thread>
#include <cstdlib>
#include <cstring>
#include "utils.h"

/**
 * @brief Number of elements in the dynamically allocated integer array (`1e7`, ~40 MB per buffer).
 */
const int SIZE = 10000000; //1e7

/**
 * @brief Number of worker threads queried from hardware concurrency at startup (falls back to 4 if unavailable).
 */
const int THREADS = (std::thread::hardware_concurrency() > 0)
                        ? static_cast<int>(std::thread::hardware_concurrency())
                        : 4;

/**
 * @brief Worker routine that merges strided pairs of adjacent sorted runs of length `block_size / 2` from `A` into `B`.
 *
 * Iterates through block indices `index, index + threads_required, index + 2 * threads_required, ...`,
 * merging the two sorted halves `[start, mid]` and `[mid + 1, end]` from source buffer `A` into
 * destination buffer `B`. If a trailing partial block lacks a right subarray (`start <= end && end <= mid`),
 * copies the remaining sorted run `A[start .. end]` into `B[start .. end]` before returning.
 *
 * @param[in]  A                Pointer to the source buffer containing sorted runs of length `block_size / 2`.
 * @param[out] B                Pointer to the destination buffer receiving merged runs of length `block_size`.
 * @param[in]  size             Total number of elements in `A` and `B`.
 * @param[in]  index            Initial logical block index assigned to this worker (`0 <= index < threads_required`).
 * @param[in]  block_size       Combined target length of the two adjacent runs being merged (a power of two: `2, 4, 8, ...`).
 * @param[in]  threads_required Stride between consecutive block indices processed by this worker.
 *
 * @pre `A` and `B` must point to distinct, non-overlapping buffers of `size` elements.
 * @note Time complexity per pass across all workers is O(size) and auxiliary space complexity is O(1).
 */
void merge_task(int *A, int *B, int size, 
        int index, int block_size, int threads_required) {
            
    int start, mid, end, i, j, k;

    while (index < size) {
        start = index * block_size;
        mid = start + (block_size / 2) - 1;
        end = start + block_size - 1;
        
        i = start;
        j = mid + 1;
        k = start;
        
        if (end > (size - 1)) {
            end = size - 1;
        }
        
        if (start <= end && end <= mid) {
            while (i <= end) {
                B[k++] = A[i++];
            }
            return;
        }
        
        while (i <= mid && j <= end) {
            if (A[i] <= A[j]) {
                B[k++] = A[i++];
            } else {
                B[k++] = A[j++];
            }
        }
        
        while (i <= mid) {
            B[k++] = A[i++];
        }
        
        while (j <= end) {
            B[k++] = A[j++];
        }

        index += threads_required;
    }
}

/**
 * @brief Sorts `array[0 .. size - 1]` in ascending order using parallel bottom-up Merge Sort.
 *
 * Allocates a temporary ping-pong buffer `temp` initialized with a copy of `array`, then executes
 * $\lceil \log_2(\text{size}) \rceil$ iterative merge passes (`block_size = 2, 4, 8, ...`), swapping
 * source (`A`) and destination (`B`) pointers after each pass. At each pass, spawns `threads_required`
 * `std::thread` workers executing `merge_task()` over disjoint block indices and joins them before
 * advancing to the next `block_size`. If the total number of passes is odd (`A != array`), copies
 * the final sorted buffer back into `array` before freeing `temp`.
 *
 * @param[in,out] array Pointer to the integer array to be sorted in place.
 * @param[in]     size  Total number of elements in `array`.
 *
 * @note Time complexity is O((size log size) / P) with P active threads, and auxiliary space
 *       complexity is O(size) for the temporary ping-pong buffer.
 */
void parallel_merge_sort(int *array, int size) {
    int *temp, *A, *B, threads_required;
    std::thread *threads; 

    temp = new int[size];
    std::memcpy(temp, array, sizeof(int) * size);
    
    A = array;
    B = temp;

    for (int block_size = 2; block_size < (2 * size); block_size *= 2) {
        threads_required = std::min((int) (THREADS - 1), size / block_size);
        if (size % block_size > 0) {
            threads_required++;
        }
        
        threads = new std::thread[threads_required];
        for (int i = 0; i < threads_required; i++) {
            threads[i] = std::thread(merge_task, A, B, size, i, block_size, threads_required);
        }

        for (int i = 0; i < threads_required; i++) {
            threads[i].join();
        }

        delete [] threads;
        
        A = (A == array)? temp : array;
        B = (B == array)? temp : array;
    }

    if (A != array) {
        std::memcpy(array, A, sizeof(int) * size);
    }
    
    delete [] temp;
}

/**
 * @brief Entry point of the parallel bottom-up Merge Sort benchmark.
 *
 * Allocates two `SIZE`-element integer arrays (`array` and `aux`), populates `array` with
 * pseudo-random values via `random_array()`, displays an initial preview via `display_array()`,
 * and runs `N` timed sorting iterations (where `N` is defined in `"utils.h"`). In each iteration,
 * copies the unsorted `array` into `aux` via `std::memcpy()`, runs `parallel_merge_sort(aux, SIZE)`,
 * accumulates elapsed wall-clock time in milliseconds, copies the sorted result back to `array`
 * for preview output, prints the average runtime, and releases heap allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *array, *aux;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    array = new int[SIZE];
    random_array(array, SIZE);
    display_array("before", array);

    aux = new int[SIZE];

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        std::memcpy(aux, array, sizeof(int) * SIZE);

        startTime = std::chrono::steady_clock::now();

        parallel_merge_sort(aux, SIZE);

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }

    std::memcpy(array, aux, sizeof(int) * SIZE);
    display_array("after", array);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    delete [] aux;
    return 0;
}