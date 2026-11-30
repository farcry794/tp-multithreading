cmake_minimum_required(VERSION 3.16)
project(tp_multithreading LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Compilation statique des dependances pour eviter les DLL manquantes sous Windows/MinGW
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

# HTTP local uniquement : desactiver SSL simplifie la compilation sous MinGW et Linux
set(CPR_ENABLE_SSL OFF CACHE BOOL "" FORCE)
set(CPR_USE_SYSTEM_CURL OFF CACHE BOOL "" FORCE)
set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
set(EIGEN_BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  cpr
  GIT_REPOSITORY https://github.com/libcpr/cpr.git
  GIT_TAG 1.11.2
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.12.0
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  eigen
  GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
  GIT_TAG 3.4.0
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(cpr json eigen)

find_package(OpenMP)

# Client C++ principal (Minion)
add_executable(low_level
  low_level.cpp
  cpp/task.cpp
  cpp/minion.cpp
)
target_link_libraries(low_level PRIVATE
  cpr::cpr
  nlohmann_json::nlohmann_json
  Eigen3::Eigen
)

# Petit programme de benchmark Eigen (solveurs + multithreading)
add_executable(benchmark
  benchmark.cpp
  cpp/task.cpp
)
target_link_libraries(benchmark PRIVATE
  nlohmann_json::nlohmann_json
  Eigen3::Eigen
)

if(OpenMP_CXX_FOUND)
  target_link_libraries(low_level PRIVATE OpenMP::OpenMP_CXX)
  target_link_libraries(benchmark PRIVATE OpenMP::OpenMP_CXX)
endif()
