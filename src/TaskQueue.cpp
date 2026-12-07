#include <TaskEngine/TaskQueue.hpp>
#include <stdexcept>

namespace QProj::TaskEngine {
    void TaskQueue::push(task_id id) {
        queue.push_back(id);
    }

    task_id TaskQueue::pop() {
        if (queue.empty())
            throw std::logic_error("Task queue is empty");

        auto id = queue.front();
        queue.pop_front();

        return id;
    }

    bool TaskQueue::empty() const noexcept {
        return queue.empty();
    }

    std::size_t TaskQueue::size() const noexcept {
        return queue.size();
    }
}