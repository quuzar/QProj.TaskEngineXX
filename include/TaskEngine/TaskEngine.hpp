#pragma once
#include <exception>
#include <functional>
#include <future>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include <TaskEngine/TaskHandle.hpp>
#include <TaskEngine/ThreadPool.hpp>

namespace QProj::TaskEngine {
    class TaskEngine {
        Scheduler scheduler;
        ThreadPool pool;

    public:
        explicit TaskEngine(std::size_t count = 0);

        TaskEngine(const TaskEngine&) = delete;
        TaskEngine(TaskEngine&&) = delete;

        TaskEngine& operator=(const TaskEngine&) = delete;
        TaskEngine& operator=(TaskEngine&&) = delete;

        template<typename F, typename... Args>
        auto submit(F&& function, Args&&... args) {
            return submit_after({}, std::forward<F>(function), std::forward<Args>(args)...);
        }

        template<typename F, typename... Args>
        auto submit_after(std::initializer_list<task_id> dependencies, F&& function, Args&&... args) {
            using result_type = std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>;

            static_assert(!std::is_rvalue_reference_v<result_type>);

            auto promise = std::make_shared<std::promise<result_type>>();
            auto result = promise->get_future().share();

            auto task = std::make_shared<Task>();

            auto error = std::make_exception_ptr(std::runtime_error("Task cancelled"));

            task->function = [
                promise,
                function = std::forward<F>(function),
                arguments = std::tuple<std::decay_t<Args>...>(std::forward<Args>(args)...)
            ]() mutable {
                try {
                    if constexpr (std::is_void_v<result_type>) {
                        std::apply(std::move(function), std::move(arguments));

                        promise->set_value();
                    }
                    else {
                        promise->set_value(std::apply(std::move(function), std::move(arguments)));
                    }

                    return TaskState::Completed;
                }
                catch (...) {
                    promise->set_exception(std::current_exception());

                    return TaskState::Failed;
                }
            };

            task->cancellation = [promise, error] {
                promise->set_exception(error);
            };

            auto id = scheduler.submit(std::move(task), {dependencies.begin(), dependencies.size()});

            return TaskHandle<result_type>(id, std::move(result));
        }

        bool cancel(task_id id);

        TaskState state(task_id id) const;

        void wait_all();

        std::size_t thread_count() const noexcept;
    };
}