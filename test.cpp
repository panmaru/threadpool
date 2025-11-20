#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <list>
#include <random>

#include "threadpool.h"

template <typename T>
std::list<T> parallenPoolQuickSort(std::list<T> input) {
    if (input.size() <= 1)
        return input;

    std::list<T> result;
    result.splice(result.begin(), input, input.begin());
    T const &partitionVal = *result.begin();

    auto dividePoint =
        std::partition(input.begin(), input.end(),
                       [&](T const &val) { return val < partitionVal; });
    std::list<T> lower;
    lower.splice(lower.end(), input, input.begin(), dividePoint);
    std::list<T> &higher = input;

    // 智能任务分发策略：检查空闲线程数
    // 如果空闲线程不足，直接在当前线程执行
    if (ThreadPool::instance().getIdleThreadCount() > 0 &&
        (lower.size() > 1000 ||
         higher.size() > 1000)) { // 只有大任务才使用多线程
        auto newLowerFuture =
            ThreadPool::instance().commitTask(parallenPoolQuickSort<T>, lower);
        std::list<T> newHigher = parallenPoolQuickSort(higher);
        result.splice(result.end(), newHigher);
        result.splice(result.begin(), newLowerFuture.get());
    } else {
        // 空闲线程不足或任务较小时，单线程执行
        std::list<T> newLower = parallenPoolQuickSort(lower);
        std::list<T> newHigher = parallenPoolQuickSort(higher);
        result.splice(result.end(), newHigher);
        result.splice(result.begin(), newLower);
    }

    return result;
}

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> distrib(-10000000, 10000000);

    const int size = 100000;
    std::list<int> list;

    std::cout << "Generating " << size << " random numbers..." << std::endl;
    for (int i = 0; i < size; ++i) {
        list.push_back(distrib(gen));
    }

    std::cout << "Starting parallel quicksort..." << std::endl;
    auto start = std::chrono::high_resolution_clock::now();

    auto sorted = parallenPoolQuickSort(list);

    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    bool isSorted = true;
    int prev = std::numeric_limits<int>::min();
    int count = 0;
    for (auto elem : sorted) {
        if (elem < prev) {
            isSorted = false;
            break;
        }
        prev = elem;
        count++;
        if (count <= 10 || count > size - 10) {
            std::cout << elem << ' ';
            if (count == 10) {
                std::cout << "... ";
            }
        }
    }

    std::cout << "\n\nSort completed in " << duration.count() << " ms"
              << std::endl;
    std::cout << "Elements processed: " << count << std::endl;
    std::cout << "Is sorted correctly: " << (isSorted ? "YES" : "NO")
              << std::endl;
}