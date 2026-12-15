/**
 * @file example07.cu
 * @author Pedro Perez
 * @brief Demonstrates iterative bottom-up parallel merge sort on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and double-buffered device arrays (`deviceArray`, `deviceTemp`) of size
 *          `SIZE`, performs `ceil(log2(SIZE))` bottom-up merge passes doubling `blockSize` from `2`
 *          up to `>= SIZE` via the `gpu_merge` CUDA kernel across up to `BLOCKS` thread blocks with
 *          ping-pong buffer swapping, ensures the final sorted output resides in `deviceArray`,
 *          transfers it back to host memory (`cudaMemcpyDeviceToHost`), and reports the average
 *          sorting runtime across `N` benchmark iterations in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example07.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <cstddef>
#include "utils.h"
#include <cuda_runtime.h>

/**
 * @brief Unsigned 32-bit integer shorthand used for subarray widths and element counts.
 */
typedef unsigned int uint;

/**
 * @brief Number of elements in the integer array to sort (`1e7`, ~40 MB per buffer).
 */
const int SIZE = 10000000; //1e7

/**
 * @brief Maximum number of threads per 1D CUDA thread block (`512`).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that merges adjacent sorted runs of width `blockSize / 2` into sorted runs of width `blockSize`.
 *
 * Each thread iterates across merge-pair indices `id` in grid-wide strides of
 * `blockDim.x * gridDim.x` starting at `blockIdx.x * blockDim.x + threadIdx.x`. For each pair
 * `id` whose starting offset `start = blockSize * id` satisfies `start <= last`:
 * - If no right partner exists (`end <= mid`), copies the trailing sorted run `[start, last]`
 *   verbatim from `array` into `aux` so ping-pong buffer swaps never lose tail elements.
 * - Otherwise, performs a standard two-pointer linear merge of `[start, mid]` and
 *   `[mid + 1, min(end, last)]` into `aux`.
 *
 * @param[in]  array     Pointer to the input integer array in GPU global memory containing sorted
 *                       runs of length `blockSize / 2`.
 * @param[out] aux       Pointer to the destination integer array in GPU global memory receiving
 *                       merged runs of length `blockSize`.
 * @param[in]  blockSize Target merged run length for the current bottom-up pass (a power of two: `2, 4, 8, ...`).
 * @param[in]  last      Inclusive last valid index of the array (`size - 1`).
 *
 * @pre `array` and `aux` must point to distinct, non-overlapping device allocations of at least
 *      `last + 1` elements, and runs of length `blockSize / 2` in `array` must already be sorted.
 * @note Total work across the grid per pass is O(last + 1) and auxiliary device space is O(1)
 *       beyond the external ping-pong buffer `aux`.
 */
__global__ void gpu_merge(const int *array, int *aux, std::size_t blockSize, const std::size_t last) {
    std::size_t id = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    const std::size_t stride = static_cast<std::size_t>(blockDim.x) * gridDim.x;

    while (id <= last) {
        const std::size_t start = blockSize * id;
        if (start > last) {
            break;
        }

        const std::size_t mid = start + (blockSize / 2) - 1;
        std::size_t end = start + blockSize - 1;
        if (end > last) {
            end = last;
        }

        std::size_t left = start;
        std::size_t i = start;

        if (end <= mid) {
            while (left <= last) {
                aux[i++] = array[left++];
            }
            break;
        }

        std::size_t right = mid + 1;

        while (left <= mid && right <= end) {
            if (array[left] <= array[right]) {
                aux[i++] = array[left++];
            } else {
                aux[i++] = array[right++];
            }
        }

        while (left <= mid) {
            aux[i++] = array[left++];
        }

        while (right <= end) {
            aux[i++] = array[right++];
        }

        id += stride;
    }
}

