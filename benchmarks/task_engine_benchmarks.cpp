#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

#include <TaskEngine/TaskEngine.hpp>

using namespace QProj::TaskEngine;

namespace {
    std::uint64_t calculate(std::uint64_t value) {
        for (int i = 0; i < 1024; ++i) {
            value ^= value << 13;
            value ^= value >> 7;
            value ^= value << 17;
        }

        return value;
    }
}

TEST_CASE("TaskEngine benchmarks", "[benchmark][task_engine]") {
    constexpr std::array<std::size_t, 4> workers = {
        1, 2, 4, 8
    };

    constexpr std::array<task_id, 3> sizes = {
        100, 1000, 10000
    };

    for (auto size : sizes) {
        BENCHMARK("Sequential computation / " + std::to_string(size)) {
            std::uint64_t result = 0;

            for (task_id i = 1; i <= size; ++i)
                result += calculate(i);

            return result;
        };
    }

    for (auto count : workers) {
        for (auto size : sizes) {
            auto name = std::to_string(count) + " workers / " + std::to_string(size) + " tasks";

            BENCHMARK("Void tasks / " + name) {
                TaskEngine engine(count);

                for (task_id i = 0; i < size; ++i)
                    engine.submit([] {});

                engine.wait_all();

                return engine.state(size);
            };

            BENCHMARK("Tasks with results / " + name) {
                TaskEngine engine(count);

                std::vector<TaskHandle<task_id>> tasks;

                tasks.reserve(size);

                for (task_id i = 1; i <= size; ++i) {
                    tasks.push_back(engine.submit([i] {
                        return i;
                    }));
                }

                engine.wait_all();

                task_id result = 0;

                for (const auto& task : tasks)
                    result += task.get();

                return result;
            };

            BENCHMARK("Parallel computation / " + name) {
                TaskEngine engine(count);

                std::vector<TaskHandle<std::uint64_t>> tasks;

                tasks.reserve(size);

                for (task_id i = 1; i <= size; ++i)
                    tasks.push_back(engine.submit(calculate, i));

                engine.wait_all();

                std::uint64_t result = 0;

                for (const auto& task : tasks)
                    result += task.get();

                return result;
            };

            BENCHMARK("Dependency chain / " + name) {
                TaskEngine engine(count);

                auto task = engine.submit([] {
                    return task_id{1};
                });

                for (task_id i = 1; i < size; ++i) {
                    task = engine.submit_after({task.id()}, [task] {
                        return task.get() + task_id{1};
                    });
                }

                engine.wait_all();

                return task_id(task.get());
            };

            BENCHMARK("Fan-out dependencies / " + name) {
                TaskEngine engine(count);

                auto root = engine.submit([] {
                    return task_id{1};
                });

                std::vector<TaskHandle<task_id>> tasks;

                tasks.reserve(size - 1);

                for (task_id i = 1; i < size; ++i) {
                    tasks.push_back(engine.submit_after({root.id()}, [root, i] {
                        return root.get() + i;
                    }));
                }

                engine.wait_all();

                task_id result = root.get();

                for (const auto& task : tasks)
                    result += task.get();

                return result;
            };
        }
    }
}

TEST_CASE("TaskEngine concurrent submission benchmarks", "[benchmark][task_engine]") {
    constexpr std::array<std::size_t, 3> producers = {
        2, 4, 8
    };

    constexpr task_id task_count = 10000;
    constexpr std::size_t worker_count = 8;

    for (auto count : producers) {
        auto name = std::to_string(count) + " producers / " + std::to_string(task_count) + " tasks";

        BENCHMARK("Concurrent submission / " + name) {
            TaskEngine engine(worker_count);

            std::vector<std::jthread> threads;

            threads.reserve(count);

            for (std::size_t i = 0; i < count; ++i) {
                threads.emplace_back([&] {
                    for (task_id j = 0; j < task_count / count; ++j)
                        engine.submit([] {});
                });
            }

            for (auto& thread : threads)
                thread.join();

            engine.wait_all();

            return engine.state(task_count);
        };
    }
}