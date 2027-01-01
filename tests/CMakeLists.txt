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
add_subdirectory(detent_cli)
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

# Release 1's frozen surfaces (docs/DEPENDENCY_UPGRADES.md, "Upgrade and rollback"), against this
# build's four binaries linked into one directory: the CLI rule (with a fake PREV whose --help names a
# flag HEAD lacks, which it must refuse), the configuration corpus and its strictness, and the peer case.
if(TARGET detent-agent AND TARGET detent-reader AND TARGET detent-authority AND TARGET detent-relay)
  set(release_bin "${CMAKE_CURRENT_BINARY_DIR}/release-bin")
  set(release_prev "${CMAKE_CURRENT_BINARY_DIR}/release-prev")
  add_test(NAME test_release_bindir
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/link_bindir.sh "${release_bin}" "${release_prev}"
                   $<TARGET_FILE:detent-reader> $<TARGET_FILE:detent-agent> $<TARGET_FILE:detent-authority>
                   $<TARGET_FILE:detent-relay>)
  set_tests_properties(test_release_bindir PROPERTIES FIXTURES_SETUP release_bin)
  set(release_golden "${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1")
  add_test(NAME test_release_cli_flags
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/cli_flags.sh "${release_golden}/cli" "${release_bin}")
  add_test(NAME test_release_cli_flags_removed
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/cli_flags.sh "${release_prev}" "${release_bin}")
  set_tests_properties(test_release_cli_flags_removed PROPERTIES
    PASS_REGULAR_EXPRESSION "FAIL cli: detent-relay: HEAD's --help drops PREV's flags: --removed-flag")
  add_test(NAME test_release_config_corpus
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/config_corpus.sh "${release_bin}"
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/config)
  add_test(NAME test_release_config_strict
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/config_strict.sh "${release_bin}"
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/config)
  add_test(NAME test_release_operator
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/operator.sh "${release_bin}" "${release_golden}/operator")
  add_test(NAME test_release_peers
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/peers.sh "${release_bin}" "${release_bin}")
  set_tests_properties(test_release_cli_flags test_release_cli_flags_removed test_release_config_corpus
                       test_release_config_strict test_release_operator test_release_peers PROPERTIES FIXTURES_REQUIRED release_bin TIMEOUT 600
                       WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif()

# Release 1's committed fixtures under this build: the agent store, the SDK, the voter, relay and agent
# directories by value, and the transcript replayed against a fresh authority and relay (D3).
if(TARGET detent-agent AND TARGET detent-reader AND TARGET detent-authority AND TARGET detent-relay)
  add_test(NAME test_release_fixtures
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/check_fixtures.sh "${CMAKE_CURRENT_BINARY_DIR}/release-bin"
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1)
  set_tests_properties(test_release_fixtures PROPERTIES FIXTURES_REQUIRED release_bin TIMEOUT 600
                       WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
  # A flipped history-file byte in voter.tar or relay.tar fails check_fixtures.sh by name.
  add_test(NAME test_release_fixtures_mutated
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/fixtures_mutated.sh "${CMAKE_CURRENT_BINARY_DIR}/release-bin"
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1)
  set_tests_properties(test_release_fixtures_mutated PROPERTIES FIXTURES_REQUIRED release_bin TIMEOUT 900
                       WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif()
# compare_fixtures.py refuses what a strict client refuses; make_fixtures.sh's record guard by identity.
add_test(NAME test_release_comparators
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/comparators_check.sh
                 ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1)
add_test(NAME test_release_record_guard COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/record_guard.sh)
set_tests_properties(test_release_comparators test_release_record_guard PROPERTIES TIMEOUT 120
                     WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# A4's configuration dumper: each loader's parsed configuration and each operator input's effective value,
# for config_dump.sh.
if(TARGET detent_authority_service AND TARGET detent::relay_config AND TARGET detent::delivery_config)
  add_executable(release_config_dump release/compat/config_dump.cc
    ../src/detent_agent/config.cc ../src/detent_agent/reader_capacity.cc)
  target_include_directories(release_config_dump PRIVATE "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/detent_authority")
  target_link_libraries(release_config_dump PRIVATE detent_authority_service detent::relay_config
    detent::delivery_config detent_cli detent_cli_testing detent_logging detent::local_view)
  # D4: no object of the dumper resolves a user account (Host::live is the mains' only), and no
  # dump runs without RELEASE_DUMP_ROOT.
  add_test(NAME test_release_dumper_hermetic
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/config_selftest.sh dumper $<TARGET_FILE:release_config_dump>)
  set_tests_properties(test_release_dumper_hermetic PROPERTIES TIMEOUT 60)
  # Each image detent_cli's main starts (src/CMakeLists.txt's detent_cli_main, the tests' twins
  # included) carries the census of its table: the dumper's table of its role must equal it.
  get_property(release_mains GLOBAL PROPERTY DETENT_CLI_MAINS)
  set(release_census)
  foreach(main ${release_mains})
    string(REGEX MATCH "^(.+)=(.+)$" main ${main})
    list(APPEND release_census --image ${CMAKE_MATCH_2}=$<TARGET_FILE:${CMAKE_MATCH_1}>)
  endforeach()
  add_test(NAME test_release_config_effective
           COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/config_dump.sh $<TARGET_FILE:release_config_dump>
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/config
                   ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1/config-effective.txt ${release_census})
  FetchContent_GetProperties(detent_logger)
  FetchContent_GetProperties(term_color)
  set_tests_properties(test_release_config_effective PROPERTIES TIMEOUT 600
                       WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
                       ENVIRONMENT "LOGGER_SOURCES=${detent_logger_SOURCE_DIR}:${term_color_SOURCE_DIR}")
endif()

# The import list (docs/mechanisms/operator-input-freeze.md): every symbol a shipped image or the dumper
# leaves undefined is classified, and a door's symbol is referenced only by its owner objects. It
# relinks each image with a map from Ninja's link command; a sanitizer's runtime is no shipped image's.
string(TOUPPER "${CMAKE_BUILD_TYPE}" release_imports_config)
set(release_imports_flags "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${release_imports_config}} ${CMAKE_EXE_LINKER_FLAGS}")
# The shipped images are src/'s executables, whichever object gives each its main.
set(release_images)
get_property(release_targets DIRECTORY "${PROJECT_SOURCE_DIR}/src" PROPERTY BUILDSYSTEM_TARGETS)
foreach(image ${release_targets})
  get_target_property(image_type ${image} TYPE)
  if(image_type STREQUAL "EXECUTABLE")
    list(APPEND release_images --image ${image} $<TARGET_FILE:${image}>)
  endif()
endforeach()
if(TARGET release_config_dump)
  list(APPEND release_images --image release_config_dump $<TARGET_FILE:release_config_dump>)
endif()
if(Python3_FOUND AND CMAKE_GENERATOR MATCHES "Ninja" AND NOT release_imports_flags MATCHES "-fsanitize")
  add_test(NAME test_release_imports
           COMMAND ${Python3_EXECUTABLE} -I ${PROJECT_SOURCE_DIR}/tests/release/imports/imports.py check
                   --build ${CMAKE_BINARY_DIR} --source ${PROJECT_SOURCE_DIR}
                   --list ${PROJECT_SOURCE_DIR}/tests/release/imports/imports.txt
                   --out ${CMAKE_CURRENT_BINARY_DIR}/imports ${release_images})
  set_tests_properties(test_release_imports PROPERTIES TIMEOUT 600)
endif()
if(Python3_FOUND)
  add_test(NAME test_release_imports_names
           COMMAND ${Python3_EXECUTABLE} -I ${PROJECT_SOURCE_DIR}/tests/release/imports/test_path_pattern.py
                   ${PROJECT_SOURCE_DIR}/tests/release/imports/imports.py)
  set_tests_properties(test_release_imports_names PROPERTIES TIMEOUT 60)
endif()

# config_dump.py's own checks: a later corpus keeps release 1's table and corpus. With the dumper and the
# release binaries, the golden check and the launch cases from a symlinked start directory.
set(release_selftest_with)
if(TARGET release_config_dump AND TEST test_release_bindir)
  set(release_selftest_with $<TARGET_FILE:release_config_dump> ${release_bin})
endif()
add_test(NAME test_release_config_selftest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/config_selftest.sh
                 ${PROJECT_SOURCE_DIR}/tests/release/fixtures/config
                 ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1/config-effective.txt ${release_selftest_with})
set_tests_properties(test_release_config_selftest PROPERTIES TIMEOUT 600 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
if(release_selftest_with)
  set_tests_properties(test_release_config_selftest PROPERTIES FIXTURES_REQUIRED release_bin
                       ENVIRONMENT "LOGGER_SOURCES=${detent_logger_SOURCE_DIR}:${term_color_SOURCE_DIR}")
endif()

# The release harness's own verdicts: a setup failure is never a kill (verdict.sh, mutant.sh's rule),
# shown on each script mutant.sh scores when the release binaries and the dumper are built; and
# scratch_root under an exported CDPATH.
set(release_harness_with)
if(release_selftest_with)
  set(release_harness_with ${release_golden} ${PROJECT_SOURCE_DIR}/tests/release/fixtures/config ${release_selftest_with})
endif()
add_test(NAME test_release_harness_selftest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/harness_selftest.sh ${release_harness_with})
set_tests_properties(test_release_harness_selftest PROPERTIES TIMEOUT 900 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
if(release_selftest_with)
  set_tests_properties(test_release_harness_selftest PROPERTIES FIXTURES_REQUIRED release_bin
                       ENVIRONMENT "LOGGER_SOURCES=${detent_logger_SOURCE_DIR}:${term_color_SOURCE_DIR}")
endif()

# tests/ctest_mutant.sh's verdicts: a test that did not run is no kill.
add_test(NAME test_ctest_mutant COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release/compat/ctest_mutant_check.sh)
set_tests_properties(test_ctest_mutant PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77
                     WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# The peer profile's input bytes, against release 1's golden (review F1).
if(TARGET detent_authority_service)
  add_executable(test_peer_profile release/compat/test_peer_profile.cc)
  target_include_directories(test_peer_profile PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_authority")
  target_link_libraries(test_peer_profile PRIVATE detent_authority_service)
  add_test(NAME test_peer_profile COMMAND test_peer_profile
           ${PROJECT_SOURCE_DIR}/tests/release/fixtures/release-1/peer-profile.hex)
endif()
