#pragma once
#include <cstdint>

namespace QProj::TaskEngine {
    using task_id = std::uint64_t;

    enum class TaskState : std::uint8_t {
        Pending,
        Ready,
        Running,
        Completed,
        Failed,
        Cancelled
    };
}