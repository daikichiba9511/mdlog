cmake_minimum_required(VERSION 3.25)
project(mdlog VERSION 0.1.0 LANGUAGES CXX)

# Option
option(MDLOG_BUILD_TESTS "Build tests" ON)

# C++23 & Warning
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED on)
set(CMAKE_CXX_EXTENSIONS off)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Header
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Library
include(FetchContent)
FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG v1.14.1
)
FetchContent_MakeAvailable(spdlog)


# Execution File
add_executable(mdlog
  src/main.cpp
  src/cmd_new.cpp
  src/cmd_carry.cpp
  src/cmd_stats.cpp
)

target_link_libraries(mdlog PRIVATE spdlog::spdlog)

# For macos/unix

# Dst of installation (to prefix/bin)
install(TARGETS mdlog RUNTIME DESTINATION bin)

# Definition of version
target_compile_definitions(mdlog PRIVATE
  MDLOG_VERSION_MAJOR=${PRJECT_VERSION_MAJOR}
  MDLOG_VERSION_MINOR=${PRJECT_VERSION_MINOR}
  MDLOG_VERSION_PATCH=${PRJECT_VERSION_PATCH}
)

# Test
if(MDLOG_BUILD_TESTS)
  enable_testing()
  add_executable(mdlog_smoke tests/smoke.cpp)
  add_test(NAME smoke COMMAND mdlog_smoke)
endif()

# include(CPack)
# set(CPACK_PACKAGE_NAME "mdlog")
# set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
# set(CPACK_GENERATOR "TGZ")
