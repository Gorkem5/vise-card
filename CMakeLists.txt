cmake_minimum_required(VERSION 3.16)
project(vise-card VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(visecard STATIC
  src/pattern.cpp
  src/fly_format.cpp
  src/csv_format.cpp
  src/md_format.cpp
  src/json_format.cpp
  src/formats.cpp
  src/roundtrip.cpp
  src/shop.cpp
  src/cli.cpp
)
target_include_directories(visecard PUBLIC src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(visecard PRIVATE -Wall -Wextra)
endif()

add_executable(vise-card src/main.cpp)
target_link_libraries(vise-card PRIVATE visecard)

enable_testing()
add_executable(visecard_tests
  tests/test_main.cpp
  tests/test_fly.cpp
  tests/test_csv.cpp
  tests/test_md.cpp
  tests/test_json.cpp
  tests/test_cli.cpp
  tests/test_roundtrip.cpp
  tests/test_shop.cpp
)
target_link_libraries(visecard_tests PRIVATE visecard)
target_compile_definitions(visecard_tests PRIVATE
  EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_test(NAME visecard_tests COMMAND visecard_tests)

# smoke tests for the real binary
add_test(NAME cli_list COMMAND vise-card list
  ${CMAKE_CURRENT_SOURCE_DIR}/examples/trout.fly ${CMAKE_CURRENT_SOURCE_DIR}/examples/streamers.fly)
add_test(NAME cli_roundtrip COMMAND vise-card roundtrip
  ${CMAKE_CURRENT_SOURCE_DIR}/examples/trout.fly ${CMAKE_CURRENT_SOURCE_DIR}/examples/streamers.fly)
add_test(NAME cli_roundtrip_awkward COMMAND vise-card roundtrip
  ${CMAKE_CURRENT_SOURCE_DIR}/examples/awkward.fly)
add_test(NAME cli_shop COMMAND vise-card shop
  ${CMAKE_CURRENT_SOURCE_DIR}/examples/trout.fly ${CMAKE_CURRENT_SOURCE_DIR}/examples/streamers.fly)
add_test(NAME cli_convert_md COMMAND vise-card convert
  ${CMAKE_CURRENT_SOURCE_DIR}/examples/trout.fly --to md)
