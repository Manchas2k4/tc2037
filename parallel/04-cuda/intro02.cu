/**
 * @file intro02.cu
 * @author Pedro Perez
 * @brief Demonstrates fundamental CUDA C++ directives, 1D grid/block indexing (`blockIdx.x`, `threadIdx.x`), device-side `printf()`, and explicit synchronization (`cudaDeviceSynchronize()`).
 *
 * @details Launches a multi-block, multi-thread `__global__` CUDA kernel (`kernel<<<2, 4>>>()`) where
 *          each GPU thread prints its block and thread coordinates into the device `printf` ring
 *          buffer, followed by `cudaDeviceSynchronize()` to synchronize host-device execution and
 *          flush device output before exiting.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app intro02.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <cstdio>
#include <cuda_runtime.h>

/**
 * @brief CUDA device kernel that prints each thread's block and thread indices from the GPU.
 *
 * Executed concurrently across all threads in the launched 1D grid (`gridDim.x` blocks of
 * `blockDim.x` threads), formatting `blockIdx.x` and `threadIdx.x` into the CUDA device
 * `printf` ring buffer.
 *
 * @note Output line ordering across warps and thread blocks is non-deterministic due to concurrent
 *       GPU scheduling, and the device `printf` buffer is flushed to host `stdout` when
 *       `cudaDeviceSynchronize()` completes.
 * @note Time and auxiliary device space complexity per thread are O(1).
 */
__global__ void kernel(void) {
    printf("GPU B%i T%i: Hello world\n", blockIdx.x, threadIdx.x);
}

/**
 * @brief Entry point launching a 2-block by 4-thread CUDA grid (8 total GPU threads) and synchronizing execution.
 *
 * Dispatches `kernel<<<2, 4>>>()` asynchronously on the default CUDA stream and invokes
 * `cudaDeviceSynchronize()` so the host waits for all 8 device threads to finish executing and
 * flushes the device-side `printf` buffer before returning.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    kernel<<<2, 4>>>();
    cudaDeviceSynchronize();

    return 0;
}
