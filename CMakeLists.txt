cmake_minimum_required(VERSION 3.14)
project(kvadraOSDesktopTeam2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

set(BACKEND_SOURCES
        backend/src/main.cpp
        backend/src/service/MetricsCollector.cpp
        backend/src/service/ProcfsReader.cpp
        backend/include/service/metrics_json.h
        backend/include/net/Server.cpp
        backend/include/net/Server.h
        backend/src/service/metrics_json.cpp
)

add_executable(${PROJECT_NAME} ${BACKEND_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
        backend/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json)