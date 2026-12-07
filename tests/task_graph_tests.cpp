#include <catch2/catch_test_macros.hpp>

#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

#include <TaskEngine/TaskGraph.hpp>

using namespace QProj::TaskEngine;

namespace {
    std::shared_ptr<Task> make_task(task_id id) {
        auto task = std::make_shared<Task>();

        task->id = id;

        return task;
    }
}

TEST_CASE("TaskGraph insert without dependencies", "[task_graph]") {
    TaskGraph graph;

    auto task = make_task(1);

    auto& node = graph.insert(task, {});

    REQUIRE(node.task == task);
    REQUIRE(node.state == TaskState::Ready);
    REQUIRE(node.remaining == 0);
    REQUIRE(node.dependents.empty());
}

TEST_CASE("TaskGraph single dependency", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});

    std::array<task_id, 1> dependencies = {1};

    auto& node = graph.insert(make_task(2), dependencies);

    REQUIRE(node.state == TaskState::Pending);
    REQUIRE(node.remaining == 1);

    REQUIRE(graph.at(1).dependents.size() == 1);
    REQUIRE(graph.at(1).dependents[0] == 2);
}

TEST_CASE("TaskGraph multiple dependencies", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.insert(make_task(2), {});
    graph.insert(make_task(3), {});

    std::array<task_id, 3> dependencies = {1, 2, 3};

    auto& node = graph.insert(make_task(4), dependencies);

    REQUIRE(node.state == TaskState::Pending);
    REQUIRE(node.remaining == 3);

    for (task_id i = 1; i <= 3; ++i) {
        REQUIRE(graph.at(i).dependents.size() == 1);
        REQUIRE(graph.at(i).dependents[0] == 4);
    }
}

TEST_CASE("TaskGraph multiple dependents", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});

    std::array<task_id, 1> dependencies = {1};

    graph.insert(make_task(2), dependencies);
    graph.insert(make_task(3), dependencies);
    graph.insert(make_task(4), dependencies);

    const auto& node = graph.at(1);

    REQUIRE(node.dependents.size() == 3);
    REQUIRE(node.dependents[0] == 2);
    REQUIRE(node.dependents[1] == 3);
    REQUIRE(node.dependents[2] == 4);
}

TEST_CASE("TaskGraph completed dependency", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.at(1).state = TaskState::Completed;

    std::array<task_id, 1> dependencies = {1};

    auto& node = graph.insert(make_task(2), dependencies);

    REQUIRE(node.state == TaskState::Ready);
    REQUIRE(node.remaining == 0);
    REQUIRE(graph.at(1).dependents.empty());
}

TEST_CASE("TaskGraph partially completed dependencies", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.insert(make_task(2), {});
    graph.insert(make_task(3), {});

    graph.at(1).state = TaskState::Completed;

    std::array<task_id, 3> dependencies = {1, 2, 3};

    auto& node = graph.insert(make_task(4), dependencies);

    REQUIRE(node.state == TaskState::Pending);
    REQUIRE(node.remaining == 2);

    REQUIRE(graph.at(1).dependents.empty());
    REQUIRE(graph.at(2).dependents.size() == 1);
    REQUIRE(graph.at(3).dependents.size() == 1);
}

TEST_CASE("TaskGraph failed dependency", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.at(1).state = TaskState::Failed;

    std::array<task_id, 1> dependencies = {1};

    auto& node = graph.insert(make_task(2), dependencies);

    REQUIRE(node.state == TaskState::Cancelled);
    REQUIRE(node.remaining == 0);
    REQUIRE(graph.at(1).dependents.empty());
}

TEST_CASE("TaskGraph cancelled dependency", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.at(1).state = TaskState::Cancelled;

    std::array<task_id, 1> dependencies = {1};

    auto& node = graph.insert(make_task(2), dependencies);

    REQUIRE(node.state == TaskState::Cancelled);
    REQUIRE(node.remaining == 0);
}

TEST_CASE("TaskGraph mixed failed and pending dependencies", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.insert(make_task(2), {});

    graph.at(1).state = TaskState::Failed;

    std::array<task_id, 2> dependencies = {1, 2};

    auto& node = graph.insert(make_task(3), dependencies);

    REQUIRE(node.state == TaskState::Cancelled);
    REQUIRE(graph.at(1).dependents.empty());
    REQUIRE(graph.at(2).dependents.empty());
}

