add_executable(TaskEngineBenchmarks
        task_queue_benchmarks.cpp
        thread_pool_benchmarks.cpp
        scheduler_benchmarks.cpp
        task_engine_benchmarks.cpp
)

target_link_libraries(TaskEngineBenchmarks PRIVATE
        TaskEngineXX
        Catch2::Catch2WithMain
)