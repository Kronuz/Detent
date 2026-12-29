add_test(NAME test_agent_cli COMMAND ${CMAKE_COMMAND}
  -DAGENT=$<TARGET_FILE:detent-agent> -DREADER=$<TARGET_FILE:detent-reader> -P ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_cli.cmake)
set_tests_properties(test_agent_cli PROPERTIES TIMEOUT 60)
if(DETENT_BUILD_MANAGED_AGENT)
  add_test(NAME test_agent_secrets_mode COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_secrets_mode.sh $<TARGET_FILE:detent-agent>)
  set_tests_properties(test_agent_secrets_mode PROPERTIES TIMEOUT 60)
  # Test-only twin of detent-agent that holds at a named store phase (DETENT_AGENT_HOLD_AT); never
  # installed. The test's name is the twin's, so tests/ctest_mutant.sh builds what it runs.
  set(agent_sources main.cc config.cc reader_capacity.cc managed_host.cc)
  list(TRANSFORM agent_sources PREPEND ${PROJECT_SOURCE_DIR}/src/detent_agent/)
  add_executable(test_agent_default_source ${agent_sources})
  detent_cli_main(test_agent_default_source agent)
  target_compile_definitions(test_agent_default_source PRIVATE DETENT_WITH_MANAGED_AGENT=1 DETENT_AGENT_HOLD_HOOK=1)
  target_link_libraries(test_agent_default_source PRIVATE detent_cli detent_cli_host detent_logging
    detent::delivery_config logger::logger)
  add_dependencies(test_agent_default_source detent-agent detent-reader)
  add_test(NAME test_agent_default_source COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_default_source.sh
    $<TARGET_FILE:detent-reader> $<TARGET_FILE:detent-agent> $<TARGET_FILE:test_agent_default_source>
    ${PROJECT_BINARY_DIR}/tests/detent_delivery/tls-fixture/ca.pem)
  set_tests_properties(test_agent_default_source PROPERTIES FIXTURES_REQUIRED delivery_tls TIMEOUT 300)
endif()

# detent set (design C4): test_set is detent-agent's test-only twin, run as `test_set set ...`, that
# stops or holds at a named phase (DETENT_SET_STOP_AT, DETENT_SET_HOLD_AT); never installed. The test's
# name is the twin's, so tests/ctest_mutant.sh builds what it runs.
find_package(Python3 3.12 COMPONENTS Interpreter QUIET)
if(TARGET http::client_tls AND TARGET detent-authority)
  find_package(OpenSSL 3.0 REQUIRED)
  set(set_sources main.cc config.cc reader_capacity.cc producer.cc)
  list(TRANSFORM set_sources PREPEND ${PROJECT_SOURCE_DIR}/src/detent_agent/)
  add_executable(test_set ${set_sources})
  detent_cli_main(test_set agent)
  target_compile_definitions(test_set PRIVATE DETENT_WITH_PRODUCER=1 DETENT_SET_HOOK=1)
  target_link_libraries(test_set PRIVATE detent_cli detent_cli_host detent_logging http::client_tls OpenSSL::Crypto)
  if(TARGET detent_managed_agent)
    target_compile_definitions(test_set PRIVATE DETENT_WITH_MANAGED_AGENT=1)
    target_link_libraries(test_set PRIVATE detent_managed_agent)
  else()
    target_link_libraries(test_set PRIVATE detent::local_view)
  endif()
  add_dependencies(test_set detent-reader detent-agent detent-authority)
  if(Python3_FOUND)
    add_test(NAME test_set COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_set.py
      $<TARGET_FILE:detent-reader> $<TARGET_FILE:detent-authority> $<TARGET_FILE:test_set>)
    set_tests_properties(test_set PROPERTIES TIMEOUT 600)
  endif()
endif()

# detent set refuses a request over the authority's default request_bytes: the two bounds are one.
add_executable(test_set_bound test_set_bound.cc)
target_link_libraries(test_set_bound PRIVATE detent_cli detent::authority)
add_test(NAME test_set_bound COMMAND test_set_bound)
set_tests_properties(test_set_bound PROPERTIES TIMEOUT 30)

# D252: detent links no TLS; detent set's HTTPS client is detent-agent's. The target builds detent.
add_custom_target(test_set_linkage)
add_dependencies(test_set_linkage detent-reader)
add_test(NAME test_set_linkage COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_set_linkage.sh $<TARGET_FILE:detent-reader>)

