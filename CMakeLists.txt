cmake_minimum_required(VERSION 3.16)
project(json_platform_loader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Add local cmake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# Find required packages
find_package(SimGrid REQUIRED)
find_package(FSMod REQUIRED)
find_package(nlohmann_json REQUIRED)

# Main shared library: JSON-based platform loader
add_library(platform SHARED json_platform_loader.cpp)

target_include_directories(platform PRIVATE
    ${SimGrid_INCLUDE_DIR}
    ${FSMOD_INCLUDE_DIR}
)

target_link_libraries(platform PRIVATE
  SimGrid::SimGrid
  FSMOD::FSMOD
  nlohmann_json::nlohmann_json
  ${CMAKE_DL_LIBS}
)

# Platform summary utility (standalone, takes platform file as argument)
add_executable(platform_summary platform_summary.cpp)

target_link_libraries(platform_summary PRIVATE
  SimGrid::SimGrid
  FSMOD::FSMOD
)
target_include_directories(platform_summary PRIVATE
    ${SimGrid_INCLUDE_DIR}
    ${FSMOD_INCLUDE_DIR}
)

# Tests
enable_testing()

add_executable(test_cluster25
  tests/compare_cluster25.cpp
  tests/platform_cluster25.cpp
)
target_include_directories(test_cluster25 PRIVATE
    ${SimGrid_INCLUDE_DIR}
    ${FSMOD_INCLUDE_DIR}
)

target_link_libraries(test_cluster25 PRIVATE
  platform
  SimGrid::SimGrid
  FSMOD::FSMOD
)

# Set the config path for the test
add_test(NAME cluster25_comparison COMMAND test_cluster25)
set_tests_properties(cluster25_comparison PROPERTIES
  ENVIRONMENT "PLATFORM_CONFIG=${CMAKE_CURRENT_SOURCE_DIR}/tests/platform_cluster25.json"
)

# Host memory, cluster properties, gateway zones, and errors on invalid configurations
add_executable(test_loader tests/loader_test.cpp)
target_include_directories(test_loader PRIVATE ${SimGrid_INCLUDE_DIR})
target_link_libraries(test_loader PRIVATE platform SimGrid::SimGrid)

foreach(check metadata gateway)
  add_test(NAME ${check}_valid COMMAND test_loader ${check})
  set_tests_properties(${check}_valid PROPERTIES
    ENVIRONMENT "PLATFORM_CONFIG=${CMAKE_CURRENT_SOURCE_DIR}/tests/${check}/valid.json")
endforeach()

foreach(case_and_message
    "metadata/unknown_link|Unknown link: 'big-pfz'"
    "metadata/bad_memory|big.node.memory_gb must be a positive integer"
    "metadata/bad_property|big.properties.site must be a string"
    "gateway/missing_route|Zone 'B_pfs' of facility 'B' has no route to gateway zone 'B_gw'"
    "gateway/duplicate_zone|Gateway zone name 'A_compute' is already used")
  string(REPLACE "|" ";" parts "${case_and_message}")
  list(GET parts 0 case)
  list(GET parts 1 message)
  string(REPLACE "/" "_" test_name "${case}")
  add_test(NAME ${test_name} COMMAND test_loader error "${message}")
  set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "PLATFORM_CONFIG=${CMAKE_CURRENT_SOURCE_DIR}/tests/${case}.json")
endforeach()

# Install rules
install(TARGETS platform LIBRARY DESTINATION lib)
install(FILES platform_config.json DESTINATION lib)
install(TARGETS platform_summary RUNTIME DESTINATION bin)

# Copy config files to build directory for convenience
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/platform_config.json
               ${CMAKE_CURRENT_BINARY_DIR}/platform_config.json COPYONLY)
