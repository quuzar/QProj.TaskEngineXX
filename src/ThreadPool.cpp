#include <TaskEngine/ThreadPool.hpp>

namespace QProj::TaskEngine {
    ThreadPool::ThreadPool(Scheduler& scheduler, std::size_t count) {
        this->scheduler = &scheduler;

        if (count == 0)
            count = std::thread::hardware_concurrency();

        if (count == 0)
            count = 1;

        threads.reserve(count);

        try {
            for (std::size_t i = 0; i < count; ++i) {
                threads.emplace_back([this] {
                    while (auto task = this->scheduler->acquire()) {
                        auto state = task->function();

                        this->scheduler->complete(task->id, state);
                    }
                });
            }
        }
        catch (...) {
            scheduler.close();
            throw;
        }
    }

    ThreadPool::~ThreadPool() {
        scheduler->close();
    }

    std::size_t ThreadPool::size() const noexcept {
        return threads.size();
    }
}