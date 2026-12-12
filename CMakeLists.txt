cmake_minimum_required(VERSION 3.18)
project(MyTenFileApp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(
    monitor src/main.cpp
    src/app.cpp
    src/monitor.cpp
    src/monitormanager.cpp
    src/check.cpp
    src/scheduler.cpp
    src/store.cpp
    src/alerts.cpp
    src/user.cpp
    src/usermanager.cpp
)

target_include_directories(monitor PRIVATE include)

find_package(httplib REQUIRED)
find_package(nlohmann_json REQUIRED)
target_link_libraries(monitor PRIVATE httplib::httplib nlohmann_json::nlohmann_json)
