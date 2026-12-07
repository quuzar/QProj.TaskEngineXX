#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include <TaskEngine/TaskHandle.hpp>

using namespace QProj::TaskEngine;

TEST_CASE("TaskHandle default initialization", "[task_handle]") {
    TaskHandle<int> handle;

    REQUIRE(handle.id() == 0);
    REQUIRE_FALSE(handle.valid());
}

TEST_CASE("TaskHandle initialization", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(100, promise.get_future().share());

    REQUIRE(handle.id() == 100);
    REQUIRE(handle.valid());
}

TEST_CASE("TaskHandle integer result", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(1, promise.get_future().share());

    promise.set_value(123);

    REQUIRE(handle.get() == 123);
}

TEST_CASE("TaskHandle string result", "[task_handle]") {
    std::promise<std::string> promise;

    TaskHandle<std::string> handle(1, promise.get_future().share());

    promise.set_value("Hello World");

    REQUIRE(handle.get() == "Hello World");
}

TEST_CASE("TaskHandle void result", "[task_handle]") {
    std::promise<void> promise;

    TaskHandle<void> handle(1, promise.get_future().share());

    promise.set_value();

    REQUIRE_NOTHROW(handle.get());
}

TEST_CASE("TaskHandle reference result", "[task_handle]") {
    int value = 100;

    std::promise<int&> promise;

    TaskHandle<int&> handle(1, promise.get_future().share());

    promise.set_value(value);

    REQUIRE(&handle.get() == &value);

    handle.get() = 200;

    REQUIRE(value == 200);
}

TEST_CASE("TaskHandle move-only result", "[task_handle]") {
    std::promise<std::unique_ptr<int>> promise;

    TaskHandle<std::unique_ptr<int>> handle(1, promise.get_future().share());

    promise.set_value(std::make_unique<int>(100));

    REQUIRE(handle.get() != nullptr);
    REQUIRE(*handle.get() == 100);
}

TEST_CASE("TaskHandle repeated result access", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(1, promise.get_future().share());

    promise.set_value(100);

    for (int i = 0; i < 100; ++i)
        REQUIRE(handle.get() == 100);
}

TEST_CASE("TaskHandle copy construction", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> first(10, promise.get_future().share());
    TaskHandle<int> second = first;

    promise.set_value(100);

    REQUIRE(first.id() == second.id());
    REQUIRE(first.get() == second.get());
    REQUIRE(first.valid());
    REQUIRE(second.valid());
}

TEST_CASE("TaskHandle copy assignment", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> first(10, promise.get_future().share());
    TaskHandle<int> second;

    second = first;

    promise.set_value(100);

    REQUIRE(second.valid());
    REQUIRE(second.id() == 10);
    REQUIRE(second.get() == 100);
}

TEST_CASE("TaskHandle move construction", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> first(10, promise.get_future().share());
    TaskHandle<int> second = std::move(first);

    promise.set_value(100);

    REQUIRE_FALSE(first.valid());
    REQUIRE(second.valid());
    REQUIRE(second.id() == 10);
    REQUIRE(second.get() == 100);
}

TEST_CASE("TaskHandle move assignment", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> first(10, promise.get_future().share());
    TaskHandle<int> second;

    second = std::move(first);

    promise.set_value(100);

    REQUIRE_FALSE(first.valid());
    REQUIRE(second.valid());
    REQUIRE(second.id() == 10);
    REQUIRE(second.get() == 100);
}

TEST_CASE("TaskHandle wait", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(1, promise.get_future().share());

    promise.set_value(100);

    REQUIRE_NOTHROW(handle.wait());
    REQUIRE(handle.get() == 100);
}

TEST_CASE("TaskHandle exception propagation", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(1, promise.get_future().share());

    promise.set_exception(
        std::make_exception_ptr(std::runtime_error("Task failed"))
    );

    REQUIRE_THROWS_AS(handle.get(), std::runtime_error);
    REQUIRE_THROWS_WITH(handle.get(), "Task failed");
    REQUIRE(handle.valid());
}

TEST_CASE("TaskHandle wait with exception", "[task_handle]") {
    std::promise<int> promise;

    TaskHandle<int> handle(1, promise.get_future().share());

    promise.set_exception(
        std::make_exception_ptr(std::runtime_error("Task failed"))
    );

    REQUIRE_NOTHROW(handle.wait());
    REQUIRE_THROWS_AS(handle.get(), std::runtime_error);
}

TEST_CASE("TaskHandle broken promise", "[task_handle]") {
    TaskHandle<int> handle;

    {
        std::promise<int> promise;

        handle = TaskHandle<int>(1, promise.get_future().share());
    }

    REQUIRE_THROWS_AS(handle.get(), std::future_error);
}

TEST_CASE("TaskHandle shared result address", "[task_handle]") {
    std::promise<std::string> promise;

    TaskHandle<std::string> first(1, promise.get_future().share());
    TaskHandle<std::string> second = first;

    promise.set_value("Shared result");

    REQUIRE(&first.get() == &second.get());
}