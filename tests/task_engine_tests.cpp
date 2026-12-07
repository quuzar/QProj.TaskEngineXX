#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include <TaskEngine/TaskEngine.hpp>

using namespace QProj::TaskEngine;
using namespace std::chrono_literals;

TEST_CASE("TaskEngine initialization", "[task_engine]") {
    TaskEngine engine(4);

    REQUIRE(engine.thread_count() == 4);
    REQUIRE_NOTHROW(engine.wait_all());
}

TEST_CASE("TaskEngine automatic thread count", "[task_engine]") {
    TaskEngine engine;

    auto count = std::thread::hardware_concurrency();

    REQUIRE(engine.thread_count() == (count == 0 ? 1 : count));
}

TEST_CASE("TaskEngine non-copyable and non-movable", "[task_engine]") {
    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<TaskEngine>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<TaskEngine>);
    STATIC_REQUIRE_FALSE(std::is_move_constructible_v<TaskEngine>);
    STATIC_REQUIRE_FALSE(std::is_move_assignable_v<TaskEngine>);
}

TEST_CASE("TaskEngine integer result", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return 100;
    });

    REQUIRE(task.valid());
    REQUIRE(task.id() != 0);
    REQUIRE(task.get() == 100);

    engine.wait_all();

    REQUIRE(engine.state(task.id()) == TaskState::Completed);
}

TEST_CASE("TaskEngine string result", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return std::string("Hello World");
    });

    REQUIRE(task.get() == "Hello World");
}

TEST_CASE("TaskEngine vector result", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return std::vector<int>{1, 2, 3, 4, 5};
    });

    const auto& result = task.get();

    REQUIRE(result.size() == 5);

    for (int i = 0; i < 5; ++i)
        REQUIRE(result[i] == i + 1);
}

TEST_CASE("TaskEngine void task", "[task_engine]") {
    int value = 0;

    TaskEngine engine(2);

    auto task = engine.submit([&] {
        value = 100;
    });

    REQUIRE_NOTHROW(task.get());
    REQUIRE(value == 100);
}

TEST_CASE("TaskEngine reference result", "[task_engine]") {
    int value = 100;

    TaskEngine engine(2);

    auto task = engine.submit([&]() -> int& {
        return value;
    });

    REQUIRE(&task.get() == &value);

    task.get() = 200;

    REQUIRE(value == 200);
}

TEST_CASE("TaskEngine multiple arguments", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([](int a, int b, int c) {
        return a + b + c;
    }, 100, 200, 300);

    REQUIRE(task.get() == 600);
}

TEST_CASE("TaskEngine mixed argument types", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([](std::string text, int number, bool enabled) {
        return enabled ? text + std::to_string(number) : text;
    }, std::string("Task "), 100, true);

    REQUIRE(task.get() == "Task 100");
}

TEST_CASE("TaskEngine copied argument", "[task_engine]") {
    int value = 100;

    TaskEngine engine(2);

    auto task = engine.submit([](int number) {
        return number * 2;
    }, value);

    value = 200;

    REQUIRE(task.get() == 200);
}

TEST_CASE("TaskEngine reference argument", "[task_engine]") {
    int value = 100;

    TaskEngine engine(2);

    auto task = engine.submit([](int& number) {
        number *= 2;
    }, std::ref(value));

    task.get();

    REQUIRE(value == 200);
}

TEST_CASE("TaskEngine move-only argument", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([](std::unique_ptr<int> value) {
        return *value;
    }, std::make_unique<int>(100));

    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine move-only callable", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([value = std::make_unique<int>(100)] {
        return *value;
    });

    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine move-only result", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return std::make_unique<int>(100);
    });

    REQUIRE(task.get() != nullptr);
    REQUIRE(*task.get() == 100);
}

TEST_CASE("TaskEngine member function invocation", "[task_engine]") {
    struct Object {
        int value = 100;

        int multiply(int number) const {
            return value * number;
        }
    };

    Object object;

    TaskEngine engine(2);

    auto task = engine.submit(&Object::multiply, &object, 3);

    REQUIRE(task.get() == 300);
}

TEST_CASE("TaskEngine function pointer", "[task_engine]") {
    TaskEngine engine(2);

    auto function = +[](int a, int b) {
        return a + b;
    };

    auto task = engine.submit(function, 100, 200);

    REQUIRE(task.get() == 300);
}

