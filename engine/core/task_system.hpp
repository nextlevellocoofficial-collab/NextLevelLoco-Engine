// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <functional>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <future>
#include <memory>

class TaskSystem {
public:
    explicit TaskSystem(u32 thread_count = 0);
    ~TaskSystem();

    void enqueue(std::function<void()> task);

    template<typename F, typename... Args>
    auto enqueue_and_wait(F&& f, Args&&... args) -> std::invoke_result_t<F, Args...> {
        using ReturnType = std::invoke_result_t<F, Args...>;
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        auto future = task->get_future();
        {
            std::lock_guard lock{mutex_};
            tasks_.emplace([task]() { (*task)(); });
        }
        condition_.notify_one();
        return future.get();
    }

    void wait_all();
    u32 thread_count() const { return thread_count_; }

private:
    void worker_loop(u32 id);

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_{false};
    std::atomic<u32> active_tasks_{0};
    u32 thread_count_;
};
