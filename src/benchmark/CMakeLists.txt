add_executable(tablut_benchmark tablut_benchmark.cpp)
target_link_libraries(tablut_benchmark  tablut
                                        adversarialSearch
)

target_compile_definitions(tablut_benchmark PRIVATE ENABLE_METRICS)