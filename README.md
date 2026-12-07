# TaskEngineXX

A C++23 multithreaded task execution and dependency scheduling library.

Part of the QProj library collection.

## Features

- Fixed-size worker thread pool.
- FIFO task scheduling.
- Arbitrary callable execution with typed results.
- Task dependencies (DAG).
- Pending and ready task cancellation.
- Automatic cancellation of dependent tasks.
- Exception propagation.
- Move-only callable and argument support.
- Thread-safe task submission.
- Automatic completion of remaining tasks on destruction.

## Usage

```cpp
#include <iostream>
#include <TaskEngine/TaskEngine.hpp>

using namespace QProj::TaskEngine;

int main() {
    TaskEngine engine(4);

    auto a = engine.submit([] {
        return 100;
    });

    auto b = engine.submit([] {
        return 200;
    });

    auto c = engine.submit_after({a.id(), b.id()}, [a, b] {
        return a.get() + b.get();
    });

    std::cout << c.get();

    engine.wait_all();
}
```

## Components

| Component | Description |
|---|---|
| Task | Callable storage |
| TaskHandle | Result access and task identification |
| TaskQueue | FIFO task queue |
| TaskGraph | Task dependency graph |
| Scheduler | Task scheduling and state management |
| ThreadPool | Worker thread management |
| TaskEngine | Public execution interface |

## Requirements

- C++23
- CMake 3.25+
- Catch2 v3 (tests and benchmarks)

The core library has no external dependencies.

## Build

```bash
cmake -S . -B _build/release -DCMAKE_BUILD_TYPE=Release
cmake --build _build/release
```

## CMake options

| Option | Default |
|---|---|
| TASKENGINE_BUILD_TESTS | ON |
| TASKENGINE_BUILD_BENCHMARKS | OFF |

## Testing and benchmarks

The project includes unit tests and 128 benchmark configurations covering:

- Task queue operations.
- Dependency scheduling and cancellation.
- Parallel task execution.
- Concurrent task submission.
- Sequential and parallel computation.

## Limitations

- Centralized scheduler synchronization.
- Fixed worker count.
- Running tasks cannot be cancelled.
- Completed task metadata is retained until engine destruction.
- Dependencies must reference previously submitted tasks within the same engine.

## Status

Version 0.1.0 — initial functional release.