# The state census (design C5): no object built from src/ but config.cc's locates S. Its target
# builds the programs whose objects it reads. It lexes every own and pinned source of each object,
# as test_release_imports does, hence the same bound.
find_package(Python3 3.12 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
  add_custom_target(test_state_census)
  foreach(program detent-agent detent-reader detent-authority detent-relay)
    if(TARGET ${program})
      add_dependencies(test_state_census ${program})
    endif()
  endforeach()
  add_test(NAME test_state_census COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_state_census.py
    ${PROJECT_BINARY_DIR}/src)
  set_tests_properties(test_state_census PROPERTIES TIMEOUT 600)
endif()

add_executable(test_logging test_logging.cc)
target_link_libraries(test_logging PRIVATE detent_logging detent_cli_testing)
add_test(NAME test_logging COMMAND test_logging)

add_executable(test_reader_capacity test_reader_capacity.cc
  ../../src/detent_agent/config.cc ../../src/detent_agent/reader_capacity.cc)
target_link_libraries(test_reader_capacity PRIVATE detent_cli detent_cli_host detent_cli_testing detent::local_view)
add_test(NAME test_reader_capacity COMMAND test_reader_capacity ${CMAKE_CURRENT_BINARY_DIR}/reader-capacity)
set_tests_properties(test_reader_capacity PROPERTIES TIMEOUT 30)

# D261: detent get and detent set start the agent beside detent, never one on PATH.
add_custom_target(test_agent_lookup)
add_dependencies(test_agent_lookup detent-reader)
add_test(NAME test_agent_lookup COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_lookup.sh $<TARGET_FILE:detent-reader>)
set_tests_properties(test_agent_lookup PROPERTIES TIMEOUT 60)

# D260 and D261: producer_path's sources and the agent detent get starts.
add_executable(test_set_sources test_set_sources.cc
  ../../src/detent_agent/config.cc ../../src/detent_agent/reader_capacity.cc)
target_link_libraries(test_set_sources PRIVATE detent_cli detent_cli_host detent_cli_testing detent_logging detent::local_view logger::logger)
add_test(NAME test_set_sources COMMAND test_set_sources ${CMAKE_CURRENT_BINARY_DIR}/set-sources)
set_tests_properties(test_set_sources PROPERTIES TIMEOUT 30)

# The agent's main file and managed.json under the one rule per kind (D175).
if(TARGET detent::delivery_config)
  add_executable(test_agent_private_config test_private_config.cc
    ../../src/detent_agent/config.cc ../../src/detent_agent/reader_capacity.cc)
  target_link_libraries(test_agent_private_config PRIVATE detent_cli detent_cli_testing detent::local_view detent::delivery_config)
  add_test(NAME test_agent_private_config COMMAND test_agent_private_config
    ${PROJECT_BINARY_DIR}/tests/detent_delivery/tls-fixture)
  set_tests_properties(test_agent_private_config PROPERTIES FIXTURES_REQUIRED delivery_tls TIMEOUT 30)
endif()

if(TARGET detent::agent_store)
  add_executable(test_agent_store test_agent_store.cc)
  target_link_libraries(test_agent_store PRIVATE detent::agent_store)
  add_test(NAME test_agent_store COMMAND test_agent_store ${CMAKE_CURRENT_BINARY_DIR}/agent-store)
  set_tests_properties(test_agent_store PROPERTIES TIMEOUT 60)

  add_executable(test_agent_store_crash test_agent_store_crash.cc)
  target_include_directories(test_agent_store_crash PRIVATE "${PROJECT_SOURCE_DIR}/tests/support")
  target_link_libraries(test_agent_store_crash PRIVATE detent::agent_store faultlab::faultlab)
  add_test(NAME test_agent_store_crash COMMAND test_agent_store_crash ${CMAKE_CURRENT_BINARY_DIR}/agent-store-crash)
  set_tests_properties(test_agent_store_crash PROPERTIES TIMEOUT 900)
endif()
if(TARGET detent::local_publication)
  add_executable(test_agent_catch_up test_agent_catch_up.cc)
  target_include_directories(test_agent_catch_up PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(test_agent_catch_up PRIVATE detent::local_publication)
  add_test(NAME test_agent_catch_up COMMAND test_agent_catch_up)
  set_tests_properties(test_agent_catch_up PROPERTIES TIMEOUT 120)
  add_executable(test_frame_input test_frame_input.cc)
  target_include_directories(test_frame_input PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(test_frame_input PRIVATE detent::local_publication)
  add_test(NAME test_frame_input COMMAND test_frame_input)
endif()

# Store residency (docs/mechanisms/store-residency.md): granted, refused under RLIMIT_MEMLOCK 0, the report.
if(TARGET detent::agent_store AND TARGET detent::testing_store AND TARGET detent::reader)
  add_executable(test_store_residency test_store_residency.cc)
  target_link_libraries(test_store_residency PRIVATE detent::agent_store detent::testing_store detent::reader)
  add_test(NAME test_store_residency COMMAND test_store_residency ${CMAKE_CURRENT_BINARY_DIR}/store-residency)
  set_tests_properties(test_store_residency PROPERTIES TIMEOUT 60)
endif()
