#pragma once
#include <thread>
#include <vector>

#include <TaskEngine/Scheduler.hpp>

namespace QProj::TaskEngine {
    class ThreadPool {
        Scheduler* scheduler = nullptr;

        std::vector<std::jthread> threads;

    public:
        ThreadPool(Scheduler& scheduler, std::size_t count);

        ThreadPool(const ThreadPool&) = delete;
        ThreadPool(ThreadPool&&) = delete;

        ThreadPool& operator=(const ThreadPool&) = delete;
        ThreadPool& operator=(ThreadPool&&) = delete;

        ~ThreadPool();

        std::size_t size() const noexcept;
    };
}