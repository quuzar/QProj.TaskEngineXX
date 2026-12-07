#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <array>
#include <memory>
#include <string>

#include <TaskEngine/ThreadPool.hpp>

using namespace QProj::TaskEngine;

namespace {
    std::shared_ptr<Task> make_task() {
        auto task = std::make_shared<Task>();

        task->function = [] {
            return TaskState::Completed;
        };

        task->cancellation = [] {};

        return task;
    }
}

TEST_CASE("ThreadPool benchmarks", "[benchmark][thread_pool]") {
    constexpr std::array<std::size_t, 4> workers = {
        1, 2, 4, 8
    };

    constexpr std::array<task_id, 3> sizes = {
        100, 1000, 10000
    };

    for (auto count : workers) {
        BENCHMARK("Create and destroy / " + std::to_string(count) + " workers") {
            Scheduler scheduler;
            ThreadPool pool(scheduler, count);

            return pool.size();
        };
    }

    for (auto count : workers) {
        for (auto size : sizes) {
            auto name = std::to_string(count) + " workers / " + std::to_string(size) + " tasks";

            BENCHMARK("Preloaded tasks / " + name) {
                Scheduler scheduler;

                for (task_id i = 0; i < size; ++i)
                    scheduler.submit(make_task(), {});

                ThreadPool pool(scheduler, count);

                scheduler.wait_all();

                return scheduler.state(size);
            };

            BENCHMARK("Concurrent execution / " + name) {
                Scheduler scheduler;
                ThreadPool pool(scheduler, count);

                for (task_id i = 0; i < size; ++i)
                    scheduler.submit(make_task(), {});

                scheduler.wait_all();

                return scheduler.state(size);
            };
        }
    }
}