TEST_CASE("TaskEngine shared result", "[task_engine]") {
    TaskEngine engine(2);

    auto first = engine.submit([] {
        return std::string("Shared");
    });

    auto second = first;

    REQUIRE(first.id() == second.id());
    REQUIRE(first.get() == second.get());
    REQUIRE(&first.get() == &second.get());
}

TEST_CASE("TaskEngine repeated result access", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return 100;
    });

    for (int i = 0; i < 100; ++i)
        REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine task identifiers", "[task_engine]") {
    TaskEngine engine(4);

    constexpr task_id count = 1000;

    for (task_id i = 1; i <= count; ++i) {
        auto task = engine.submit([] {});

        REQUIRE(task.id() == i);
    }

    engine.wait_all();
}

TEST_CASE("TaskEngine single dependency", "[task_engine]") {
    TaskEngine engine(2);

    auto first = engine.submit([] {
        return 100;
    });

    auto second = engine.submit_after({first.id()}, [first] {
        return first.get() * 2;
    });

    REQUIRE(second.get() == 200);

    engine.wait_all();

    REQUIRE(engine.state(first.id()) == TaskState::Completed);
    REQUIRE(engine.state(second.id()) == TaskState::Completed);
}

TEST_CASE("TaskEngine multiple dependencies", "[task_engine]") {
    TaskEngine engine(4);

    auto first = engine.submit([] {
        return 100;
    });

    auto second = engine.submit([] {
        return 200;
    });

    auto third = engine.submit([] {
        return 300;
    });

    auto fourth = engine.submit_after(
        {first.id(), second.id(), third.id()},
        [first, second, third] {
            return first.get() + second.get() + third.get();
        }
    );

    REQUIRE(fourth.get() == 600);
}

TEST_CASE("TaskEngine dependency with arguments", "[task_engine]") {
    TaskEngine engine(2);

    auto first = engine.submit([] {
        return 100;
    });

    auto second = engine.submit_after({first.id()}, [first](int value) {
        return first.get() + value;
    }, 200);

    REQUIRE(second.get() == 300);
}

TEST_CASE("TaskEngine completed dependency", "[task_engine]") {
    TaskEngine engine(2);

    auto first = engine.submit([] {
        return 100;
    });

    engine.wait_all();

    REQUIRE(engine.state(first.id()) == TaskState::Completed);

    auto second = engine.submit_after({first.id()}, [first] {
        return first.get() * 2;
    });

    REQUIRE(second.get() == 200);
}

TEST_CASE("TaskEngine repeated dependencies", "[task_engine]") {
    TaskEngine engine(2);

    auto first = engine.submit([] {
        return 100;
    });

    auto second = engine.submit_after(
        {first.id(), first.id(), first.id()},
        [first] {
            return first.get() * 3;
        }
    );

    REQUIRE(second.get() == 300);
}

TEST_CASE("TaskEngine void dependency", "[task_engine]") {
    int value = 0;

    TaskEngine engine(2);

    auto first = engine.submit([&] {
        value = 100;
    });

    auto second = engine.submit_after({first.id()}, [&] {
        return value * 2;
    });

    REQUIRE(second.get() == 200);
}

TEST_CASE("TaskEngine diamond dependencies", "[task_engine]") {
    TaskEngine engine(4);

    auto first = engine.submit([] {
        return 100;
    });

    auto second = engine.submit_after({first.id()}, [first] {
        return first.get() * 2;
    });

    auto third = engine.submit_after({first.id()}, [first] {
        return first.get() * 3;
    });

    auto fourth = engine.submit_after(
        {second.id(), third.id()},
        [second, third] {
            return second.get() + third.get();
        }
    );

    REQUIRE(fourth.get() == 500);
}

TEST_CASE("TaskEngine long dependency chain", "[task_engine]") {
    TaskEngine engine(4);

    auto task = engine.submit([] {
        return 0;
    });

    constexpr int count = 10000;

    for (int i = 0; i < count; ++i) {
        task = engine.submit_after({task.id()}, [task] {
            return task.get() + 1;
        });
    }

    REQUIRE(task.get() == count);

    engine.wait_all();
}

