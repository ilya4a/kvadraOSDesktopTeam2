cmake_minimum_required(VERSION 4.1)
project(kvadraOSDesktopTeam2)

set(CMAKE_CXX_STANDARD 20)

add_executable(kvadraOSDesktopTeam2 backend/src/main.cpp
        backend/include/metrics.h
        backend/src/ProcfsReader.cpp
        backend/include/ProcfsReader.h
        backend/src/MetricsCollector.cpp
        backend/include/MetricsCollector.h
        backend/include/IMetricsCollector.h
        backend/include/IMetricsCollector.h)
