set(DETENT_TESTS
  test_model_and_schema
  test_hash_golden
  test_json_patch
  test_json_strings
  test_json_fields
  test_flat_map
  test_duplicate_precedence
  test_one_knob_differential)

if(NOT DETENT_TSAN)
  list(APPEND DETENT_TESTS test_model_alloc_failure)
endif()

foreach(test_name ${DETENT_TESTS})
  add_executable(${test_name} ${test_name}.cc)
  target_link_libraries(${test_name} PRIVATE detent::detent)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
target_include_directories(test_one_knob_differential PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
target_link_libraries(test_one_knob_differential PRIVATE detent::local_view)
target_compile_definitions(test_one_knob_differential PRIVATE
  DETENT_ONE_KNOB_MAIN="${CMAKE_CURRENT_SOURCE_DIR}/one_knob_main.hex")

# Every platform decodes NFSv4 ACLs; FreeBSD and Linux also mock their ACL calls.
add_executable(test_config_acl_policy test_config_acl_policy.cc)
target_include_directories(test_config_acl_policy PRIVATE "${PROJECT_SOURCE_DIR}/include")
add_test(NAME test_config_acl_policy COMMAND test_config_acl_policy)
