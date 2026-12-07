#include <catch2/catch_test_macros.hpp>

#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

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

TEST_CASE("Scheduler empty wait", "[scheduler]") {
    Scheduler scheduler;

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler submit task", "[scheduler]") {
    Scheduler scheduler;

    auto task = make_task();

    auto id = scheduler.submit(task, {});

    REQUIRE(id == 1);
    REQUIRE(task->id == id);
    REQUIRE(scheduler.state(id) == TaskState::Ready);
}

TEST_CASE("Scheduler unique identifiers", "[scheduler]") {
    Scheduler scheduler;

    for (task_id i = 1; i <= 1000; ++i)
        REQUIRE(scheduler.submit(make_task(), {}) == i);
}

TEST_CASE("Scheduler acquire task", "[scheduler]") {
    Scheduler scheduler;

    auto task = make_task();

    auto id = scheduler.submit(task, {});

    auto acquired = scheduler.acquire();

    REQUIRE(acquired == task);
    REQUIRE(acquired->id == id);
    REQUIRE(scheduler.state(id) == TaskState::Running);
}

TEST_CASE("Scheduler complete task", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(id, TaskState::Completed);

    REQUIRE(scheduler.state(id) == TaskState::Completed);
    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler failed task", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(id, TaskState::Failed);

    REQUIRE(scheduler.state(id) == TaskState::Failed);
    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler FIFO acquisition", "[scheduler]") {
    Scheduler scheduler;

    constexpr task_id count = 1000;

    for (task_id i = 1; i <= count; ++i)
        scheduler.submit(make_task(), {});

    for (task_id i = 1; i <= count; ++i) {
        auto task = scheduler.acquire();

        REQUIRE(task->id == i);
        REQUIRE(scheduler.state(i) == TaskState::Running);

        scheduler.complete(i, TaskState::Completed);
    }

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler single dependency", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.state(first) == TaskState::Ready);
    REQUIRE(scheduler.state(second) == TaskState::Pending);

    REQUIRE(scheduler.acquire()->id == first);

    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.state(second) == TaskState::Ready);
    REQUIRE(scheduler.acquire()->id == second);

    scheduler.complete(second, TaskState::Completed);

    REQUIRE(scheduler.state(second) == TaskState::Completed);
}

TEST_CASE("Scheduler multiple dependencies", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});
    auto second = scheduler.submit(make_task(), {});

    std::array<task_id, 2> dependencies = {first, second};

    auto third = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.state(third) == TaskState::Pending);

    scheduler.acquire();
    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.state(third) == TaskState::Pending);

    scheduler.acquire();
    scheduler.complete(second, TaskState::Completed);

    REQUIRE(scheduler.state(third) == TaskState::Ready);
    REQUIRE(scheduler.acquire()->id == third);

    scheduler.complete(third, TaskState::Completed);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler completed dependency", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(first, TaskState::Completed);

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.state(second) == TaskState::Ready);
    REQUIRE(scheduler.acquire()->id == second);

    scheduler.complete(second, TaskState::Completed);
}

TEST_CASE("Scheduler failed dependency", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto task = make_task();

    int cancellations = 0;

    task->cancellation = [&] {
        ++cancellations;
    };

    auto second = scheduler.submit(task, dependencies);

    scheduler.acquire();
    scheduler.complete(first, TaskState::Failed);

    REQUIRE(scheduler.state(first) == TaskState::Failed);
    REQUIRE(scheduler.state(second) == TaskState::Cancelled);
    REQUIRE(cancellations == 1);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler submit after failed dependency", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(first, TaskState::Failed);

    std::array<task_id, 1> dependencies = {first};

    auto task = make_task();

    bool cancelled = false;

    task->cancellation = [&] {
        cancelled = true;
    };

    auto second = scheduler.submit(task, dependencies);

    REQUIRE(scheduler.state(second) == TaskState::Cancelled);
    REQUIRE(cancelled);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler cancel ready task", "[scheduler]") {
    Scheduler scheduler;

    auto task = make_task();

    int cancellations = 0;

    task->cancellation = [&] {
        ++cancellations;
    };

    auto id = scheduler.submit(task, {});

    REQUIRE(scheduler.cancel(id));
    REQUIRE(scheduler.state(id) == TaskState::Cancelled);
    REQUIRE(cancellations == 1);

    REQUIRE_FALSE(scheduler.cancel(id));
    REQUIRE(cancellations == 1);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler cancel pending task", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.state(second) == TaskState::Pending);
    REQUIRE(scheduler.cancel(second));

    scheduler.acquire();
    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.state(first) == TaskState::Completed);
    REQUIRE(scheduler.state(second) == TaskState::Cancelled);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler cancel running task", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    scheduler.acquire();

    REQUIRE_FALSE(scheduler.cancel(id));
    REQUIRE(scheduler.state(id) == TaskState::Running);

    scheduler.complete(id, TaskState::Completed);
}

