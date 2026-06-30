#include <iostream>
#include <vector>
__attribute__((noinline))
void sequentialTraversal(std::vector<int>& data) {
    long long sum = 0;
    for (size_t i = 0; i < data.size(); ++i) {
        sum += data[i]; // Highly cache-friendly sequential locality
        data[i] = sum % 100;
    }
}

int main() {
    std::vector<int> data(1000000, 1);
    sequentialTraversal(data);
    return 0;
}