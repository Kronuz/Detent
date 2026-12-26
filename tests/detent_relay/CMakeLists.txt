if(TARGET detent::relay_mirror)
  add_executable(test_relay_mirror test_relay_mirror.cc)
  target_link_libraries(test_relay_mirror PRIVATE detent::relay_mirror hashes::hashes)
  add_test(NAME test_relay_mirror COMMAND test_relay_mirror ${CMAKE_CURRENT_BINARY_DIR}/relay-mirror)
  set_tests_properties(test_relay_mirror PROPERTIES TIMEOUT 120)

  # Dense distribution DD3: the relay answers pages from its own builds, built off the mirror thread;
  # its mirror takes records only.
  if(TARGET detent::relay_mirror_service)
    add_executable(test_relay_pages test_relay_pages.cc)
    target_include_directories(test_relay_pages PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_relay")
    target_link_libraries(test_relay_pages PRIVATE detent::relay_mirror_service detent::relay_page_window
      detent::local_fullbuild detent::delivery_delta_transfer detent::authority)
    add_test(NAME test_relay_pages COMMAND test_relay_pages ${CMAKE_CURRENT_BINARY_DIR}/relay-pages)
    set_tests_properties(test_relay_pages PROPERTIES TIMEOUT 180)
  endif()

  add_executable(test_relay_mirror_crash test_relay_mirror_crash.cc)
  target_link_libraries(test_relay_mirror_crash PRIVATE detent::relay_mirror hashes::hashes)
  add_test(NAME test_relay_mirror_crash COMMAND test_relay_mirror_crash ${CMAKE_CURRENT_BINARY_DIR}/relay-mirror-crash)
  set_tests_properties(test_relay_mirror_crash PROPERTIES TIMEOUT 900)
endif()

# relay-mirror-idle-wake R2-2: an agent moves past a voter that answers 503 not_ready, as a relay
# does. Its source is under tests/detent_delivery; it is registered here with the quest's other tests.
if(TARGET detent::delivery_transport)
  add_executable(test_client_reset ${PROJECT_SOURCE_DIR}/tests/detent_delivery/test_client_reset.cc)
  target_link_libraries(test_client_reset PRIVATE detent::delivery_transport)
  add_test(NAME test_client_reset COMMAND test_client_reset)
endif()

# D138: history files read in ranges, resumed after a lost answer, a failing sync's backoff, and a
# relay chain reading ranges of a relay.
if(TARGET detent::relay_http)
  add_executable(test_http_upstream test_http_upstream.cc)
  target_link_libraries(test_http_upstream PRIVATE detent::relay_http detent::authority hashes::hashes)
  add_test(NAME test_http_upstream COMMAND test_http_upstream ${PROJECT_BINARY_DIR}/tests/detent_delivery/tls-fixture)
  set_tests_properties(test_http_upstream PROPERTIES FIXTURES_REQUIRED delivery_tls TIMEOUT 60)
endif()

# The relay's credentials and configuration: a mirror, W13 namespace grants, admission lanes and TLS.
if(TARGET detent::relay_config AND TARGET detent::relay_http)
  add_executable(test_relay_registry test_relay_registry.cc)
  target_link_libraries(test_relay_registry PRIVATE detent::relay_http hashes::hashes)
  add_test(NAME test_relay_registry COMMAND test_relay_registry)
  set_tests_properties(test_relay_registry PROPERTIES TIMEOUT 30)

  add_executable(test_relay_config test_relay_config.cc)
  target_link_libraries(test_relay_config PRIVATE detent::relay_config)
  add_test(NAME test_relay_config COMMAND test_relay_config ${PROJECT_BINARY_DIR}/tests/detent_delivery/tls-fixture)
  set_tests_properties(test_relay_config PROPERTIES FIXTURES_REQUIRED delivery_tls TIMEOUT 30)

  add_executable(test_relay_private_config test_private_config.cc)
  target_link_libraries(test_relay_private_config PRIVATE detent::relay_config)
  add_test(NAME test_relay_private_config COMMAND test_relay_private_config ${PROJECT_BINARY_DIR}/tests/detent_delivery/tls-fixture)
  set_tests_properties(test_relay_private_config PROPERTIES FIXTURES_REQUIRED delivery_tls TIMEOUT 30)
endif()

# A1 and A5 over real voters: the relay chain reads S5.2's history through its layout and W6, and
# checks each voter's own layouts export against it.
if(TARGET detent::relay_mirror AND TARGET detent_authority_service)
  add_executable(test_relay_chain test_relay_chain.cc)
  target_include_directories(test_relay_chain PRIVATE ${PROJECT_SOURCE_DIR}/tests/detent_authority)
  target_link_libraries(test_relay_chain PRIVATE detent::relay_mirror detent_authority_service faultlab::faultlab)
  add_test(NAME test_relay_chain COMMAND test_relay_chain ${CMAKE_CURRENT_BINARY_DIR}/relay-chain)
  set_tests_properties(test_relay_chain PROPERTIES TIMEOUT 120)
endif()

# A1-A3 over processes: three detent-authority voters, relay A reading them and relay B reading A, all over
# HTTPS; the probe reads each through the relay's own HttpUpstream.
find_package(Python3 3.12 COMPONENTS Interpreter QUIET)
if(TARGET detent::relay_mirror_service AND TARGET detent-authority AND TARGET detent-relay AND Python3_FOUND AND DETENT_BUILD_AUTHORITY)
  add_executable(test_relay_probe relay_probe.cc)
  target_link_libraries(test_relay_probe PRIVATE detent::relay_mirror_service hashes::hashes)
  add_test(NAME test_relay_service
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_service.py
      $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> $<TARGET_FILE:test_relay_probe>
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_relay_service PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 240)
  # Relay C's first sync only, with the voter's layout moving past C's first file between its layouts and its
  # file request: the sync reads the layouts again, and counts no failure.
  add_test(NAME test_relay_service_c_moves
    COMMAND ${CMAKE_COMMAND} -E env RELAY_SERVICE_C_MOVES=1 ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_service.py
      $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> $<TARGET_FILE:test_relay_probe>
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_relay_service_c_moves PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 120)
  # relay-mirror-idle-wake: at rest a relay's parked next costs the relay no sync and the authority no turns.
  add_test(NAME test_relay_idle
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_idle.py ${PROJECT_BINARY_DIR})
  set_tests_properties(test_relay_idle PROPERTIES TIMEOUT 120)
  # The seal stamp on the wire: one check per row, at the authority and at a relay.
  add_test(NAME test_relay_seal_stamp
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_seal_stamp.py ${PROJECT_BINARY_DIR})
  set_tests_properties(test_relay_seal_stamp PROPERTIES TIMEOUT 180)
  # R6-2: a 204 whose seal is missing or unreadable is a failed wait: the relay syncs.
  add_test(NAME test_relay_seal_missing
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_seal_missing.py ${PROJECT_BINARY_DIR})
  set_tests_properties(test_relay_seal_missing PROPERTIES TIMEOUT 180)
  # R5-2: an authority whose W5 wait is 0 grants no park; the answer's seal still wakes the relay.
  add_test(NAME test_relay_seal_shortwait
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/bench/idle-wakeups/seal_window.py ${PROJECT_SOURCE_DIR}
      ${PROJECT_BINARY_DIR} 10000 6 0 other 0)
  set_tests_properties(test_relay_seal_shortwait PROPERTIES TIMEOUT 180)
  # relay-mirror-idle-wake F1: a parked wait never outlives a source that hangs or is cut off.
  foreach(case hung cut-off)
    add_test(NAME test_relay_${case}
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_hung.py
        $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> $<TARGET_FILE:test_relay_probe>
        ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture ${case})
    set_tests_properties(test_relay_${case} PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 240)
  endforeach()
  # voter-read-freshness: a voter answers v2 sessions and history only under its read lease, idle at once
  # and behind its grants under writes; a resumed or cut-off follower refuses once its lease ends.
  add_test(NAME test_relay_read_lease
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_read_lease.py
      $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay> $<TARGET_FILE:test_relay_probe>
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_relay_read_lease PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 240)
  # A follower whose apply stays below every live grant refuses at the lease end its wait began with.
  add_executable(test_relay_follower_trailing test_relay_follower_trailing.cc)
  target_link_libraries(test_relay_follower_trailing PRIVATE detent_authority_service)
  add_test(NAME test_relay_follower_trailing
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_relay_read_lease.py --follower-trailing
      $<TARGET_FILE:test_relay_follower_trailing> ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_relay_follower_trailing PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 90)
  # D179: the authority's and the relay's --status answer with their secrets file and TLS key unreadable.
  add_test(NAME test_status_unreadable
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_status_unreadable.py
      $<TARGET_FILE:detent-authority> $<TARGET_FILE:detent-relay>
      ${PROJECT_BINARY_DIR}/tests/detent_authority/tls-fixture)
  set_tests_properties(test_status_unreadable PROPERTIES FIXTURES_REQUIRED authority_tls TIMEOUT 120)
endif()

# Dense distribution DD4: the page window and Merkle diff against the occurrence-write oracle. With
# CORPUS DIR SPEC..., A1 against the model's transfers (tests/detent_relay/delta_scenarios.py).
add_executable(test_page_window test_page_window.cc)
target_include_directories(test_page_window PRIVATE "${PROJECT_SOURCE_DIR}/tests/detent_local")
target_link_libraries(test_page_window PRIVATE detent::relay_page_window detent::local_fullbuild hashes::hashes)
add_test(NAME test_page_window COMMAND test_page_window)
set_tests_properties(test_page_window PROPERTIES TIMEOUT 300)