TEST_CASE("Scheduler cancel completed task", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(id, TaskState::Completed);

    REQUIRE_FALSE(scheduler.cancel(id));
    REQUIRE(scheduler.state(id) == TaskState::Completed);
}

TEST_CASE("Scheduler cancel failed task", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    scheduler.acquire();
    scheduler.complete(id, TaskState::Failed);

    REQUIRE_FALSE(scheduler.cancel(id));
    REQUIRE(scheduler.state(id) == TaskState::Failed);
}

TEST_CASE("Scheduler skips cancelled queue entries", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});
    auto second = scheduler.submit(make_task(), {});
    auto third = scheduler.submit(make_task(), {});

    REQUIRE(scheduler.cancel(first));
    REQUIRE(scheduler.cancel(second));

    REQUIRE(scheduler.acquire()->id == third);

    scheduler.complete(third, TaskState::Completed);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler cascading cancellation", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);

    dependencies[0] = second;

    auto third = scheduler.submit(make_task(), dependencies);

    dependencies[0] = third;

    auto fourth = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.cancel(first));

    REQUIRE(scheduler.state(first) == TaskState::Cancelled);
    REQUIRE(scheduler.state(second) == TaskState::Cancelled);
    REQUIRE(scheduler.state(third) == TaskState::Cancelled);
    REQUIRE(scheduler.state(fourth) == TaskState::Cancelled);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler diamond dependency graph", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);
    auto third = scheduler.submit(make_task(), dependencies);

    std::array<task_id, 2> final_dependencies = {second, third};

    auto fourth = scheduler.submit(make_task(), final_dependencies);

    REQUIRE(scheduler.acquire()->id == first);

    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.state(second) == TaskState::Ready);
    REQUIRE(scheduler.state(third) == TaskState::Ready);
    REQUIRE(scheduler.state(fourth) == TaskState::Pending);

    REQUIRE(scheduler.acquire()->id == second);

    scheduler.complete(second, TaskState::Completed);

    REQUIRE(scheduler.state(fourth) == TaskState::Pending);

    REQUIRE(scheduler.acquire()->id == third);

    scheduler.complete(third, TaskState::Completed);

    REQUIRE(scheduler.state(fourth) == TaskState::Ready);
    REQUIRE(scheduler.acquire()->id == fourth);

    scheduler.complete(fourth, TaskState::Completed);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler diamond cancellation", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 1> dependencies = {first};

    auto second = scheduler.submit(make_task(), dependencies);
    auto third = scheduler.submit(make_task(), dependencies);

    std::array<task_id, 2> final_dependencies = {second, third};

    auto task = make_task();

    int cancellations = 0;

    task->cancellation = [&] {
        ++cancellations;
    };

    auto fourth = scheduler.submit(task, final_dependencies);

    REQUIRE(scheduler.cancel(first));

    REQUIRE(scheduler.state(second) == TaskState::Cancelled);
    REQUIRE(scheduler.state(third) == TaskState::Cancelled);
    REQUIRE(scheduler.state(fourth) == TaskState::Cancelled);

    REQUIRE(cancellations == 1);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler repeated dependencies", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});

    std::array<task_id, 3> dependencies = {first, first, first};

    auto second = scheduler.submit(make_task(), dependencies);

    REQUIRE(scheduler.state(second) == TaskState::Pending);
    REQUIRE(scheduler.acquire()->id == first);

    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.state(second) == TaskState::Ready);
    REQUIRE(scheduler.acquire()->id == second);

    scheduler.complete(second, TaskState::Completed);

    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler unknown dependency", "[scheduler]") {
    Scheduler scheduler;

    std::array<task_id, 1> dependencies = {999};

    REQUIRE_THROWS_AS(
        scheduler.submit(make_task(), dependencies),
        std::out_of_range
    );

    REQUIRE(scheduler.submit(make_task(), {}) == 1);
}

TEST_CASE("Scheduler unknown identifier", "[scheduler]") {
    Scheduler scheduler;

    REQUIRE_THROWS_AS(scheduler.state(999), std::out_of_range);
    REQUIRE_THROWS_AS(scheduler.cancel(999), std::out_of_range);

    REQUIRE_THROWS_AS(
        scheduler.complete(999, TaskState::Completed),
        std::out_of_range
    );
}

