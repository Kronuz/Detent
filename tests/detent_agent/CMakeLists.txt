add_test(NAME test_agent_cli COMMAND ${CMAKE_COMMAND}
  -DAGENT=$<TARGET_FILE:detent-agent> -DREADER=$<TARGET_FILE:detent-reader> -P ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_cli.cmake)
set_tests_properties(test_agent_cli PROPERTIES TIMEOUT 60)
if(DETENT_BUILD_MANAGED_AGENT)
  add_test(NAME test_agent_secrets_mode COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_secrets_mode.sh $<TARGET_FILE:detent-agent>)
  set_tests_properties(test_agent_secrets_mode PROPERTIES TIMEOUT 60)
endif()

add_executable(test_logging test_logging.cc)
target_link_libraries(test_logging PRIVATE detent_logging)
add_test(NAME test_logging COMMAND test_logging)

add_executable(test_reader_capacity test_reader_capacity.cc
  ../../src/detent_agent/config.cc ../../src/detent_agent/reader_capacity.cc)
target_link_libraries(test_reader_capacity PRIVATE detent_cli detent_cli_host detent::local_view)
add_test(NAME test_reader_capacity COMMAND test_reader_capacity ${CMAKE_CURRENT_BINARY_DIR}/reader-capacity)
set_tests_properties(test_reader_capacity PROPERTIES TIMEOUT 30)

# The agent's main file and managed.json under the one rule per kind (D175).
if(TARGET detent::delivery_config)
  add_executable(test_agent_private_config test_private_config.cc
    ../../src/detent_agent/config.cc ../../src/detent_agent/reader_capacity.cc)
  target_link_libraries(test_agent_private_config PRIVATE detent_cli detent::local_view detent::delivery_config)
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
