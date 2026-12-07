#include <TaskEngine/TaskGraph.hpp>
#include <stdexcept>

namespace QProj::TaskEngine {
    TaskGraph::Node& TaskGraph::insert(const std::shared_ptr<Task>& task, std::span<const task_id> dependencies) {
        bool cancelled = false;

        for (auto id : dependencies) {
            auto state = nodes.at(id).state;

            if (state == TaskState::Failed || state == TaskState::Cancelled)
                cancelled = true;
        }

        auto [iterator, inserted] = nodes.try_emplace(task->id);

        if (!inserted)
            throw std::logic_error("Task already exists");

        auto& node = iterator->second;

        node.task = task;

        if (cancelled) {
            node.state = TaskState::Cancelled;
            return node;
        }

        std::size_t processed = 0;

        try {
            for (auto id : dependencies) {
                auto& dependency = nodes.at(id);

                if (dependency.state != TaskState::Completed) {
                    dependency.dependents.push_back(task->id);
                    ++node.remaining;
                }

                ++processed;
            }
        }
        catch (...) {
            for (std::size_t i = 0; i < processed; ++i) {
                auto& dependency = nodes.at(dependencies[i]);

                if (dependency.state != TaskState::Completed)
                    dependency.dependents.pop_back();
            }

            nodes.erase(iterator);

            throw;
        }

        if (node.remaining == 0)
            node.state = TaskState::Ready;

        return node;
    }

    TaskGraph::Node& TaskGraph::at(task_id id) {
        return nodes.at(id);
    }

    const TaskGraph::Node& TaskGraph::at(task_id id) const {
        return nodes.at(id);
    }

    void TaskGraph::erase(task_id id) {
        nodes.erase(id);
    }
}