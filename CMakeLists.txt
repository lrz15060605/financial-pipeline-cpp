cmake_minimum_required(VERSION 3.16)
project(FinancialPipelineDemo LANGUAGES CXX)

# Require C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimize by default
if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(financial_pipeline
  src/main.cpp
  src/thread_pool.hpp
  src/blocking_queue.hpp
  src/buffer_pool.hpp
  src/timer.hpp
)

# Reasonable compile flags for GCC/Clang/MSVC
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(financial_pipeline PRIVATE -O3 -march=native -Wall -Wextra -Wpedantic)
elseif (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
  target_compile_options(financial_pipeline PRIVATE /O2 /W4)
endif()
