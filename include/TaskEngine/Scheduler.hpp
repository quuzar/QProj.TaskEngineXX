#pragma once
#include <condition_variable>
#include <mutex>

#include <TaskEngine/TaskGraph.hpp>
#include <TaskEngine/TaskQueue.hpp>

namespace QProj::TaskEngine {
    class Scheduler {
        mutable std::mutex mutex;
        std::condition_variable condition;

        TaskQueue queue;
        TaskGraph graph;

        task_id next_id = 1;
        std::size_t unfinished = 0;

        bool accepting = true;

        void finish(task_id id, TaskState state, std::vector<std::shared_ptr<Task>>& retired);

    public:
        task_id submit(std::shared_ptr<Task> task, std::span<const task_id> dependencies);

        std::shared_ptr<Task> acquire();

        void complete(task_id id, TaskState state);
        bool cancel(task_id id);

        TaskState state(task_id id) const;

        void wait_all();
        void close();
    };
}