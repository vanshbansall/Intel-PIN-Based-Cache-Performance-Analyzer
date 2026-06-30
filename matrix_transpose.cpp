#include <iostream>
#include <vector>

const int N = 1024;
__attribute__((noinline))
void matrixTranspose(const std::vector<std::vector<int>>& src, std::vector<std::vector<int>>& dst) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            dst[j][i] = src[i][j]; // Strided access causing L1 conflict misses
        }
    }
}

int main() {
    std::vector<std::vector<int>> A(N, std::vector<int>(N, 5));
    std::vector<std::vector<int>> B(N, std::vector<int>(N, 0));
    matrixTranspose(A, B);
    return 0;
}