/**
 * @file threadpool.h
 * @author Panmaru
 * @brief 简易线程池实现，参考 https://www.bilibili.com/video/BV1Xt421H7M7/
 * @version 0.1
 * @date 2025-11-20
 */

#pragma once
#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

/**
 * @brief 不可复制类
 *
 */
class NoneCopy {
public:
    ~NoneCopy() = default;

protected:
    NoneCopy() = default;

private:
    NoneCopy(const NoneCopy &) = delete;
    NoneCopy &operator=(const NoneCopy &) = delete;
};

/**
 * @brief 线程池类
 *
 */
class ThreadPool : public NoneCopy {
public:
    using Task = std::function<void(void)>;

    static ThreadPool &instance();

    ~ThreadPool();

    /**
     * @brief 提交任务
     *
     * @tparam F
     * @tparam Args
     * @param f 函数对象
     * @param args 参数
     * @return std::future<decltype(std::forward(f)(std::forward(args)...))>
     */
    template <typename F, typename... Args>
    auto commitTask(F &&f, Args &&...args) -> std::future<
        decltype(std::forward<F>(f)(std::forward<Args>(args)...))> {
        using RetType =
            decltype(std::forward<F>(f)(std::forward<Args>(args)...));

        auto task = std::make_shared<std::packaged_task<RetType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...));
        auto ret = task->get_future();
        {
            std::lock_guard<std::mutex> guard(mtx_);
            tasks_.emplace([task] { (*task)(); });
        }
        cond_.notify_one();
        return ret;
    }

    bool isStopped() const;

    unsigned int getIdleThreadCount() const;

protected:
    /**
     * @brief ThreadPool构造函数
     *
     * @param initThreadCount 初始线程数，大于等于1
     */
    explicit ThreadPool(
        unsigned int initThreadCount = std::thread::hardware_concurrency());

    void start_();
    void stop_();

private:
    std::queue<Task> tasks_;
    std::mutex mtx_;
    std::condition_variable cond_;
    std::atomic_uint idleThreadCount_;
    std::atomic_bool isStopped_;
    std::vector<std::thread> pool_;
};

#endif // THREAD_POOL_H