TEST_CASE("TaskEngine invalid dependency", "[task_engine]") {
    TaskEngine engine(2);

    REQUIRE_THROWS_AS(
        engine.submit_after({999}, [] {}),
        std::out_of_range
    );

    auto task = engine.submit([] {
        return 100;
    });

    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine dependency execution order", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::atomic<bool> executed = false;

    TaskEngine engine(4);

    auto first = engine.submit([signal] {
        signal.wait();

        return 100;
    });

    auto second = engine.submit_after({first.id()}, [&, first] {
        executed.store(true);

        return first.get() * 2;
    });

    auto state = engine.state(second.id());
    auto early_execution = executed.load();

    release.set_value();

    engine.wait_all();

    REQUIRE(state == TaskState::Pending);
    REQUIRE_FALSE(early_execution);
    REQUIRE(second.get() == 200);
    REQUIRE(executed.load());
}

TEST_CASE("TaskEngine exception propagation", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([]() -> int {
        throw std::runtime_error("Task failed");
    });

    REQUIRE_THROWS_AS(task.get(), std::runtime_error);
    REQUIRE_THROWS_WITH(task.get(), "Task failed");

    engine.wait_all();

    REQUIRE(engine.state(task.id()) == TaskState::Failed);
}

TEST_CASE("TaskEngine void exception propagation", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        throw std::logic_error("Invalid task");
    });

    REQUIRE_THROWS_AS(task.get(), std::logic_error);

    engine.wait_all();

    REQUIRE(engine.state(task.id()) == TaskState::Failed);
}

TEST_CASE("TaskEngine non-standard exception", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        throw 100;
    });

    REQUIRE_THROWS_AS(task.get(), int);

    engine.wait_all();

    REQUIRE(engine.state(task.id()) == TaskState::Failed);
}

TEST_CASE("TaskEngine remains usable after failure", "[task_engine]") {
    TaskEngine engine(1);

    auto first = engine.submit([] {
        throw std::runtime_error("Task failed");
    });

    auto second = engine.submit([] {
        return 100;
    });

    REQUIRE_THROWS_AS(first.get(), std::runtime_error);
    REQUIRE(second.get() == 100);

    engine.wait_all();

    REQUIRE(engine.state(first.id()) == TaskState::Failed);
    REQUIRE(engine.state(second.id()) == TaskState::Completed);
}

TEST_CASE("TaskEngine failed dependency cancels task", "[task_engine]") {
    std::atomic<bool> executed = false;

    TaskEngine engine(2);

    auto first = engine.submit([]() -> int {
        throw std::runtime_error("Task failed");
    });

    auto second = engine.submit_after({first.id()}, [&] {
        executed.store(true);

        return 100;
    });

    REQUIRE_THROWS_AS(first.get(), std::runtime_error);
    REQUIRE_THROWS_WITH(second.get(), "Task cancelled");

    engine.wait_all();

    REQUIRE_FALSE(executed.load());
    REQUIRE(engine.state(first.id()) == TaskState::Failed);
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
}

TEST_CASE("TaskEngine failure propagation through chain", "[task_engine]") {
    TaskEngine engine(4);

    auto first = engine.submit([] {
        throw std::runtime_error("Root failed");
    });

    auto second = engine.submit_after({first.id()}, [] {});
    auto third = engine.submit_after({second.id()}, [] {});
    auto fourth = engine.submit_after({third.id()}, [] {});

    engine.wait_all();

    REQUIRE(engine.state(first.id()) == TaskState::Failed);
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
    REQUIRE(engine.state(third.id()) == TaskState::Cancelled);
    REQUIRE(engine.state(fourth.id()) == TaskState::Cancelled);

    REQUIRE_THROWS_AS(second.get(), std::runtime_error);
    REQUIRE_THROWS_AS(third.get(), std::runtime_error);
    REQUIRE_THROWS_AS(fourth.get(), std::runtime_error);
}

TEST_CASE("TaskEngine cancel ready task", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::atomic<bool> executed = false;

    TaskEngine engine(1);

    auto first = engine.submit([signal] {
        signal.wait();
    });

    auto second = engine.submit([&] {
        executed.store(true);

        return 100;
    });

    auto cancelled = engine.cancel(second.id());

    release.set_value();

    engine.wait_all();

    REQUIRE(cancelled);
    REQUIRE_FALSE(executed.load());
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
    REQUIRE_THROWS_WITH(second.get(), "Task cancelled");
}

