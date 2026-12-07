#pragma once
#include <cstddef>
#include <deque>

#include <TaskEngine/Types.hpp>

namespace QProj::TaskEngine {
    class TaskQueue {
        std::deque<task_id> queue;

    public:
        void push(task_id id);
        task_id pop();

        bool empty() const noexcept;
        std::size_t size() const noexcept;
    };
}