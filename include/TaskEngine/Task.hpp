#pragma once
#include <functional>

#include <TaskEngine/Types.hpp>

namespace QProj::TaskEngine {
    struct Task {
        task_id id = 0;

        std::move_only_function<TaskState()> function;
        std::move_only_function<void()> cancellation;
    };
}