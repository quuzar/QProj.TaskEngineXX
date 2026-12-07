#include <catch2/catch_test_macros.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <thread>
#include <vector>

#include <TaskEngine/ThreadPool.hpp>

using namespace QProj::TaskEngine;
using namespace std::chrono_literals;

TEST_CASE("ThreadPool single worker", "[thread_pool]") {
    Scheduler scheduler;
    ThreadPool pool(scheduler, 1);

    REQUIRE(pool.size() == 1);
}

TEST_CASE("ThreadPool multiple workers", "[thread_pool]") {
    Scheduler scheduler;
    ThreadPool pool(scheduler, 8);

    REQUIRE(pool.size() == 8);
}

TEST_CASE("ThreadPool automatic worker count", "[thread_pool]") {
    Scheduler scheduler;
    ThreadPool pool(scheduler, 0);

    auto count = std::thread::hardware_concurrency();

    REQUIRE(pool.size() == (count == 0 ? 1 : count));
}

TEST_CASE("ThreadPool execute task", "[thread_pool]") {
    std::atomic<int> value = 0;

    Scheduler scheduler;
    ThreadPool pool(scheduler, 1);

    auto task = std::make_shared<Task>();

    task->function = [&] {
        value.store(100);

        return TaskState::Completed;
    };

    auto id = scheduler.submit(task, {});

    scheduler.wait_all();

    REQUIRE(value.load() == 100);
    REQUIRE(scheduler.state(id) == TaskState::Completed);
}

TEST_CASE("ThreadPool failed task", "[thread_pool]") {
    Scheduler scheduler;
    ThreadPool pool(scheduler, 1);

    auto task = std::make_shared<Task>();

    task->function = [] {
        return TaskState::Failed;
    };

    auto id = scheduler.submit(task, {});

    scheduler.wait_all();

    REQUIRE(scheduler.state(id) == TaskState::Failed);
}

TEST_CASE("ThreadPool executes tasks submitted before initialization", "[thread_pool]") {
    std::atomic<int> value = 0;

    Scheduler scheduler;

    auto task = std::make_shared<Task>();

    task->function = [&] {
        ++value;

        return TaskState::Completed;
    };

    auto id = scheduler.submit(task, {});

    ThreadPool pool(scheduler, 2);

    scheduler.wait_all();

    REQUIRE(value.load() == 1);
    REQUIRE(scheduler.state(id) == TaskState::Completed);
}

TEST_CASE("ThreadPool single worker FIFO execution", "[thread_pool]") {
    std::vector<int> results;

    Scheduler scheduler;
    ThreadPool pool(scheduler, 1);

    for (int i = 0; i < 1000; ++i) {
        auto task = std::make_shared<Task>();

        task->function = [&, i] {
            results.push_back(i);

            return TaskState::Completed;
        };

        scheduler.submit(task, {});
    }

    scheduler.wait_all();

    REQUIRE(results.size() == 1000);

    for (int i = 0; i < 1000; ++i)
        REQUIRE(results[i] == i);
}

TEST_CASE("ThreadPool parallel execution", "[thread_pool]") {
    std::promise<void> release;
    auto signal = release.get_future().share();

    std::promise<void> first_started;
    std::promise<void> second_started;

    auto first_result = first_started.get_future();
    auto second_result = second_started.get_future();

    Scheduler scheduler;
    ThreadPool pool(scheduler, 2);

    auto first = std::make_shared<Task>();
    auto second = std::make_shared<Task>();

    first->function = [&] {
        first_started.set_value();

        signal.wait();

        return TaskState::Completed;
    };

    second->function = [&] {
        second_started.set_value();

        signal.wait();

        return TaskState::Completed;
    };

    scheduler.submit(first, {});
    scheduler.submit(second, {});

    auto first_status = first_result.wait_for(5s);
    auto second_status = second_result.wait_for(5s);

    release.set_value();

    scheduler.wait_all();

    REQUIRE(first_status == std::future_status::ready);
    REQUIRE(second_status == std::future_status::ready);
}

TEST_CASE("ThreadPool large task sequence", "[thread_pool]") {
    std::atomic<int> counter = 0;

    Scheduler scheduler;
    ThreadPool pool(scheduler, 8);

    constexpr int count = 10000;

    for (int i = 0; i < count; ++i) {
        auto task = std::make_shared<Task>();

        task->function = [&] {
            counter.fetch_add(1, std::memory_order_relaxed);

            return TaskState::Completed;
        };

        scheduler.submit(task, {});
    }

    scheduler.wait_all();

    REQUIRE(counter.load() == count);
}

TEST_CASE("ThreadPool dependency execution", "[thread_pool]") {
    std::atomic<int> value = 0;

    Scheduler scheduler;
    ThreadPool pool(scheduler, 4);

    auto first = std::make_shared<Task>();
    auto second = std::make_shared<Task>();

    first->function = [&] {
        value.store(100);

        return TaskState::Completed;
    };

    second->function = [&] {
        value.fetch_add(200);

        return TaskState::Completed;
    };

    auto first_id = scheduler.submit(first, {});

    std::array<task_id, 1> dependencies = {first_id};

    auto second_id = scheduler.submit(second, dependencies);

    scheduler.wait_all();

    REQUIRE(value.load() == 300);
    REQUIRE(scheduler.state(first_id) == TaskState::Completed);
    REQUIRE(scheduler.state(second_id) == TaskState::Completed);
}

TEST_CASE("ThreadPool cancelled tasks are not executed", "[thread_pool]") {
    std::atomic<int> executed = 0;
    std::atomic<int> cancelled = 0;

    Scheduler scheduler;

    auto task = std::make_shared<Task>();

    task->function = [&] {
        ++executed;

        return TaskState::Completed;
    };

    task->cancellation = [&] {
        ++cancelled;
    };

    auto id = scheduler.submit(task, {});

    REQUIRE(scheduler.cancel(id));

    ThreadPool pool(scheduler, 2);

    scheduler.wait_all();

    REQUIRE(executed.load() == 0);
    REQUIRE(cancelled.load() == 1);
}

TEST_CASE("ThreadPool destructor drains tasks", "[thread_pool]") {
    std::atomic<int> counter = 0;

    Scheduler scheduler;

    {
        ThreadPool pool(scheduler, 4);

        for (int i = 0; i < 1000; ++i) {
            auto task = std::make_shared<Task>();

            task->function = [&] {
                ++counter;

                return TaskState::Completed;
            };

            scheduler.submit(task, {});
        }
    }

    REQUIRE(counter.load() == 1000);
}

TEST_CASE("ThreadPool destructor drains dependencies", "[thread_pool]") {
    std::atomic<int> counter = 0;

    Scheduler scheduler;

    {
        ThreadPool pool(scheduler, 4);

        auto first = std::make_shared<Task>();

        first->function = [&] {
            ++counter;

            return TaskState::Completed;
        };

        auto id = scheduler.submit(first, {});

        for (int i = 1; i < 1000; ++i) {
            auto task = std::make_shared<Task>();

            task->function = [&] {
                ++counter;

                return TaskState::Completed;
            };

            std::array<task_id, 1> dependencies = {id};

            id = scheduler.submit(task, dependencies);
        }
    }

    REQUIRE(counter.load() == 1000);
}

TEST_CASE("ThreadPool destructor closes scheduler", "[thread_pool]") {
    Scheduler scheduler;

    {
        ThreadPool pool(scheduler, 2);
    }

    REQUIRE(scheduler.acquire() == nullptr);

    auto task = std::make_shared<Task>();

    REQUIRE_THROWS_AS(scheduler.submit(task, {}), std::logic_error);
}