/**
 * @brief Host driver that executes iterative bottom-up merge sort passes on the GPU via ping-pong buffering.
 *
 * Doubles `blockSize` from `2` while `blockSize < 2 * size`, sizing the 1D grid up to `maxBlocks`
 * blocks of `THREADS` threads (`numPairs = (size + blockSize - 1) / blockSize`), launching
 * `gpu_merge<<<gridBlocks, threadCount>>>` on each pass, and alternating source (`A`) and
 * destination (`B`) pointers between `deviceArray` and `deviceTemp`. If an odd number of passes
 * leaves the final sorted sequence in `deviceTemp`, copies it back into `deviceArray` on-device.
 *
 * @param[in]     array       Host array pointer (unused inside the function body).
 * @param[in,out] deviceArray Primary device buffer holding the unsorted input and final output.
 * @param[in,out] deviceTemp  Secondary device scratch buffer of equal capacity for ping-pong merging.
 * @param[in]     size        Number of elements in `deviceArray` and `deviceTemp`.
 * @param[in]     maxBlocks   Maximum number of CUDA thread blocks to launch per pass.
 *
 * @pre `deviceArray` and `deviceTemp` must be valid device allocations of at least `size` elements,
 *      with `deviceArray` initialized to the input data.
 * @note Performs $\lceil \log_2(\text{size}) \rceil$ kernel launches; total time complexity is
 *       O(size * log(size)) work and auxiliary device memory is O(size).
 */
void merge_sort(int *array, int *deviceArray, int *deviceTemp, uint size, int maxBlocks) {
    (void)array;
    int *A = deviceArray;
    int *B = deviceTemp;
    const std::size_t totalSize = static_cast<std::size_t>(size);
    const std::size_t last = totalSize - 1;

    for (std::size_t blockSize = 2; blockSize < (2 * totalSize); blockSize *= 2) {
        const std::size_t numPairs = (totalSize + blockSize - 1) / blockSize;
        const int threadCount = static_cast<int>(std::min<std::size_t>(THREADS, numPairs));
        const int neededBlocks = static_cast<int>((numPairs + THREADS - 1) / THREADS);
        const int gridBlocks = std::min(maxBlocks, neededBlocks);

        gpu_merge<<<gridBlocks, threadCount>>>(A, B, blockSize, last);

        A = (A == deviceArray) ? deviceTemp : deviceArray;
        B = (B == deviceArray) ? deviceTemp : deviceArray;
    }

    if (A != deviceArray) {
        cudaMemcpy(deviceArray, A, totalSize * sizeof(int), cudaMemcpyDeviceToDevice);
    }
}

/**
 * @brief Entry point of the CUDA bottom-up merge sort benchmark.
 *
 * Queries the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to
 * compute `BLOCKS`, allocates host (`array`) and device (`deviceArray`, `deviceTemp`) buffers,
 * populates `array` with random integers via `random_array()`, runs `N` timed iterations (reloading
 * `deviceArray` and `deviceTemp` from `array` before each run so every iteration sorts identical
 * unsorted input), copies the sorted `deviceArray` back to `array` (`cudaMemcpyDeviceToHost`),
 * displays the sorted prefix and average runtime in milliseconds, and frees all resources.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *array;
    int *deviceArray, *deviceTemp;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (SIZE + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    array =  new int[SIZE];
    random_array(array, SIZE);
    display_array("before", array);
    
    cudaMalloc((void**) &deviceArray, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceTemp, SIZE * sizeof(int));

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        cudaMemcpy(deviceArray, array, SIZE * sizeof(int), cudaMemcpyHostToDevice);
        cudaMemcpy(deviceTemp, array, SIZE * sizeof(int), cudaMemcpyHostToDevice);

        start = std::chrono::steady_clock::now();

        merge_sort(array, deviceArray, deviceTemp, SIZE, BLOCKS);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    cudaMemcpy(array, deviceArray, SIZE * sizeof(int), cudaMemcpyDeviceToHost);

    display_array("after", array);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    
    cudaFree(deviceArray);
    cudaFree(deviceTemp);

    return 0;
}