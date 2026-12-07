add_executable(TaskEngineTests
        initialization.cpp
        task_tests.cpp
        task_handle_tests.cpp
        task_queue_tests.cpp
        task_graph_tests.cpp
        thread_pool_tests.cpp
        scheduler_tests.cpp
        task_engine_tests.cpp
)

target_link_libraries(TaskEngineTests PRIVATE
        TaskEngineXX
        Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(TaskEngineTests)