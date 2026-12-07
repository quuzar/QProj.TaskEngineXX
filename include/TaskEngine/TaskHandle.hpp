#pragma once
#include <future>
#include <utility>

#include <TaskEngine/Types.hpp>

namespace QProj::TaskEngine {
    template<typename T>
    class TaskHandle {
        task_id identifier = 0;
        std::shared_future<T> result;

    public:
        using value_type = T;

        TaskHandle() = default;

        TaskHandle(task_id id, std::shared_future<T> future) {
            identifier = id;
            result = std::move(future);
        }

        task_id id() const noexcept {
            return identifier;
        }

        bool valid() const noexcept {
            return result.valid();
        }

        void wait() const {
            result.wait();
        }

        decltype(auto) get() const {
            return result.get();
        }
    };
}