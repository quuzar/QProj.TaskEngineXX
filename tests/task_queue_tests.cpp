#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include <TaskEngine/TaskQueue.hpp>

using namespace QProj::TaskEngine;

TEST_CASE("TaskQueue default initialization", "[task_queue]") {
    TaskQueue queue;

    REQUIRE(queue.empty());
    REQUIRE(queue.size() == 0);
}

TEST_CASE("TaskQueue push", "[task_queue]") {
    TaskQueue queue;

    queue.push(1);

    REQUIRE_FALSE(queue.empty());
    REQUIRE(queue.size() == 1);

    queue.push(2);

    REQUIRE(queue.size() == 2);
}

TEST_CASE("TaskQueue pop", "[task_queue]") {
    TaskQueue queue;

    queue.push(100);

    REQUIRE(queue.pop() == 100);
    REQUIRE(queue.empty());
    REQUIRE(queue.size() == 0);
}

TEST_CASE("TaskQueue FIFO order", "[task_queue]") {
    TaskQueue queue;

    queue.push(100);
    queue.push(200);
    queue.push(300);
    queue.push(400);

    REQUIRE(queue.pop() == 100);
    REQUIRE(queue.pop() == 200);
    REQUIRE(queue.pop() == 300);
    REQUIRE(queue.pop() == 400);

    REQUIRE(queue.empty());
}

TEST_CASE("TaskQueue empty pop", "[task_queue]") {
    TaskQueue queue;

    REQUIRE_THROWS_AS(queue.pop(), std::logic_error);
    REQUIRE(queue.empty());
}

TEST_CASE("TaskQueue repeated identifiers", "[task_queue]") {
    TaskQueue queue;

    queue.push(100);
    queue.push(100);
    queue.push(100);

    REQUIRE(queue.size() == 3);

    REQUIRE(queue.pop() == 100);
    REQUIRE(queue.pop() == 100);
    REQUIRE(queue.pop() == 100);

    REQUIRE(queue.empty());
}

TEST_CASE("TaskQueue alternating operations", "[task_queue]") {
    TaskQueue queue;

    queue.push(1);
    queue.push(2);

    REQUIRE(queue.pop() == 1);

    queue.push(3);

    REQUIRE(queue.pop() == 2);

    queue.push(4);

    REQUIRE(queue.pop() == 3);
    REQUIRE(queue.pop() == 4);

    REQUIRE(queue.empty());
}

TEST_CASE("TaskQueue reuse", "[task_queue]") {
    TaskQueue queue;

    for (task_id i = 1; i <= 1000; ++i) {
        queue.push(i);

        REQUIRE(queue.size() == 1);
        REQUIRE(queue.pop() == i);
        REQUIRE(queue.empty());
    }
}

TEST_CASE("TaskQueue large sequence", "[task_queue]") {
    TaskQueue queue;

    constexpr task_id count = 100000;

    for (task_id i = 1; i <= count; ++i)
        queue.push(i);

    REQUIRE(queue.size() == count);

    for (task_id i = 1; i <= count; ++i)
        REQUIRE(queue.pop() == i);

    REQUIRE(queue.empty());
    REQUIRE(queue.size() == 0);
}