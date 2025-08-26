cmake_minimum_required(VERSION 3.16)
project(JobScheduler VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set build type if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# Find required packages
find_package(Threads REQUIRED)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/Job.cpp
    src/JobScheduler.cpp
)

# Create library target
add_library(job_scheduler ${SOURCES})

# Link libraries
target_link_libraries(job_scheduler Threads::Threads)

# Set properties for the library
set_target_properties(job_scheduler PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    PUBLIC_HEADER include/Job.h include/JobScheduler.h
)

# Create example executable
add_executable(job_scheduler_example examples/main.cpp)
target_link_libraries(job_scheduler_example job_scheduler)

# Create test executable (if tests exist)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    enable_testing()
    add_executable(job_scheduler_tests tests/test_main.cpp)
    target_link_libraries(job_scheduler_tests job_scheduler)
    add_test(NAME JobSchedulerTests COMMAND job_scheduler_tests)
endif()

# Installation
install(TARGETS job_scheduler
    EXPORT JobSchedulerTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include
)

install(DIRECTORY include/ DESTINATION include)

# Export targets
install(EXPORT JobSchedulerTargets
    FILE JobSchedulerTargets.cmake
    NAMESPACE JobScheduler::
    DESTINATION lib/cmake/JobScheduler
)

# Create config file
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    JobSchedulerConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/JobSchedulerConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/JobSchedulerConfig.cmake"
    INSTALL_DESTINATION lib/cmake/JobScheduler
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/JobSchedulerConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/JobSchedulerConfigVersion.cmake"
    DESTINATION lib/cmake/JobScheduler
)

# Print configuration info
message(STATUS "JobScheduler Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Threading library: ${CMAKE_THREAD_LIBS_INIT}")
