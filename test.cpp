#include <iostream>

#include "threadpool.h"

int main() {
    auto &pool = ThreadPool::instance();
    auto future = pool.commitTask([](int a, int b) { return a + b; }, 2, 3);
    std::cout << future.get() << std::endl;
}