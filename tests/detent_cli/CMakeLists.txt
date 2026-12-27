# The state directory's door (docs/mechanisms/state-door.md): reads, provisioning, R1 and R2. The
# container half, as root and as a second login user, is test_state_door_container.sh in rpm.yml.
add_executable(test_state_door test_state_door.cc)
target_compile_definitions(test_state_door PRIVATE DETENT_PROCESS_SETTINGS_ONLY=1)
target_link_libraries(test_state_door PRIVATE detent_cli detent_cli_host detent_cli_testing detent_logging)
add_test(NAME test_state_door COMMAND test_state_door ${CMAKE_CURRENT_BINARY_DIR}/state-door)
set_tests_properties(test_state_door PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
