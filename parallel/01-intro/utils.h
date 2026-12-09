/**
 * @file utils.h
 * @author Pedro Perez
 * @brief Provides utility functions for execution timing, parallel speedup calculation, and integer array initialization.
 *
 * @details Header-only utility module intended for performance benchmarking and array setup
 *          in sequential and multithreaded C++11+ programs.
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#ifndef UTILS_H
#define UTILS_H

#include <cstdio>
#include <random>

/**
 * @brief Default array size constant.
 */
const int N  = 10;

/**
 * @brief Fixed number of leading elements printed by `display_array()`.
 */
const int DISPLAY = 50;

/**
 * @brief Inclusive upper bound for generated and wrapped integer values (`[1, TOP_VALUE]`).
 */
const int TOP_VALUE = 10000;

/**
 * @brief Populates an integer array with pseudo-random values uniformly distributed in `[1, TOP_VALUE]`.
 *
 * Validates that `array` is non-null and `size` is positive before generating elements using
 * a default-seeded `std::default_random_engine` and `std::uniform_int_distribution<int>`.
 * Because the engine uses its default seed, every call produces the same deterministic sequence.
 *
 * @param array Pointer to the destination integer array of at least `size` elements.
 * @param size Number of elements to populate. If `array == nullptr` or `size <= 0`, returns immediately.
 *
 * @pre When `array != nullptr` and `size > 0`, `array` must point to a writable buffer of at least `size` integers.
 * @note Time complexity is O(max(0, size)) and auxiliary space complexity is O(1).
 */
void random_array(int *array, int size) {
    if (array == nullptr || size <= 0) {
        return;
    }
    
    std::default_random_engine generator;
    std::uniform_int_distribution<int> distribution(1, TOP_VALUE);

    for (int i = 0; i < size; i++) {
        array[i] = distribution(generator);
    }
}

/**
 * @brief Populates an integer array with a repeating deterministic sequence in `[1, TOP_VALUE]`.
 *
 * Assigns `(i % TOP_VALUE) + 1` to each index `i` in `[0, size)`.
 *
 * @param array Pointer to the destination integer array of at least `size` elements.
 * @param size Number of elements to populate. If `size <= 0`, no elements are modified.
 *
 * @pre `array` must point to a valid writable buffer of at least `size` integers when `size > 0`.
 * @note Time complexity is O(max(0, size)) and auxiliary space complexity is O(1).
 */
void fill_array(int *array, int size) {
    for (int i = 0; i < size; i++) {
        array[i] = (i % TOP_VALUE) + 1;
    }
}

/**
 * @brief Prints a labeled preview of the first `DISPLAY` elements of an integer array to `stdout`.
 *
 * Formats the output as `<text> = [ v0, v1, ..., v_{DISPLAY-1}, ... ,]` followed by a newline.
 *
 * @param text Null-terminated C-string label printed before the array values.
 * @param array Pointer to the integer array to read from.
 *
 * @pre `text` must be a valid null-terminated string.
 * @pre `array` must contain at least `DISPLAY` (`50`) valid initialized elements.
 * @warning Reads unconditionally up to index `DISPLAY - 1` (`49`). Passing a null pointer or an array
 *          smaller than `DISPLAY` elements (such as one sized with `N = 10`) causes out-of-bounds
 *          memory access (undefined behavior).
 * @note Time complexity is O(DISPLAY) (constant 50 iterations) and auxiliary space complexity is O(1).
 */
void display_array(const char *text, int *array) {
    printf("%s = [%4i", text, array[0]);
    for (int i = 1; i < DISPLAY; i++) {
        printf(",%5i", array[i]);
    }
    printf(", ... ,]\n");
}
#endif /* UTILS_H */