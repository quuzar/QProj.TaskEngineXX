#pragma once
#include <cstddef>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

#include <TaskEngine/Task.hpp>

namespace QProj::TaskEngine {
    class TaskGraph {
    public:
        struct Node {
            std::shared_ptr<Task> task;

            TaskState state = TaskState::Pending;
            std::size_t remaining = 0;

            std::vector<task_id> dependents;
        };

    private:
        std::unordered_map<task_id, Node> nodes;

    public:
        Node& insert(const std::shared_ptr<Task>& task, std::span<const task_id> dependencies);

        Node& at(task_id id);
        const Node& at(task_id id) const;

        void erase(task_id id);
    };
}