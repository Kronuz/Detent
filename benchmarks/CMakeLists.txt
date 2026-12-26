# Standalone, argv-configurable benchmark executables -- no test framework,
# no CTest registration (these print numbers for a human, they don't assert
# a pass/fail SLO). See each .cc file's header comment for what it measures
# and how to run it.

add_executable(detent_model_footprint container-alternative/model_footprint.cc)
target_link_libraries(detent_model_footprint PRIVATE detent::detent)

add_executable(detent_model_lifecycle container-alternative/lifecycle_bench.cc)
target_link_libraries(detent_model_lifecycle PRIVATE detent::detent)


add_executable(detent_hash_bench detent_hash_bench.cc)
target_link_libraries(detent_hash_bench PRIVATE detent::detent)

add_executable(detent_scale_bench detent_scale_bench.cc)
target_link_libraries(detent_scale_bench PRIVATE detent::detent)

add_executable(detent_authority_bench detent_authority_bench.cc)
target_link_libraries(detent_authority_bench PRIVATE detent::authority)

add_executable(detent_command_work_bench command_work_bench.cc)
target_link_libraries(detent_command_work_bench PRIVATE detent::authority)

if(DETENT_BUILD_AUTHORITY)
  add_executable(detent_authority_durable_bench detent_authority_durable_bench.cc)
  target_link_libraries(detent_authority_durable_bench PRIVATE detent::authority_node)
endif()

add_executable(detent_credential_scan_bench credential_scan_bench.cc)
target_link_libraries(detent_credential_scan_bench PRIVATE sha256)

if(DETENT_BUILD_AUTHORITY)
  add_executable(detent_authority_read_response_bench read_response_bench.cc)
  target_link_libraries(detent_authority_read_response_bench PRIVATE detent_authority_service)
endif()

if(DETENT_BUILD_AUTHORITY)
  add_executable(detent_authority_terminal_retirement_bench terminal_retirement_bench.cc)
  target_link_libraries(detent_authority_terminal_retirement_bench PRIVATE detent::authority_node reactor::reactor)  # Asio
endif()

add_executable(detent_distribution_codec_bench distribution_codec_bench.cc)
add_executable(detent_delta_decode_bench delta_decode_bench.cc)
target_link_libraries(detent_delta_decode_bench PRIVATE detent::distribution)
target_link_libraries(detent_distribution_codec_bench PRIVATE detent::detent compressors::compressors)
option(DETENT_BENCHMARK_PROTOBUF "Enable installed Protobuf Lite for codec comparison only" OFF)
if(DETENT_BENCHMARK_PROTOBUF)
  find_package(Protobuf CONFIG REQUIRED)
  protobuf_generate(TARGET detent_distribution_codec_bench PROTOS distribution_codec_candidate.proto)
  target_include_directories(detent_distribution_codec_bench PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(detent_distribution_codec_bench PRIVATE protobuf::libprotobuf-lite)
else()
  target_compile_definitions(detent_distribution_codec_bench PRIVATE DETENT_CODEC_NO_PROTOBUF=1)
endif()
add_executable(detent_hash_allocation_bench hash_allocation_bench.cc)
target_link_libraries(detent_hash_allocation_bench PRIVATE detent::detent)
add_executable(detent_paged_snapshot_bench paged_snapshot_bench.cc)
target_include_directories(detent_paged_snapshot_bench PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
target_link_libraries(detent_paged_snapshot_bench PRIVATE detent::local_builder)
if(TARGET detent::local_publication)
  add_executable(detent_paged_recovery_bench paged_recovery_bench.cc)
  target_include_directories(detent_paged_recovery_bench PRIVATE
    "${PROJECT_SOURCE_DIR}/src/detent_local" "${PROJECT_SOURCE_DIR}/tests/detent_local")
  target_link_libraries(detent_paged_recovery_bench PRIVATE detent::local_publication)
endif()
if(TARGET detent::testing_store)
  add_executable(detent_paged_collection_bench paged_collection_bench.cc)
  target_link_libraries(detent_paged_collection_bench PRIVATE detent::testing_store)
endif()

if(APPLE AND TARGET detent::relay_mirror AND TARGET detent::authority)
  # Dense distribution D7: the relay's builds, window and canonical copy at scale (docs/perf/relay-window.md);
  # it reads memory through Mach and malloc zones.
  add_executable(detent_relay_window_bench relay_window_bench.cc)
  target_include_directories(detent_relay_window_bench PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_authority")
  target_link_libraries(detent_relay_window_bench PRIVATE detent::relay_mirror detent::authority)
endif()

# T1 and T4 (reader.md): warm lookups through libdetent_reader beside a pinned ReadView.
if(TARGET detent::testing_store)
  add_executable(reader_bench reader_bench.cc)
  target_include_directories(reader_bench PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(reader_bench PRIVATE detent::reader detent::local_view detent::testing_store)
endif()

# Warm `selected` lookups (first-read-1ms C2): the decoded table against the paged table's verified pages.
add_executable(table_find_bench table_find_bench.cc)
target_compile_definitions(table_find_bench PRIVATE DETENT_PAGED_TABLE)
target_link_libraries(table_find_bench PRIVATE detent::local_view)

# Resource accounting hot paths (EX-1): admission, charged controls, PMR, arenas and retirement.
add_executable(detent_resource_ownership_bench resource_ownership_bench.cc)
target_link_libraries(detent_resource_ownership_bench PRIVATE detent::resources)
add_executable(detent_resource_retirement_bench resource_retirement_bench.cc)
target_link_libraries(detent_resource_retirement_bench PRIVATE detent::resources)

# User-path reads through the public C API (benchmarks/user_paths/run.py, the Benchmarks page).
add_executable(detent_user_paths_read user_paths/read_probe.cc)
target_link_libraries(detent_user_paths_read PRIVATE detent::reader)
