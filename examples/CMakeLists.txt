cmake_minimum_required(VERSION 3.16)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/3rdparty/mq_signal/examples)

# Example: signal_demo
add_executable(signal_demo signal_demo.cc)
target_link_libraries(signal_demo
    PRIVATE
        mq_signal
)

target_compile_features(signal_demo PRIVATE cxx_std_23)

