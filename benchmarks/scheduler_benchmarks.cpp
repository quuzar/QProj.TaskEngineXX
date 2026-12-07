#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <array>
#include <memory>
#include <string>

#include <TaskEngine/Scheduler.hpp>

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

TEST_CASE("Scheduler benchmarks", "[benchmark][scheduler]") {
    constexpr std::array<task_id, 4> sizes = {
        100, 1000, 10000, 100000
    };

    for (auto count : sizes) {
        BENCHMARK("Independent tasks / " + std::to_string(count)) {
            Scheduler scheduler;

            for (task_id i = 0; i < count; ++i)
                scheduler.submit(make_task(), {});

            for (task_id i = 0; i < count; ++i) {
                auto task = scheduler.acquire();

                scheduler.complete(task->id, TaskState::Completed);
            }

            scheduler.wait_all();

            return scheduler.state(count);
        };

        BENCHMARK("Sequential submission / " + std::to_string(count)) {
            Scheduler scheduler;

            for (task_id i = 0; i < count; ++i) {
                auto id = scheduler.submit(make_task(), {});

                scheduler.acquire();
                scheduler.complete(id, TaskState::Completed);
            }

            scheduler.wait_all();

            return scheduler.state(count);
        };

        BENCHMARK("Dependency chain / " + std::to_string(count)) {
            Scheduler scheduler;

            auto id = scheduler.submit(make_task(), {});

            for (task_id i = 1; i < count; ++i) {
                std::array<task_id, 1> dependencies = {id};

                id = scheduler.submit(make_task(), dependencies);
            }

            for (task_id i = 0; i < count; ++i) {
                auto task = scheduler.acquire();

                scheduler.complete(task->id, TaskState::Completed);
            }

            scheduler.wait_all();

            return scheduler.state(id);
        };

        BENCHMARK("Fan-out dependencies / " + std::to_string(count)) {
            Scheduler scheduler;

            auto root = scheduler.submit(make_task(), {});

            std::array<task_id, 1> dependencies = {root};

            for (task_id i = 1; i < count; ++i)
                scheduler.submit(make_task(), dependencies);

            for (task_id i = 0; i < count; ++i) {
                auto task = scheduler.acquire();

                scheduler.complete(task->id, TaskState::Completed);
            }

            scheduler.wait_all();

            return scheduler.state(count);
        };

        BENCHMARK("Independent cancellation / " + std::to_string(count)) {
            Scheduler scheduler;

            for (task_id i = 0; i < count; ++i)
                scheduler.submit(make_task(), {});

            for (task_id i = 1; i <= count; ++i)
                scheduler.cancel(i);

            scheduler.close();
            scheduler.acquire();

            scheduler.wait_all();

            return scheduler.state(count);
        };

        BENCHMARK("Cascading cancellation / " + std::to_string(count)) {
            Scheduler scheduler;

            auto root = scheduler.submit(make_task(), {});
            auto id = root;

            for (task_id i = 1; i < count; ++i) {
                std::array<task_id, 1> dependencies = {id};

                id = scheduler.submit(make_task(), dependencies);
            }

            scheduler.cancel(root);

            scheduler.close();
            scheduler.acquire();

            scheduler.wait_all();

            return scheduler.state(id);
        };
    }
}