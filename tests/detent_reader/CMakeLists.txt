# detent::ShortString on bindings/tests/short_string.json, the vectors Python and Rust also run.
add_executable(test_short_string test_short_string.cc)
target_include_directories(test_short_string PRIVATE "${PROJECT_SOURCE_DIR}/include" "${rapidjson_SOURCE_DIR}/include")
add_test(NAME test_short_string COMMAND test_short_string ${PROJECT_SOURCE_DIR}/bindings/tests/short_string.json)

if(TARGET detent::testing_store)
  add_executable(test_reader_core test_reader_core.cc)
  target_include_directories(test_reader_core PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(test_reader_core PRIVATE detent_reader_hooked detent::testing_store detent::local_publication)
  add_test(NAME test_reader_core COMMAND test_reader_core)

  add_executable(test_reader_files test_reader_files.cc)
  target_link_libraries(test_reader_files PRIVATE detent::reader detent::testing_store)
  add_test(NAME test_reader_files COMMAND test_reader_files)
  set_tests_properties(test_reader_files PROPERTIES TIMEOUT 90)

  # T3 and T6 (reader.md): switching, the injected parks and the fork cases. A suite runs 2 readers,
  # 300 generations and 30 s, one test's share of a light hold, with a 60 s no-progress window per phase;
  # the sanitizer legs keep reader.md's 16 readers, 1000 generations and 60 s. TIMEOUT alone bounds the run.
  string(TOUPPER "${CMAKE_BUILD_TYPE}" detent_reader_build_type)
  add_executable(test_reader_switch test_reader_switch.cc)
  target_include_directories(test_reader_switch PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(test_reader_switch PRIVATE detent_reader_hooked detent::testing_store detent::resources)
  add_test(NAME test_reader_switch COMMAND test_reader_switch)
  if("${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${detent_reader_build_type}}" MATCHES "fsanitize=")
    set_tests_properties(test_reader_switch PROPERTIES TIMEOUT 1500
                         ENVIRONMENT "DETENT_READER_SWITCH_READERS=16;DETENT_READER_SWITCH_PUBLISHES=1000;DETENT_READER_SWITCH_SECONDS=60")
  else()
    set_tests_properties(test_reader_switch PROPERTIES TIMEOUT 900)
  endif()

  # bindings/tests/scenarios.json, the table Python and Rust also run (client-local-source.md D4).
  add_executable(test_reader_scenarios test_reader_scenarios.cc)
  target_link_libraries(test_reader_scenarios PRIVATE detent::reader detent::testing_store)
  # With the `detent` binary, its `get` reads the same multi-namespace store by value (D148).
  if(TARGET detent-reader)
    add_dependencies(test_reader_scenarios detent-reader)
    add_test(NAME test_reader_scenarios COMMAND test_reader_scenarios ${PROJECT_SOURCE_DIR}/bindings/tests/scenarios.json
             $<TARGET_FILE:detent-reader>)
  else()
    add_test(NAME test_reader_scenarios COMMAND test_reader_scenarios ${PROJECT_SOURCE_DIR}/bindings/tests/scenarios.json)
  endif()
  set_tests_properties(test_reader_scenarios PROPERTIES TIMEOUT 60)

  # T5 (reader.md): `detent get` against the table recorded from the pre-S7 binary, on a 2,000-knob store.
  if(TARGET detent-reader)
    add_executable(test_get_identity test_get_identity.cc)
    target_link_libraries(test_get_identity PRIVATE detent::testing_store)
    target_include_directories(test_get_identity PRIVATE "${rapidjson_SOURCE_DIR}/include")
    add_dependencies(test_get_identity detent-reader)
    add_test(NAME test_get_identity COMMAND test_get_identity replay $<TARGET_FILE:detent-reader>
             ${CMAKE_CURRENT_SOURCE_DIR}/get_identity.json ${CMAKE_CURRENT_SOURCE_DIR}/get_identity.tsv)
    set_tests_properties(test_get_identity PROPERTIES TIMEOUT 600)
  endif()

  # T1's syscall and allocation checks, on the release library rather than the hooked one.
  add_executable(test_reader_syscalls test_reader_syscalls.cc)
  target_link_libraries(test_reader_syscalls PRIVATE detent::reader detent::testing_store)
  add_test(NAME test_reader_syscalls COMMAND test_reader_syscalls)

  # The mapping cap at store sizes too large for the suite (reader-core.md, Bounds); run as a job.
  add_executable(reader_capacity_probe reader_capacity_probe.cc)
  target_include_directories(reader_capacity_probe PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(reader_capacity_probe PRIVATE detent_reader_hooked detent::testing_store
                        detent::local_publication)

  # T5 at scale (reader.md): the core against ReadView::try_get on 1M keys of a 5M store; run as a job.
  add_executable(get_identity_5m get_identity_5m.cc)
  target_include_directories(get_identity_5m PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(get_identity_5m PRIVATE detent::reader detent::testing_store detent::local_publication)
endif()

if(TARGET detent::reader_shared)
  # Release 1's frozen C ABI, compiled as C against the shared library (docs/DEPENDENCY_UPGRADES.md).
  enable_language(C)
  add_executable(test_reader_abi test_reader_abi.c)
  target_include_directories(test_reader_abi PRIVATE "${detent_version_include}")
  target_link_libraries(test_reader_abi PRIVATE detent::reader_shared)
  # Linked by the C++ driver: a sanitized library needs the C++ sanitizer runtime (UBSan's vptr checks).
  set_target_properties(test_reader_abi PROPERTIES LINKER_LANGUAGE CXX)
  add_test(NAME test_reader_abi COMMAND test_reader_abi)
  # The install name it links by (D228), as the library and test_reader_abi record it.
  add_test(NAME test_reader_soname COMMAND ${CMAKE_COMMAND} -DSYSTEM=${CMAKE_SYSTEM_NAME}
    -P ${PROJECT_SOURCE_DIR}/tests/release/compat/reader_soname.cmake
    $<TARGET_FILE:detent_reader_shared> $<TARGET_FILE:test_reader_abi>)
  # The shared libraries export only their C ABI (docs/design/client-local-source.md D6).
  add_test(NAME test_reader_exports COMMAND ${CMAKE_COMMAND}
    -DLIBRARY=$<TARGET_FILE:detent_reader_shared> -DLIST=${PROJECT_SOURCE_DIR}/src/detent_reader/exports.list -P ${CMAKE_CURRENT_SOURCE_DIR}/check_exports.cmake)
  # The check compares sets: one exported function the list leaves out fails it.
  file(STRINGS "${PROJECT_SOURCE_DIR}/src/detent_reader/exports.list" reader_exports)
  list(REMOVE_ITEM reader_exports detent_close)
  string(JOIN "\n" reader_exports_short ${reader_exports})
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/exports-without-close.list" "${reader_exports_short}\n")
  add_test(NAME test_reader_exports_unlisted COMMAND ${CMAKE_COMMAND}
    -DLIBRARY=$<TARGET_FILE:detent_reader_shared> -DLIST=${CMAKE_CURRENT_BINARY_DIR}/exports-without-close.list -P ${CMAKE_CURRENT_SOURCE_DIR}/check_exports.cmake)
  set_tests_properties(test_reader_exports_unlisted PROPERTIES
    PASS_REGULAR_EXPRESSION "exports[ \n]+detent_close,[ \n]+which")
endif()
if(TARGET detent::testing)
  add_test(NAME test_testing_exports COMMAND ${CMAKE_COMMAND}
    -DLIBRARY=$<TARGET_FILE:detent_testing_shared> -DLIST=${PROJECT_SOURCE_DIR}/src/detent_testing/exports.list -P ${CMAKE_CURRENT_SOURCE_DIR}/check_exports.cmake)
endif()