TEST_CASE("Scheduler invalid completion", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    REQUIRE_THROWS_AS(
        scheduler.complete(id, TaskState::Completed),
        std::logic_error
    );

    scheduler.acquire();

    REQUIRE_THROWS_AS(
        scheduler.complete(id, TaskState::Pending),
        std::logic_error
    );

    REQUIRE_THROWS_AS(
        scheduler.complete(id, TaskState::Cancelled),
        std::logic_error
    );

    REQUIRE(scheduler.state(id) == TaskState::Running);

    scheduler.complete(id, TaskState::Completed);

    REQUIRE_THROWS_AS(
        scheduler.complete(id, TaskState::Completed),
        std::logic_error
    );
}

TEST_CASE("Scheduler close empty", "[scheduler]") {
    Scheduler scheduler;

    scheduler.close();

    REQUIRE(scheduler.acquire() == nullptr);
    REQUIRE_NOTHROW(scheduler.wait_all());
}

TEST_CASE("Scheduler submit after close", "[scheduler]") {
    Scheduler scheduler;

    scheduler.close();

    REQUIRE_THROWS_AS(
        scheduler.submit(make_task(), {}),
        std::logic_error
    );
}

TEST_CASE("Scheduler drain after close", "[scheduler]") {
    Scheduler scheduler;

    auto first = scheduler.submit(make_task(), {});
    auto second = scheduler.submit(make_task(), {});

    scheduler.close();

    REQUIRE(scheduler.acquire()->id == first);

    scheduler.complete(first, TaskState::Completed);

    REQUIRE(scheduler.acquire()->id == second);

    scheduler.complete(second, TaskState::Completed);

    REQUIRE(scheduler.acquire() == nullptr);
}

TEST_CASE("Scheduler close with cancelled entries", "[scheduler]") {
    Scheduler scheduler;

    auto id = scheduler.submit(make_task(), {});

    REQUIRE(scheduler.cancel(id));

    scheduler.close();

    REQUIRE(scheduler.acquire() == nullptr);
}

TEST_CASE("Scheduler repeated close", "[scheduler]") {
    Scheduler scheduler;

    scheduler.close();
    scheduler.close();

    REQUIRE(scheduler.acquire() == nullptr);
}

TEST_CASE("Scheduler releases completed task", "[scheduler]") {
    Scheduler scheduler;

    auto task = make_task();

    std::weak_ptr<Task> reference = task;

    auto id = scheduler.submit(task, {});

    task.reset();

    {
        auto acquired = scheduler.acquire();

        REQUIRE_FALSE(reference.expired());

        scheduler.complete(id, TaskState::Completed);
    }

    REQUIRE(reference.expired());
    REQUIRE(scheduler.state(id) == TaskState::Completed);
}

TEST_CASE("Scheduler releases cancelled task", "[scheduler]") {
    Scheduler scheduler;

    auto task = make_task();

    std::weak_ptr<Task> reference = task;

    auto id = scheduler.submit(task, {});

    task.reset();

    REQUIRE(scheduler.cancel(id));
    REQUIRE(reference.expired());
}

TEST_CASE("Scheduler long dependency chain", "[scheduler]") {
    Scheduler scheduler;

    constexpr task_id count = 10000;

    auto id = scheduler.submit(make_task(), {});

    for (task_id i = 2; i <= count; ++i) {
        std::array<task_id, 1> dependencies = {id};

        id = scheduler.submit(make_task(), dependencies);
    }

    for (task_id i = 1; i <= count; ++i) {
        auto task = scheduler.acquire();

        REQUIRE(task->id == i);

        scheduler.complete(i, TaskState::Completed);
    }

    REQUIRE_NOTHROW(scheduler.wait_all());
    REQUIRE(scheduler.state(count) == TaskState::Completed);
}

TEST_CASE("Scheduler long cascading cancellation", "[scheduler]") {
    Scheduler scheduler;

    constexpr task_id count = 10000;

    auto id = scheduler.submit(make_task(), {});

    for (task_id i = 2; i <= count; ++i) {
        std::array<task_id, 1> dependencies = {id};

        id = scheduler.submit(make_task(), dependencies);
    }

    REQUIRE(scheduler.cancel(1));

    for (task_id i = 1; i <= count; ++i)
        REQUIRE(scheduler.state(i) == TaskState::Cancelled);

    REQUIRE_NOTHROW(scheduler.wait_all());
}