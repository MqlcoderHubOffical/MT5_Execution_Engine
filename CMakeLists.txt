cmake_minimum_required(VERSION 3.10)
project(mt5_execution_engine_demo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(mt5_execution_engine_demo
    src/main.cpp
    src/TradeEngine.cpp
    src/RiskManager.cpp
    src/Logger.cpp
    src/Config.cpp
    src/Json.cpp
)

target_include_directories(mt5_execution_engine_demo PRIVATE include)

# Run from the project root so config.json / logs.txt resolve correctly.
set_target_properties(mt5_execution_engine_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
