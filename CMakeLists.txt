cmake_minimum_required(VERSION 3.16)

set(BUILD_EXAMPLES ON)

# Find required dependencies
find_package(unofficial-mosquitto CONFIG REQUIRED)
find_package(nlohmann_json REQUIRED)

# mq_signal library
add_library(mq_signal STATIC
    src/signal.cc
    src/signal_event_loop.cc
    src/topics.cc
    src/mosquitto_manager.cc
)

target_include_directories(mq_signal
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(mq_signal
    PUBLIC
        Threads::Threads
        unofficial::mosquitto::mosquitto
        nlohmann_json::nlohmann_json
)

target_compile_features(mq_signal PUBLIC cxx_std_23)

# Add examples subdirectory if BUILD_EXAMPLES is enabled
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

