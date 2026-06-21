// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "task_system.hpp"

TaskSystem::TaskSystem(u32 thread_count)
    : thread_count_(thread_count == 0 ? std::thread::hardware_concurrency() : thread_count) {
    workers_.reserve(thread_count_);
    for (u32 i = 0; i < thread_count_; ++i) {
        workers_.emplace_back(&TaskSystem::worker_loop, this, i);
    }
}

TaskSystem::~TaskSystem() {
    stop_.store(true, std::memory_order_release);
    condition_.notify_all();
    for (auto& worker : workers_) {
        if (worker.joinable()) worker.join();
    }
}

void TaskSystem::enqueue(std::function<void()> task) {
    {
        std::lock_guard lock{mutex_};
        tasks_.emplace(std::move(task));
    }
    condition_.notify_one();
}

void TaskSystem::wait_all() {
    while (active_tasks_.load(std::memory_order_acquire) > 0) {
        std::this_thread::yield();
    }
}

void TaskSystem::worker_loop(u32 id) {
    (void)id;
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock{mutex_};
            condition_.wait(lock, [this]() {
                return stop_.load(std::memory_order_acquire) || !tasks_.empty();
            });
            if (stop_.load(std::memory_order_acquire) && tasks_.empty()) return;
            if (tasks_.empty()) continue;
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        active_tasks_.fetch_add(1, std::memory_order_acq_rel);
        task();
        active_tasks_.fetch_sub(1, std::memory_order_acq_rel);
    }
}
