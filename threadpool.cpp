#include "threadpool.h"

#include <algorithm>

ThreadPool &ThreadPool::instance() {
    static ThreadPool ins;
    return ins;
}

ThreadPool::~ThreadPool() { stop_(); }

bool ThreadPool::isStopped() const { return isStopped_.load(); }

unsigned int ThreadPool::getIdleThreadCount() const { return idleThreadCount_.load(); }

ThreadPool::ThreadPool(unsigned int initThreadCount)
    : idleThreadCount_(std::max(1u, initThreadCount)), isStopped_(false) {
    start_();
}

void ThreadPool::start_() {
    for (int i = 0; i < idleThreadCount_; ++i) {
        pool_.emplace_back([this] {
            while (!isStopped()) {
                Task task;
                {
                    auto lock = std::unique_lock(mtx_);
                    cond_.wait(lock, [this]() -> bool {
                        return isStopped() || !tasks_.empty();
                    });

                    if (isStopped())
                        return;

                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                --idleThreadCount_;
                task();
                ++idleThreadCount_;
            }
        });
    }
}

void ThreadPool::stop_() {
    isStopped_.store(true);
    cond_.notify_all();
    for (auto &td : pool_) {
        if (td.joinable())
            td.join();
    }
}