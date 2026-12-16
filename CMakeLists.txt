cmake_minimum_required(VERSION 3.24)
# The release: the one source of every binary's --version and detent_version() (cmake/Version.cmake).
project(detent VERSION 1.0.0 LANGUAGES CXX)
include(cmake/Version.cmake)

# Static dependencies are linked into the shared reader and test-writer libraries.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Default to Release, not CMake's usual empty (unoptimized, unstripped)
# build type: an empty CMAKE_BUILD_TYPE emits ~5x larger binaries on this
# codebase (measured: detent-agent 1.15MB -> 242KB Release+stripped) purely
# from missing -O2/dead-code elimination/symbol stripping, independent of
# any real dependency weight. Still overridable with -DCMAKE_BUILD_TYPE=...
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Builds without NDEBUG count task frames, so the teardown tests and the hosts' own checks can assert
# that none stays alive (docs/design/http-coroutines.md T13). Set before any dependency is added:
# every translation unit of a program must agree (task.hh, ODR).
add_compile_definitions($<$<NOT:$<CONFIG:Release,RelWithDebInfo,MinSizeRel>>:TASK_COUNT_FRAMES=1>)

# A C++20 language mode does not establish standard-library thread support.
# libc++ 19 gates jthread behind an explicit experimental-library opt-in.
include(CheckCXXSourceCompiles)
include(CMakePushCheckState)
find_package(Threads REQUIRED)
cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_LIBRARIES Threads::Threads)
unset(DETENT_HAS_JTHREAD CACHE) # Recheck when explicit library flags change.
check_cxx_source_compiles("#include <thread>
#include <stop_token>
int main() {
  std::jthread worker([](std::stop_token stop) { (void)stop.stop_requested(); });
  worker.request_stop();
}" DETENT_HAS_JTHREAD)
cmake_pop_check_state()
if(NOT DETENT_HAS_JTHREAD)
  message(FATAL_ERROR "Detent requires C++20 std::jthread and stop tokens. Use a standard library with these features (libc++ 20+ or a supported libstdc++). For libc++ 19, explicitly configure -DCMAKE_CXX_FLAGS=-fexperimental-library; this opts into that library's experimental API/ABI.")
endif()

option(DETENT_BUILD_TESTS "Build detent test suite" ON)
option(DETENT_BUILD_EXAMPLES "Build detent examples" ON)
option(DETENT_BUILD_RELAY "Build the optional durable relay daemon" OFF)
option(DETENT_BUILD_MANAGED_AGENT "Build managed binary authority delivery support" ON)
option(DETENT_BUILD_AUTHORITY "Build detent-authority, the durable authority daemon (pulls Asio, the Kronuz http/reactor stack and consensus)" ON)
option(DETENT_BUILD_BENCHMARKS "Build the standalone benchmarks/ executables" ON)
option(DETENT_BUILD_PYTHON "Build the Python binding (a C extension over libdetent_reader; requires Python3 dev headers)" OFF)
option(DETENT_BUILD_RUST "Build the Rust binding (over libdetent_reader; requires cargo/rustc)" OFF)
option(DETENT_INSTALL_TESTING "Build the shared libdetent_reader and libdetent_testing (tests and bindings also build them); `cmake --install --component development` installs them (D149)" OFF)
# Counts first-read and lookup work (include/detent_local/read_counters.hh); off, it compiles to nothing.
option(DETENT_READ_COUNTERS "Count directory trust, record opens, table bytes, segment opens, pages verified and bytes hashed" OFF)
if(DETENT_READ_COUNTERS)
  add_compile_definitions(DETENT_READ_COUNTERS=1)
endif()

# Must precede any add_subdirectory() that calls add_test() (src/,
# tests/): CMake only wires a subdirectory's CTestTestfile.cmake into the
# root aggregate for subdirectories added AFTER enable_testing() runs.
if(DETENT_BUILD_TESTS)
  enable_testing()
endif()

########################################################################
# Dependencies (Kronuz cpp-libraries leaf libraries, + RapidJSON)
########################################################################
# Declare tested revisions before any dependency populates its own graph.
include(FetchContent)
include(cmake/DependencyPins.cmake)

# RapidJSON supplies headers only; keep its legacy build disabled.
# Compression is shared by all HTTP consumers.
FetchContent_MakeAvailable(
  allocators
  rapidjson
  char_classify
  strict_stox
  endian
  flat_map
  persistent_map
  sha256
  atomic_shared_ptr
  random_lib
  compressors
  varint)

########################################################################
# detent core library
########################################################################
# Populate only the libraries required by this build profile.
# task's process.hh runs every binary's daemon step (detent_cli); its Asio binding serves only the daemons.
if(DETENT_BUILD_AUTHORITY OR DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  set(TASK_ASIO ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(reactor)
else()
  set(TASK_ASIO OFF CACHE BOOL "" FORCE)
endif()
FetchContent_MakeAvailable(task)
# http's server (http::http) serves the authority and the relay; its client (http::client_tls) every
# delivery and probe caller. A build without either daemon fetches neither the router nor its codecs.
if(DETENT_BUILD_AUTHORITY OR DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  if(DETENT_BUILD_AUTHORITY OR DETENT_BUILD_RELAY)
    set(HTTP_BUILD_SERVER ON CACHE BOOL "" FORCE)
  else()
    set(HTTP_BUILD_SERVER OFF CACHE BOOL "" FORCE)
  endif()
  set(HTTP_BUILD_CLIENT ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(http_lib)
endif()
# completion loads first, with its asio driver: journal, which consensus loads, sets COMPLETION_ASIO OFF.
set(COMPLETION_ASIO ON CACHE BOOL "" FORCE)
if(DETENT_BUILD_AUTHORITY)
  set(CONSENSUS_TRANSPORT ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(completion consensus)
elseif(DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  FetchContent_MakeAvailable(completion)
endif()
# faultlab's faultfs: the crash model the power-cut and in-memory cluster tests run on (it needs completion).
# Every target that links it counts inodes against a full recount.
if(DETENT_BUILD_TESTS AND TARGET completion::completion)
  FetchContent_MakeAvailable(faultlab)
  target_compile_definitions(faultlab INTERFACE FAULTLAB_CHECK_COUNTS=1)
endif()

FetchContent_MakeAvailable(detent_logger)

# Limits a shared library to exactly the C functions LIST names, one per line: a version script for
# GNU ld and lld, an exported-symbols list for Apple ld, written from LIST at configure time only when its
# content changes; a changed list relinks the library.
function(detent_export_only target list)
  file(STRINGS "${list}" names)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${list}")
  if(APPLE)
    list(TRANSFORM names PREPEND "_")
    string(JOIN "\n" text ${names})
    set(file "${CMAKE_CURRENT_BINARY_DIR}/${target}.exports")
    file(CONFIGURE OUTPUT "${file}" CONTENT "${text}\n" @ONLY)
    target_link_options(${target} PRIVATE "LINKER:-exported_symbols_list,${file}")
  else()
    string(JOIN "; " text ${names})
    set(file "${CMAKE_CURRENT_BINARY_DIR}/${target}.map")
    file(CONFIGURE OUTPUT "${file}" CONTENT "{ global: ${text}; local: *; };\n" @ONLY)
    target_link_options(${target} PRIVATE "LINKER:--version-script=${file}")
  endif()
  set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${file}")
endfunction()

include(GNUInstallDirs)
add_subdirectory(src)

if(DETENT_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(DETENT_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

if(DETENT_BUILD_TESTS)
  add_subdirectory(tests)
endif()

if(DETENT_BUILD_PYTHON OR DETENT_BUILD_RUST)
  add_subdirectory(bindings)
endif()

# Nothing fetched installs into Detent's prefix: each dependency's directory leaves `all` and its install
# rules are ignored (its targets still build where Detent links them). Install rules are generated after
# this file ends, so this holds for a dependency any CMakeLists.txt or library made available.
function(detent_install_no_dependency)
  file(READ "${PROJECT_SOURCE_DIR}/cmake/dependencies.json" manifest)
  string(JSON count LENGTH "${manifest}")
  math(EXPR last "${count} - 1")
  foreach(index RANGE ${last})
    string(JSON name GET "${manifest}" ${index} name)
    string(JSON subdir GET "${manifest}" ${index} source_subdir)
    FetchContent_GetProperties(${name})
    set(directory "${${name}_SOURCE_DIR}")
    if(NOT subdir STREQUAL ".")
      string(APPEND directory "/${subdir}")
    endif()
    if(${name}_POPULATED AND EXISTS "${directory}/CMakeLists.txt")
      set_property(DIRECTORY "${directory}" PROPERTY EXCLUDE_FROM_ALL ON)
    endif()
  endforeach()
endfunction()
detent_install_no_dependency()
