#include <TaskEngine/TaskEngine.hpp>

namespace QProj::TaskEngine {
    TaskEngine::TaskEngine(std::size_t count) : pool(scheduler, count) {
    }

    bool TaskEngine::cancel(task_id id) {
        return scheduler.cancel(id);
    }

    TaskState TaskEngine::state(task_id id) const {
        return scheduler.state(id);
    }

    void TaskEngine::wait_all() {
        scheduler.wait_all();
    }

    std::size_t TaskEngine::thread_count() const noexcept {
        return pool.size();
    }
}