TEST_CASE("TaskGraph unknown dependency", "[task_graph]") {
    TaskGraph graph;

    std::array<task_id, 1> dependencies = {999};

    REQUIRE_THROWS_AS(
        graph.insert(make_task(1), dependencies),
        std::out_of_range
    );

    REQUIRE_THROWS_AS(graph.at(1), std::out_of_range);
}

TEST_CASE("TaskGraph invalid dependency insertion", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});

    std::array<task_id, 2> dependencies = {1, 999};

    REQUIRE_THROWS_AS(
        graph.insert(make_task(2), dependencies),
        std::out_of_range
    );

    REQUIRE(graph.at(1).dependents.empty());
    REQUIRE_THROWS_AS(graph.at(2), std::out_of_range);
}

TEST_CASE("TaskGraph duplicate identifier", "[task_graph]") {
    TaskGraph graph;

    auto task = make_task(1);

    graph.insert(task, {});

    REQUIRE_THROWS_AS(graph.insert(make_task(1), {}), std::logic_error);
    REQUIRE(graph.at(1).task == task);
}

TEST_CASE("TaskGraph self dependency", "[task_graph]") {
    TaskGraph graph;

    std::array<task_id, 1> dependencies = {1};

    REQUIRE_THROWS_AS(
        graph.insert(make_task(1), dependencies),
        std::out_of_range
    );
}

TEST_CASE("TaskGraph const access", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});

    const TaskGraph& reference = graph;

    REQUIRE(reference.at(1).state == TaskState::Ready);
    REQUIRE(reference.at(1).task->id == 1);
}

TEST_CASE("TaskGraph unknown identifier", "[task_graph]") {
    TaskGraph graph;

    REQUIRE_THROWS_AS(graph.at(999), std::out_of_range);

    const TaskGraph& reference = graph;

    REQUIRE_THROWS_AS(reference.at(999), std::out_of_range);
}

TEST_CASE("TaskGraph erase independent node", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});
    graph.insert(make_task(2), {});

    graph.erase(1);

    REQUIRE_THROWS_AS(graph.at(1), std::out_of_range);
    REQUIRE(graph.at(2).state == TaskState::Ready);
}

TEST_CASE("TaskGraph erase unknown node", "[task_graph]") {
    TaskGraph graph;

    REQUIRE_NOTHROW(graph.erase(999));
}

TEST_CASE("TaskGraph repeated dependencies", "[task_graph]") {
    TaskGraph graph;

    graph.insert(make_task(1), {});

    std::array<task_id, 3> dependencies = {1, 1, 1};

    auto& node = graph.insert(make_task(2), dependencies);

    REQUIRE(node.state == TaskState::Pending);
    REQUIRE(node.remaining == 3);
    REQUIRE(graph.at(1).dependents.size() == 3);
}

TEST_CASE("TaskGraph long dependency chain", "[task_graph]") {
    TaskGraph graph;

    constexpr task_id count = 10000;

    graph.insert(make_task(1), {});

    for (task_id i = 2; i <= count; ++i) {
        std::array<task_id, 1> dependencies = {i - 1};

        graph.insert(make_task(i), dependencies);
    }

    REQUIRE(graph.at(1).state == TaskState::Ready);

    for (task_id i = 2; i <= count; ++i) {
        REQUIRE(graph.at(i).state == TaskState::Pending);
        REQUIRE(graph.at(i).remaining == 1);
    }

    for (task_id i = 1; i < count; ++i) {
        REQUIRE(graph.at(i).dependents.size() == 1);
        REQUIRE(graph.at(i).dependents[0] == i + 1);
    }

    REQUIRE(graph.at(count).dependents.empty());
}

TEST_CASE("TaskGraph large independent graph", "[task_graph]") {
    TaskGraph graph;

    constexpr task_id count = 10000;

    for (task_id i = 1; i <= count; ++i)
        graph.insert(make_task(i), {});

    for (task_id i = 1; i <= count; ++i) {
        REQUIRE(graph.at(i).task->id == i);
        REQUIRE(graph.at(i).state == TaskState::Ready);
    }
}