TEST_CASE("TaskEngine cancel pending task", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::atomic<bool> executed = false;

    TaskEngine engine(2);

    auto first = engine.submit([signal] {
        signal.wait();
    });

    auto second = engine.submit_after({first.id()}, [&] {
        executed.store(true);
    });

    auto state = engine.state(second.id());
    auto cancelled = engine.cancel(second.id());

    release.set_value();

    engine.wait_all();

    REQUIRE(state == TaskState::Pending);
    REQUIRE(cancelled);
    REQUIRE_FALSE(executed.load());
    REQUIRE(engine.state(first.id()) == TaskState::Completed);
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
    REQUIRE_THROWS_WITH(second.get(), "Task cancelled");
}

TEST_CASE("TaskEngine cannot cancel running task", "[task_engine]") {
    std::promise<void> started;
    std::promise<void> release;

    auto started_result = started.get_future();
    auto signal = release.get_future().share();

    TaskEngine engine(1);

    auto task = engine.submit([&] {
        started.set_value();

        signal.wait();

        return 100;
    });

    auto status = started_result.wait_for(5s);
    auto state = engine.state(task.id());
    auto cancelled = engine.cancel(task.id());

    release.set_value();

    engine.wait_all();

    REQUIRE(status == std::future_status::ready);
    REQUIRE(state == TaskState::Running);
    REQUIRE_FALSE(cancelled);
    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine cannot cancel completed task", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return 100;
    });

    engine.wait_all();

    REQUIRE_FALSE(engine.cancel(task.id()));
    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine cascading cancellation", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    TaskEngine engine(1);

    auto blocker = engine.submit([signal] {
        signal.wait();
    });

    auto first = engine.submit([] {});
    auto second = engine.submit_after({first.id()}, [] {});
    auto third = engine.submit_after({second.id()}, [] {});

    auto cancelled = engine.cancel(first.id());

    release.set_value();

    engine.wait_all();

    REQUIRE(cancelled);

    REQUIRE(engine.state(first.id()) == TaskState::Cancelled);
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
    REQUIRE(engine.state(third.id()) == TaskState::Cancelled);

    REQUIRE_THROWS_AS(first.get(), std::runtime_error);
    REQUIRE_THROWS_AS(second.get(), std::runtime_error);
    REQUIRE_THROWS_AS(third.get(), std::runtime_error);
}

TEST_CASE("TaskEngine submit after cancelled dependency", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    TaskEngine engine(1);

    auto blocker = engine.submit([signal] {
        signal.wait();
    });

    auto first = engine.submit([] {});

    auto cancelled = engine.cancel(first.id());

    auto second = engine.submit_after({first.id()}, [] {
        return 100;
    });

    release.set_value();

    engine.wait_all();

    REQUIRE(cancelled);
    REQUIRE(engine.state(second.id()) == TaskState::Cancelled);
    REQUIRE_THROWS_WITH(second.get(), "Task cancelled");
}

TEST_CASE("TaskEngine invalid task identifier", "[task_engine]") {
    TaskEngine engine(2);

    REQUIRE_THROWS_AS(engine.state(999), std::out_of_range);
    REQUIRE_THROWS_AS(engine.cancel(999), std::out_of_range);
}

TEST_CASE("TaskEngine task wait", "[task_engine]") {
    TaskEngine engine(2);

    auto task = engine.submit([] {
        return 100;
    });

    REQUIRE_NOTHROW(task.wait());
    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine repeated wait all", "[task_engine]") {
    TaskEngine engine(4);

    for (int i = 0; i < 100; ++i) {
        auto task = engine.submit([i] {
            return i;
        });

        engine.wait_all();

        REQUIRE(task.get() == i);
        REQUIRE(engine.state(task.id()) == TaskState::Completed);
    }

    REQUIRE_NOTHROW(engine.wait_all());
}

