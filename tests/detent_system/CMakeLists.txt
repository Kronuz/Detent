if(TARGET detent::distribution)
  add_executable(test_scale_corpus test_scale_corpus.cc)
  target_link_libraries(test_scale_corpus PRIVATE detent::distribution)
  add_test(NAME test_scale_corpus COMMAND test_scale_corpus)
endif()

find_package(Python3 3.12 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
  add_test(NAME test_system_runner_runtime
    COMMAND ${Python3_EXECUTABLE} -m unittest discover
      -s ${CMAKE_CURRENT_SOURCE_DIR} -p "test_*.py")
  set_tests_properties(test_system_runner_runtime PROPERTIES
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR} TIMEOUT 30)
endif()

if(Python3_FOUND)
  add_test(NAME test_support_ports
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tests/support/test_ports.py)
  set_tests_properties(test_support_ports PROPERTIES TIMEOUT 30)
endif()

add_test(NAME test_support_bound_port COMMAND bash ${PROJECT_SOURCE_DIR}/tests/support/test_bound_port.sh)
set_tests_properties(test_support_bound_port PROPERTIES TIMEOUT 30)

if(Python3_FOUND AND DETENT_BUILD_AUTHORITY)
  add_test(NAME test_system_localhost_dial
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_localhost_dial.py
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_system_localhost_dial PROPERTIES
    FIXTURES_REQUIRED authority_tls TIMEOUT 60 SKIP_RETURN_CODE 77)
endif()

if(Python3_FOUND AND DETENT_BUILD_AUTHORITY)
  add_test(NAME test_system_restart_rebind
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_restart_rebind.py
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture
      ${PROJECT_BINARY_DIR}/tests/detent_system/restart-rebind)
  set_tests_properties(test_system_restart_rebind PROPERTIES
    FIXTURES_REQUIRED authority_tls TIMEOUT 120)
endif()

if(Python3_FOUND AND TARGET detent-authority AND DETENT_BUILD_AUTHORITY)
  add_test(NAME test_system_authority_writers
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_writers.sh
      ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority>
      ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
  set_tests_properties(test_system_authority_writers PROPERTIES
    FIXTURES_REQUIRED authority_tls TIMEOUT 120)
endif()

if(Python3_FOUND AND TARGET detent-authority AND DETENT_BUILD_AUTHORITY)
  add_test(NAME test_system_authority_writer_failover
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_writers.sh
      ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority>
      ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} failover)
  set_tests_properties(test_system_authority_writer_failover PROPERTIES
    FIXTURES_REQUIRED authority_tls TIMEOUT 120)
endif()

if(Python3_FOUND AND TARGET detent::local_view)
  add_executable(detent_system_local_oracle local_oracle.cc)
  target_link_libraries(detent_system_local_oracle PRIVATE detent::local_view detent::distribution)
  add_executable(detent_system_mixed_oracle mixed_oracle.cc)
  target_link_libraries(detent_system_mixed_oracle PRIVATE detent::reader detent::local_view)
  add_executable(detent_system_prepared_client_probe prepared_client_probe.cc)
  target_include_directories(detent_system_prepared_client_probe PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(detent_system_prepared_client_probe PRIVATE detent::reader detent::local_view)
endif()
if(Python3_FOUND AND TARGET detent-authority AND TARGET detent-agent AND TARGET detent_system_local_oracle AND DETENT_BUILD_AUTHORITY AND DETENT_BUILD_MANAGED_AGENT)
  add_test(NAME test_system_managed_authority_failover
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_managed_failover.sh
      ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
      $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
  set_tests_properties(test_system_managed_authority_failover PROPERTIES
    FIXTURES_REQUIRED authority_tls TIMEOUT 180)
endif()

if(Python3_FOUND AND TARGET detent-authority AND TARGET detent-agent AND TARGET detent_system_local_oracle AND DETENT_BUILD_AUTHORITY AND DETENT_BUILD_MANAGED_AGENT)
  foreach(mode IN ITEMS partition all-down no-quorum trust)
    add_test(NAME test_system_managed_${mode}
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_managed_case.sh ${mode}
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
    set_tests_properties(test_system_managed_${mode} PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 180)
  endforeach()
  if(TARGET detent-relay)
    add_test(NAME test_system_managed_relay
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_managed_case.sh relay
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} $<TARGET_FILE:detent-relay>)
    set_tests_properties(test_system_managed_relay PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 180)
    add_test(NAME test_system_managed_relay_ipv6
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_managed_case.sh relay-ipv6
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} $<TARGET_FILE:detent-relay>)
    set_tests_properties(test_system_managed_relay_ipv6 PROPERTIES
      FIXTURES_REQUIRED authority_tls TIMEOUT 180 SKIP_RETURN_CODE 77)
    # Dense distribution DD3 end to end: a 100K cold agent boots from a real relay over pages with
    # no build, to the root a records agent builds; a clustered delta goes as pages.
    add_test(NAME test_system_relay_pages
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_pages.sh
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} $<TARGET_FILE:detent-relay>)
    set_tests_properties(test_system_relay_pages PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 300)
    # R1: the agent builds only at its listed sites (docs/design/agent-no-tree-builds.md C2).
    add_test(NAME test_system_agent_build_sites
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_build_sites.sh
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} $<TARGET_FILE:detent-relay>)
    set_tests_properties(test_system_agent_build_sites PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 420)
    add_test(NAME test_system_relay_sigterm
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_sigterm.py
        $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
    set_tests_properties(test_system_relay_sigterm PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 120)
    add_test(NAME test_system_agent_sigterm
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_agent_sigterm.sh
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent_system_local_oracle> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
    set_tests_properties(test_system_agent_sigterm PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 240)
    add_test(NAME test_system_dual_stack
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_dual_stack.py
        $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
    set_tests_properties(test_system_dual_stack PROPERTIES
      FIXTURES_REQUIRED authority_tls TIMEOUT 120 SKIP_RETURN_CODE 77)
  endif()
endif()

if(Python3_FOUND AND TARGET detent_fleet_load AND TARGET detent-authority AND TARGET detent-agent AND TARGET detent-relay AND TARGET detent_system_mixed_oracle AND DETENT_BUILD_AUTHORITY)
  foreach(mode IN ITEMS raw zstd warm mixed partial-launch cancel delayed parked-cancel)
    if(mode STREQUAL "mixed")
      set(fleet_oracle detent_system_mixed_oracle)
    else()
      set(fleet_oracle detent_system_local_oracle)
    endif()
    add_test(NAME test_system_fleet_${mode}
      COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/test_fleet.sh ${mode}
        ${Python3_EXECUTABLE} $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-agent>
        $<TARGET_FILE:detent-relay> $<TARGET_FILE:${fleet_oracle}>
        $<TARGET_FILE:detent_fleet_load> ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
    set_tests_properties(test_system_fleet_${mode} PROPERTIES
      FIXTURES_REQUIRED authority_tls TIMEOUT 240)
  endforeach()
endif()
