#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <utility>

#include <TaskEngine/Task.hpp>

using namespace QProj::TaskEngine;

TEST_CASE("Task default initialization", "[task]") {
    Task task;

    REQUIRE(task.id == 0);
    REQUIRE_FALSE(static_cast<bool>(task.function));
    REQUIRE_FALSE(static_cast<bool>(task.cancellation));
}

TEST_CASE("Task identifier assignment", "[task]") {
    Task task;

    task.id = 100;

    REQUIRE(task.id == 100);
}

TEST_CASE("Task execution", "[task]") {
    Task task;

    int value = 0;

    task.function = [&] {
        value = 100;
        return TaskState::Completed;
    };

    REQUIRE(task.function() == TaskState::Completed);
    REQUIRE(value == 100);
}

TEST_CASE("Task failed execution", "[task]") {
    Task task;

    task.function = [] {
        return TaskState::Failed;
    };

    REQUIRE(task.function() == TaskState::Failed);
}

TEST_CASE("Task cancellation", "[task]") {
    Task task;

    bool cancelled = false;

    task.cancellation = [&] {
        cancelled = true;
    };

    task.cancellation();

    REQUIRE(cancelled);
}

TEST_CASE("Task move-only callable", "[task]") {
    Task task;

    int result = 0;

    task.function = [value = std::make_unique<int>(100), &result] {
        result = *value;
        return TaskState::Completed;
    };

    REQUIRE(task.function() == TaskState::Completed);
    REQUIRE(result == 100);
}

TEST_CASE("Task move construction", "[task]") {
    Task first;

    first.id = 123;
    first.function = [] {
        return TaskState::Completed;
    };

    Task second = std::move(first);

    REQUIRE(second.id == 123);
    REQUIRE(second.function() == TaskState::Completed);
}

TEST_CASE("Task move assignment", "[task]") {
    Task first;
    Task second;

    first.id = 456;
    first.function = [] {
        return TaskState::Failed;
    };

    second = std::move(first);

    REQUIRE(second.id == 456);
    REQUIRE(second.function() == TaskState::Failed);
}