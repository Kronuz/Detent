# These suites use assert(); keep checks active in Release builds too.
add_compile_options(-UNDEBUG)
include_directories("${PROJECT_SOURCE_DIR}/tests")

# Under ThreadSanitizer on Linux the runtime owns operator new, so a test that injects
# allocation failures (support/allocation_probe.hh) is not built there; the
# plain and ASan/UBSan jobs run it.
string(TOUPPER "${CMAKE_BUILD_TYPE}" detent_build_type)
if(NOT APPLE AND
   "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${detent_build_type}}" MATCHES "fsanitize=[a-z,]*thread")
  set(DETENT_TSAN ON)
else()
  set(DETENT_TSAN OFF)
endif()

add_subdirectory(detent)
add_subdirectory(detent_agent)
if(TARGET detent::owner_loop)
  add_subdirectory(detent_owner)
endif()

add_subdirectory(detent_authority)
add_subdirectory(detent_distribution)
if(DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  add_subdirectory(detent_delivery)
endif()
add_subdirectory(detent_local)
add_subdirectory(detent_relay)
add_subdirectory(detent_testing)
add_subdirectory(detent_reader)

add_subdirectory(detent_system)

# The opt-in development component installs and serves an application test (D149, legacy-h A19).
# The consumer compiles and links with this build's flags (a sanitizer build's libraries need its runtime).
if(TARGET detent_reader_shared AND TARGET detent_testing_shared)
  string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type)
  add_test(NAME test_installed_testing_component
           COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}"
                   "-DCXX_FLAGS=${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${build_type}}" "-DLINK_FLAGS=${CMAKE_EXE_LINKER_FLAGS}"
                   "-DSOURCE=${PROJECT_SOURCE_DIR}/tests/cmake_consumer/installed"
                   "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/installed-component" "-DGENERATOR=${CMAKE_GENERATOR}"
                   "-DCXX=${CMAKE_CXX_COMPILER}" "-DSYSROOT=${CMAKE_OSX_SYSROOT}" -P "${PROJECT_SOURCE_DIR}/tests/cmake_consumer/installed/check.cmake")
  set_tests_properties(test_installed_testing_component PROPERTIES TIMEOUT 300)
endif()

# No route, client, test or doc names a version-prefixed HTTP path or the session version.
find_package(Python3 3.12 COMPONENTS Interpreter QUIET)
if(Python3_FOUND AND EXISTS "${PROJECT_SOURCE_DIR}/.git")
  add_test(NAME test_unprefixed_api
           COMMAND ${Python3_EXECUTABLE} -I ${PROJECT_SOURCE_DIR}/tests/docs/check_unprefixed.py ${PROJECT_SOURCE_DIR})
endif()
