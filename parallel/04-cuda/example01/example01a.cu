/**
 * @file example01a.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel element-wise vector addition (`c[i] = a[i] + b[i]`) on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device memory buffers for two input integer vectors and one output
 *          vector, transfers input data from host to device (`cudaMemcpyHostToDevice`), launches
 *          a CUDA `__global__` vector-addition kernel across `N` timed benchmark iterations,
 *          copies the resulting vector back to host memory (`cudaMemcpyDeviceToHost`), and
 *          reports average kernel execution time in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example01a.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstddef>
#include "utils.h"
#include <cuda_runtime.h>

/**
 * @brief Number of elements in each host and device buffer (`1e8`, stored as `size_t` to prevent 32-bit integer overflow in byte-size calculations).
 */
const std::size_t SIZE = 100000000ULL; // 1e8

/**
 * @brief CUDA device kernel that computes element-wise vector addition `result[i] = a[i] + b[i]`.
 *
 * Maps each 1D block index `blockIdx.x` directly to one array element using a single thread per
 * block (`<<<SIZE, 1>>>`).
 *
 * @param[out] result Pointer to the output integer array in GPU global memory.
 * @param[in]  a      Pointer to the first input integer array in GPU global memory.
 * @param[in]  b      Pointer to the second input integer array in GPU global memory.
 *
 * @pre `result`, `a`, and `b` must point to valid device allocations of at least `gridDim.x` elements.
 * @note Time complexity per thread is O(1) (O(SIZE) total work across the grid) and auxiliary space complexity is O(1).
 * @warning Launching `<<<SIZE, 1>>>` with `SIZE = 1e9` utilizes only 1 of the 32 threads per hardware
 *          warp (~3.1% warp efficiency) and requires compute capability >= 3.0 (`maxGridSize[0] = 2^31 - 1`).
 */
__global__ void add_vector(int *result, int *a, int *b) {
    result[blockIdx.x] = a[blockIdx.x] + b[blockIdx.x];
}

/**
 * @brief Entry point of the CUDA vector addition benchmark.
 *
 * Allocates three `SIZE`-element integer arrays on both host (`a`, `b`, `c`) and GPU device
 * (`deviceA`, `deviceB`, `deviceC`), initializes `a` and `b` via `fill_array()`, copies inputs
 * from host to device (`cudaMemcpyHostToDevice`), executes `N` timed kernel launches of
 * `add_vector<<<SIZE, 1>>>` synchronized with `cudaDeviceSynchronize()` (where `N` is defined in
 * `"utils.h"`), transfers the result back to host (`cudaMemcpyDeviceToHost`), displays previews
 * and average runtime in milliseconds, and frees all host and device buffers.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *a, *b, *c;
    int *deviceA, *deviceB, *deviceC;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    a = new int [SIZE];
    b = new int [SIZE];
    c = new int [SIZE];

    cudaMalloc((void**) &deviceA, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceB, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceC, SIZE * sizeof(int));

    fill_array(a, SIZE);
    display_array("a:", a);
    fill_array(b, SIZE);
    display_array("b:", b);

    cudaMemcpy(deviceA, a, SIZE * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(deviceB, b, SIZE * sizeof(int), cudaMemcpyHostToDevice);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        add_vector<<<SIZE, 1>>>(deviceC, deviceA, deviceB);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    cudaMemcpy(c, deviceC, SIZE * sizeof(int), cudaMemcpyDeviceToHost);
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] a;
    delete [] b;
    delete [] c;

    cudaFree(deviceA);
    cudaFree(deviceB);
    cudaFree(deviceC);

    return 0;
}