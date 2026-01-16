cmake_minimum_required(VERSION 3.31)
project(logwatch)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

include_directories(src)

add_executable(logwatch
        src/kafka_libs.cpp
        src/kafka_libs.hpp
        src/record.cpp
        src/record.hpp
        src/watch_syslog.cpp
)

# Link against librdkafka
target_link_libraries(logwatch rdkafka)