TEST_CASE("TaskEngine wait all blocks until completion", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    TaskEngine engine(2);

    auto task = engine.submit([signal] {
        signal.wait();
    });

    std::promise<void> waiting;
    auto waiting_result = waiting.get_future();

    auto result = std::async(std::launch::async, [&] {
        waiting.set_value();

        engine.wait_all();
    });

    auto waiting_status = waiting_result.wait_for(5s);
    auto status = result.wait_for(0ms);

    release.set_value();

    result.get();

    REQUIRE(waiting_status == std::future_status::ready);
    REQUIRE(status == std::future_status::timeout);
    REQUIRE(engine.state(task.id()) == TaskState::Completed);
}

TEST_CASE("TaskEngine FIFO execution", "[task_engine]") {
    std::vector<int> results;

    TaskEngine engine(1);

    for (int i = 0; i < 1000; ++i) {
        engine.submit([&, i] {
            results.push_back(i);
        });
    }

    engine.wait_all();

    REQUIRE(results.size() == 1000);

    for (int i = 0; i < 1000; ++i)
        REQUIRE(results[i] == i);
}

TEST_CASE("TaskEngine parallel execution", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::promise<void> first_started;
    std::promise<void> second_started;

    auto first_result = first_started.get_future();
    auto second_result = second_started.get_future();

    TaskEngine engine(2);

    auto first = engine.submit([&] {
        first_started.set_value();

        signal.wait();

        return 100;
    });

    auto second = engine.submit([&] {
        second_started.set_value();

        signal.wait();

        return 200;
    });

    auto first_status = first_result.wait_for(5s);
    auto second_status = second_result.wait_for(5s);

    release.set_value();

    engine.wait_all();

    REQUIRE(first_status == std::future_status::ready);
    REQUIRE(second_status == std::future_status::ready);

    REQUIRE(first.get() == 100);
    REQUIRE(second.get() == 200);
}

TEST_CASE("TaskEngine large task sequence", "[task_engine]") {
    TaskEngine engine(8);

    constexpr int count = 10000;

    std::vector<TaskHandle<int>> tasks;

    tasks.reserve(count);

    for (int i = 0; i < count; ++i) {
        tasks.push_back(engine.submit([i] {
            return i * 2;
        }));
    }

    engine.wait_all();

    for (int i = 0; i < count; ++i) {
        REQUIRE(tasks[i].get() == i * 2);
        REQUIRE(engine.state(tasks[i].id()) == TaskState::Completed);
    }
}

TEST_CASE("TaskEngine concurrent submission", "[task_engine]") {
    std::atomic<int> executed = 0;

    TaskEngine engine(8);

    constexpr int producer_count = 8;
    constexpr int task_count = 1000;

    std::vector<std::jthread> producers;

    for (int i = 0; i < producer_count; ++i) {
        producers.emplace_back([&] {
            for (int j = 0; j < task_count; ++j) {
                engine.submit([&] {
                    executed.fetch_add(1, std::memory_order_relaxed);
                });
            }
        });
    }

    for (auto& producer : producers)
        producer.join();

    engine.wait_all();

    REQUIRE(executed.load() == producer_count * task_count);
}

TEST_CASE("TaskEngine concurrent unique identifiers", "[task_engine]") {
    TaskEngine engine(8);

    constexpr int producer_count = 8;
    constexpr int task_count = 1000;

    std::vector<std::vector<task_id>> identifiers(producer_count);
    std::vector<std::jthread> producers;

    for (int i = 0; i < producer_count; ++i) {
        identifiers[i].reserve(task_count);

        producers.emplace_back([&, i] {
            for (int j = 0; j < task_count; ++j) {
                auto task = engine.submit([] {});

                identifiers[i].push_back(task.id());
            }
        });
    }

    for (auto& producer : producers)
        producer.join();

    engine.wait_all();

    std::vector<task_id> results;

    for (const auto& sequence : identifiers)
        results.insert(results.end(), sequence.begin(), sequence.end());

    std::sort(results.begin(), results.end());

    REQUIRE(results.size() == producer_count * task_count);

    for (std::size_t i = 0; i < results.size(); ++i)
        REQUIRE(results[i] == i + 1);
}

