/**
 * @file example07.cpp
 * @author Pedro Perez
 * @brief Sequential Merge Sort implementation serving as a performance baseline for parallel speedup comparisons.
 *
 * @details Implements the divide-and-conquer Merge Sort algorithm (`O(n log n)` time complexity,
 *          `O(n)` auxiliary space) on a single thread. Its measured execution time provides the
 *          reference baseline ($T_1$) used to evaluate speedup and efficiency against parallel
 *          implementations (e.g., `std::thread`, OpenMP, or Intel TBB).
 *          Compilation command: `g++ -std=c++11 -o app example07.cpp`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include "utils.h"

/**
 * @brief Number of elements in the dynamically allocated integer arrays (`1e7`).
 */
const int SIZE = 10000000; //1e7

/**
 * @brief Subarray size threshold below which insertion sort replaces recursive splitting.
 */
const int CUTOFF = 32;

/**
 * @brief Sorts a small contiguous subarray `A[low .. high]` in-place using insertion sort.
 *
 * @param[in,out] A    Pointer to the integer array segment to sort.
 * @param[in]     low  Starting inclusive index of the subarray.
 * @param[in]     high Ending inclusive index of the subarray.
 *
 * @note Time complexity is O((high - low + 1)^2) and auxiliary space complexity is O(1).
 */
void insertion_sort(int *A, int low, int high) {
    for (int i = low + 1; i <= high; i++) {
        int key = A[i];
        int j = i - 1;
        while (j >= low && A[j] > key) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = key;
    }
}

/**
 * @brief Merges two adjacent sorted subarrays `src[low .. mid]` and `src[mid + 1 .. high]` into `dst[low .. high]`.
 *
 * @param[in]  src  Pointer to the source array containing two sorted contiguous subranges.
 * @param[out] dst  Pointer to the destination buffer receiving the merged sorted subrange.
 * @param[in]  low  Starting inclusive index of the left sorted subarray.
 * @param[in]  mid  Ending inclusive index of the left sorted subarray.
 * @param[in]  high Ending inclusive index of the right sorted subarray.
 *
 * @note Time complexity is O(high - low + 1) and auxiliary space complexity is O(1).
 */
void merge(const int *src, int *dst, int low, int mid, int high) {
    int i = low;
    int j = mid + 1;
    int k = low;

    while (i <= mid && j <= high) {
        if (src[i] <= src[j]) {
            dst[k++] = src[i++];
        } else {
            dst[k++] = src[j++];
        }
    }
    while (j <= high) {
        dst[k++] = src[j++];
    }
    while (i <= mid) {
        dst[k++] = src[i++];
    }
}

/**
 * @brief Recursively sorts `src[low .. high]` into `dst[low .. high]` by alternating buffer roles.
 *
 * Swaps `src` and `dst` at each recursive level so merged subarrays land directly in the
 * buffer expected by the parent level, eliminating intermediate `copy_array()` passes.
 * Falls back to `insertion_sort()` on `dst` once the subrange length reaches `CUTOFF`.
 *
 * @param[in,out] src  Source buffer for the current recursion level.
 * @param[in,out] dst  Destination buffer where the sorted subrange `dst[low .. high]` is produced.
 * @param[in]     low  Starting inclusive index of the current subproblem.
 * @param[in]     high Ending inclusive index of the current subproblem.
 */
void split(int *src, int *dst, int low, int high) {
    if ((high - low + 1) <= CUTOFF) {
        insertion_sort(dst, low, high);
        return;
    }

    int mid = low + ((high - low) / 2);
    // Swap src and dst roles so each recursive level writes into the other's input buffer
    split(dst, src, low, mid);
    split(dst, src, mid + 1, high);
    merge(src, dst, low, mid, high);
}

/**
 * @brief Sorts an integer array of length `size` in ascending order using optimized merge sort.
 *
 * Allocates scratch buffer `B`, initializes it once from `A`, invokes `split(B, A, 0, size - 1)`
 * so the final merge writes directly into `A`, and releases `B`.
 *
 * @param[in,out] A    Pointer to the integer array to sort in ascending order.
 * @param[in]     size Number of elements in `A`.
 */
void merge_sort(int *A, int size) {
    if (size <= 1) {
        return;
    }
    int *B = new int[size];
    memcpy(B, A, sizeof(int) * size);
    split(B, A, 0, size - 1);
    delete [] B;
}

/**
 * @brief Entry point of the application.
 *
 * Allocates `array` and `aux` of `SIZE` elements (`1e7`), populates `array` with pseudo-random
 * integers via `random_array()`, displays initial elements with `display_array()`, benchmarks
 * `merge_sort()` across `N` iterations (restoring `aux` from `array` via `memcpy` prior to each
 * timed run), copies the sorted output back to `array` for display, prints the average execution
 * time in milliseconds, and deallocates heap memory.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion and memory cleanup.
 *
 * @throws std::bad_alloc If the system lacks sufficient memory to allocate `array`, `aux`, or `B`.
 */
int main(int argc, char* argv[]) {
    int *array, *aux;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    array = new int[SIZE];
    random_array(array, SIZE);
    display_array("before", array);

    aux = new int[SIZE];

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        memcpy(aux, array, sizeof(int) * SIZE);

        start = std::chrono::steady_clock::now();

        merge_sort(aux, SIZE);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }

    memcpy(array, aux, sizeof(int) * SIZE);
    display_array("after", array);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    delete [] aux;
    return 0;
}
