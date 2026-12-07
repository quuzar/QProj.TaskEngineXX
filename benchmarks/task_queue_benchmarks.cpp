#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <array>
#include <string>

#include <TaskEngine/TaskQueue.hpp>

using namespace QProj::TaskEngine;

TEST_CASE("TaskQueue benchmarks", "[benchmark][task_queue]") {
    constexpr std::array<task_id, 5> sizes = {
        100, 1000, 10000, 100000, 1000000
    };

    for (auto count : sizes) {
        BENCHMARK("Push and pop / " + std::to_string(count)) {
            TaskQueue queue;

            task_id result = 0;

            for (task_id i = 1; i <= count; ++i)
                queue.push(i);

            for (task_id i = 0; i < count; ++i)
                result += queue.pop();

            return result;
        };

        BENCHMARK("Alternating push and pop / " + std::to_string(count)) {
            TaskQueue queue;

            task_id result = 0;

            for (task_id i = 1; i <= count; ++i) {
                queue.push(i);

                result += queue.pop();
            }

            return result;
        };
    }
}