TEST_CASE("TaskEngine concurrent cancellation", "[task_engine]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::atomic<int> executed = 0;
    std::atomic<int> cancelled = 0;

    TaskEngine engine(1);

    auto blocker = engine.submit([signal] {
        signal.wait();
    });

    constexpr int count = 10000;
    constexpr int thread_count = 8;

    std::vector<TaskHandle<void>> tasks;

    tasks.reserve(count);

    for (int i = 0; i < count; ++i) {
        tasks.push_back(engine.submit([&] {
            executed.fetch_add(1, std::memory_order_relaxed);
        }));
    }

    std::vector<std::jthread> threads;

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back([&, i] {
            for (int j = i; j < count; j += thread_count) {
                if (engine.cancel(tasks[j].id()))
                    cancelled.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& thread : threads)
        thread.join();

    release.set_value();

    engine.wait_all();

    REQUIRE(executed.load() == 0);
    REQUIRE(cancelled.load() == count);

    for (const auto& task : tasks) {
        REQUIRE(engine.state(task.id()) == TaskState::Cancelled);
        REQUIRE_THROWS_AS(task.get(), std::runtime_error);
    }
}

TEST_CASE("TaskEngine cancellation execution race", "[task_engine]") {
    std::atomic<int> executed = 0;

    TaskEngine engine(8);

    constexpr int count = 10000;

    std::vector<TaskHandle<void>> tasks;
    std::vector<bool> cancelled;

    tasks.reserve(count);
    cancelled.reserve(count);

    for (int i = 0; i < count; ++i) {
        auto task = engine.submit([&] {
            executed.fetch_add(1, std::memory_order_relaxed);
        });

        cancelled.push_back(engine.cancel(task.id()));
        tasks.push_back(task);
    }

    engine.wait_all();

    int cancelled_count = 0;

    for (int i = 0; i < count; ++i) {
        if (cancelled[i]) {
            ++cancelled_count;

            REQUIRE(engine.state(tasks[i].id()) == TaskState::Cancelled);
            REQUIRE_THROWS_AS(tasks[i].get(), std::runtime_error);
        }
        else {
            REQUIRE(engine.state(tasks[i].id()) == TaskState::Completed);
            REQUIRE_NOTHROW(tasks[i].get());
        }
    }

    REQUIRE(executed.load() + cancelled_count == count);
}

TEST_CASE("TaskEngine concurrent dependency chains", "[task_engine]") {
    TaskEngine engine(8);

    constexpr int chain_count = 8;
    constexpr int chain_length = 1000;

    std::vector<TaskHandle<int>> results(chain_count);
    std::vector<std::jthread> producers;

    for (int i = 0; i < chain_count; ++i) {
        producers.emplace_back([&, i] {
            auto task = engine.submit([] {
                return 0;
            });

            for (int j = 0; j < chain_length; ++j) {
                task = engine.submit_after({task.id()}, [task] {
                    return task.get() + 1;
                });
            }

            results[i] = task;
        });
    }

    for (auto& producer : producers)
        producer.join();

    engine.wait_all();

    for (const auto& result : results)
        REQUIRE(result.get() == chain_length);
}

TEST_CASE("TaskEngine destructor waits for tasks", "[task_engine]") {
    std::atomic<int> counter = 0;

    {
        TaskEngine engine(4);

        for (int i = 0; i < 10000; ++i) {
            engine.submit([&] {
                counter.fetch_add(1, std::memory_order_relaxed);
            });
        }
    }

    REQUIRE(counter.load() == 10000);
}

TEST_CASE("TaskEngine handle survives engine destruction", "[task_engine]") {
    TaskHandle<int> task;

    {
        TaskEngine engine(2);

        task = engine.submit([] {
            return 100;
        });
    }

    REQUIRE(task.valid());
    REQUIRE(task.get() == 100);
}

TEST_CASE("TaskEngine destructor resolves dependencies", "[task_engine]") {
    TaskHandle<int> result;

    {
        TaskEngine engine(4);

        auto first = engine.submit([] {
            return 100;
        });

        auto second = engine.submit_after({first.id()}, [first] {
            return first.get() * 2;
        });

        result = engine.submit_after({second.id()}, [second] {
            return second.get() * 3;
        });
    }

    REQUIRE(result.get() == 600);
}

TEST_CASE("TaskEngine independent instances", "[task_engine]") {
    TaskEngine first(2);
    TaskEngine second(2);

    auto a = first.submit([] {
        return 100;
    });

    auto b = second.submit([] {
        return 200;
    });

    REQUIRE(a.id() == 1);
    REQUIRE(b.id() == 1);

    REQUIRE(a.get() == 100);
    REQUIRE(b.get() == 200);
}