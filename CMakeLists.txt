cmake_minimum_required(VERSION 3.16)
project(cardiac-sensor-visualization LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(CardiacVisualizer
    src/main.cpp
    src/ui/MainWindow.cpp
    src/sensor/SensorWorker.cpp
    src/processing/Processor.cpp
)

target_include_directories(CardiacVisualizer
    PRIVATE src
)

target_link_libraries(CardiacVisualizer
    PRIVATE
        Qt6::Core
        Qt6::Widgets
)

