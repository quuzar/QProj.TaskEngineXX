#include <TaskEngine/Scheduler.hpp>
#include <stdexcept>

namespace QProj::TaskEngine {
    task_id Scheduler::submit(std::shared_ptr<Task> task, std::span<const task_id> dependencies) {
        task_id id;

        {
            std::lock_guard lock(mutex);

            if (!accepting)
                throw std::logic_error("Scheduler is closed");

            if (next_id == 0)
                throw std::overflow_error("Task identifier overflow");

            id = next_id;
            task->id = id;

            auto& node = graph.insert(task, dependencies);

            if (node.state == TaskState::Cancelled) {
                task->cancellation();
                node.task.reset();
            }
            else {
                if (node.state == TaskState::Ready) {
                    try {
                        queue.push(id);
                    }
                    catch (...) {
                        graph.erase(id);
                        throw;
                    }
                }

                ++unfinished;
            }

            ++next_id;
        }

        condition.notify_all();

        return id;
    }

    std::shared_ptr<Task> Scheduler::acquire() {
        std::unique_lock lock(mutex);

        while (true) {
            condition.wait(lock, [this] {
                return !queue.empty() || (!accepting && unfinished == 0);
            });

            if (queue.empty())
                return nullptr;

            auto& node = graph.at(queue.pop());

            if (node.state != TaskState::Ready)
                continue;

            node.state = TaskState::Running;

            return node.task;
        }
    }

    void Scheduler::finish(task_id id, TaskState state, std::vector<std::shared_ptr<Task>>& retired) {
        auto& root = graph.at(id);

        retired.push_back(root.task);

        if (state == TaskState::Cancelled)
            root.task->cancellation();

        root.state = state;
        root.task.reset();

        --unfinished;

        for (std::size_t i = 0; i < retired.size(); ++i) {
            auto& node = graph.at(retired[i]->id);

            for (auto dependent : node.dependents) {
                auto& child = graph.at(dependent);

                if (child.state != TaskState::Pending)
                    continue;

                if (node.state == TaskState::Completed) {
                    if (--child.remaining == 0) {
                        queue.push(dependent);
                        child.state = TaskState::Ready;
                    }
                }
                else {
                    retired.push_back(child.task);

                    child.task->cancellation();
                    child.state = TaskState::Cancelled;
                    child.task.reset();

                    --unfinished;
                }
            }

            node.dependents.clear();
        }
    }

    void Scheduler::complete(task_id id, TaskState state) {
        std::vector<std::shared_ptr<Task>> retired;

        {
            std::lock_guard lock(mutex);

            if (graph.at(id).state != TaskState::Running)
                throw std::logic_error("Task is not running");

            if (state != TaskState::Completed && state != TaskState::Failed)
                throw std::logic_error("Invalid completion state");

            finish(id, state, retired);
        }

        condition.notify_all();
    }

    bool Scheduler::cancel(task_id id) {
        std::vector<std::shared_ptr<Task>> retired;

        {
            std::lock_guard lock(mutex);

            auto state = graph.at(id).state;

            if (state != TaskState::Pending && state != TaskState::Ready)
                return false;

            finish(id, TaskState::Cancelled, retired);
        }

        condition.notify_all();

        return true;
    }

    TaskState Scheduler::state(task_id id) const {
        std::lock_guard lock(mutex);

        return graph.at(id).state;
    }

    void Scheduler::wait_all() {
        std::unique_lock lock(mutex);

        condition.wait(lock, [this] {
            return unfinished == 0;
        });
    }

    void Scheduler::close() {
        {
            std::lock_guard lock(mutex);

            accepting = false;
        }

        condition.notify_all();
    }
}