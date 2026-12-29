########################################################################
# detent: the model, the JSON schema and the rollout hash (zero networking dependencies)
########################################################################
add_library(detent
  detent/cursor.cc
  detent/hashing.cc
  detent/errors.cc
  detent/json_schema.cc
  detent/json_patch.cc)

target_include_directories(detent PUBLIC
  "${PROJECT_SOURCE_DIR}/include")
# SYSTEM: rapidjson's own headers use std::iterator (deprecated since
# C++17) -- this is their code, not ours, so their deprecation warnings
# shouldn't show up as if they were.
target_include_directories(detent SYSTEM PUBLIC
  "${rapidjson_SOURCE_DIR}/include")

target_link_libraries(detent PUBLIC
  Threads::Threads
  char_classify::char_classify
  strict_stox::strict_stox
  sha256::sha256
  atomic-shared-ptr::atomic-shared-ptr
  flat_map::flat_map
  random::random)

target_compile_features(detent PUBLIC cxx_std_20)

add_library(detent::detent ALIAS detent)

########################################################################
# detent_owner_loop: the loop an owner of serialized work runs on, and
# the owner-wait shape handlers share (header-only, on task::asio).
########################################################################
if(TARGET task::asio)
  add_library(detent_owner_loop INTERFACE)
  target_include_directories(detent_owner_loop INTERFACE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(detent_owner_loop INTERFACE task::asio)
  add_library(detent::owner_loop ALIAS detent_owner_loop)
endif()

add_subdirectory(detent_distribution)
if(TARGET http::http)
  add_subdirectory(detent_distribution_http)
endif()
if(DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  add_subdirectory(detent_delivery)
endif()
add_subdirectory(detent_local)
# Seal-order relocation of a generation into its canonical copy (dense-distribution DD2).
add_library(detent_local_canonical_copy detent_local/paged_canonical_copy.cc)
target_link_libraries(detent_local_canonical_copy PUBLIC detent::local_fullbuild)
add_library(detent::local_canonical_copy ALIAS detent_local_canonical_copy)
# The dense page transfer and its verifying receiver (dense-distribution D2-D4).
add_library(detent_local_transfer detent_local/paged_transfer.cc detent_local/paged_transfer_plan.cc)
target_include_directories(detent_local_transfer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/detent_local")
target_link_libraries(detent_local_transfer PUBLIC detent::local_builder)
add_library(detent::local_transfer ALIAS detent_local_transfer)
add_subdirectory(detent_reader)
add_subdirectory(detent_testing)
add_subdirectory(detent_relay)
if(DETENT_BUILD_MANAGED_AGENT OR DETENT_BUILD_RELAY)
  add_library(detent_delivery_coordinator detent_delivery/coordinator.cc)
  target_include_directories(detent_delivery_coordinator PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/detent_local")
  target_link_libraries(detent_delivery_coordinator PUBLIC detent::delivery_transport detent::local_publication
    detent::delivery_delta_transfer completion::asio)
  add_library(detent::delivery_coordinator ALIAS detent_delivery_coordinator)
  add_library(detent_delivery_config detent_delivery/configuration.cc)
  target_link_libraries(detent_delivery_config PUBLIC detent::delivery_coordinator reactor::tls)
  add_library(detent::delivery_config ALIAS detent_delivery_config)
endif()

# Shared CLI-only configuration and platform paths; no networking.
add_library(detent_logging detent_cli/logging.cc)
target_link_libraries(detent_logging PUBLIC logger::logger)
target_compile_definitions(detent_logging PUBLIC LOGGER_DEBUG=1)

add_library(detent_cli detent_cli/args.cc detent_cli/config.cc)
target_link_libraries(detent_cli PUBLIC detent::detent detent::local_directory)
# daemon.hh re-exports task's process.hh (header-only); detent/version.h names the release in --version.
target_link_libraries(detent_cli PUBLIC task::task detent::version)
# Host::live, the user database and the effective UID: the programs link it, A4's dumper does not (D4).
add_library(detent_cli_host detent_cli/host.cc)
# Each image's table and the namespace of its configure, run and refuse, in the process part of its
# main.cc (design r3 D15): IMAGE's main object starts that table, and A4's dumper prints it for the
# image's role. Sets SOURCE (from src/), NAMESPACE and TABLE in the caller.
function(detent_image image)
  if(image STREQUAL "agent")
    set(found detent_agent/main.cc detent_agent::process detent_agent::process::AgentInputs)
  elseif(image STREQUAL "reader")
    set(found detent_agent/main.cc detent_agent::process detent_agent::process::GetInputs)
  elseif(image STREQUAL "relay")
    set(found detent_relay/main.cc detent::relay::process detent::relay::process::Inputs)
  elseif(image STREQUAL "authority")
    set(found detent_authority/main.cc detent::authority::process detent::authority::process::Inputs)
  else()
    message(FATAL_ERROR "detent_image: no image ${image}")
  endif()
  list(GET found 0 source)
  list(GET found 1 namespace)
  list(GET found 2 table)
  set(SOURCE ${source} PARENT_SCOPE)
  set(NAMESPACE ${namespace} PARENT_SCOPE)
  set(TABLE ${table} PARENT_SCOPE)
endfunction()
# The process's one main (detent_cli/main.cc), compiled into TARGET with IMAGE's table: a program's own
# main is a duplicate symbol, and no program chooses the table its image starts.
function(detent_cli_main target image)
  detent_image(${image})
  target_sources(${target} PRIVATE ${PROJECT_SOURCE_DIR}/src/detent_cli/main.cc)
  target_compile_definitions(${target} PRIVATE DETENT_IMAGE_SOURCE="../${SOURCE}" DETENT_IMAGE=${NAMESPACE}
    DETENT_IMAGE_TABLE=${TABLE})
endfunction()
# detent_cli_testing makes a test's Args; no image links it.
add_library(detent_cli_testing detent_cli/testing.cc)

########################################################################
# detent-agent: the host-local managed agent (see README's "detent-agent"
# section). detent (the reader) shares its configuration and capacity code.
########################################################################
add_executable(detent-agent detent_agent/main.cc detent_agent/config.cc detent_agent/reader_capacity.cc)
detent_cli_main(detent-agent agent)
target_link_libraries(detent-agent PRIVATE detent_cli detent_cli_host detent_logging)
if(DETENT_BUILD_MANAGED_AGENT)
  add_library(detent_managed_agent detent_agent/managed_host.cc)
  target_link_libraries(detent_managed_agent PUBLIC detent::delivery_config PRIVATE detent_cli logger::logger)
  target_link_libraries(detent-agent PRIVATE detent_managed_agent)
  target_compile_definitions(detent-agent PRIVATE DETENT_WITH_MANAGED_AGENT=1)
else()
  target_link_libraries(detent-agent PRIVATE detent::local_view)
endif()
# detent set's producer mode (D5, D252): the publisher API's HTTPS client, where the build has it. detent
# set execs this detent-agent, so detent links no TLS (tests/detent_agent/test_set_linkage.sh).
if(TARGET http::client_tls)
  find_package(OpenSSL 3.0 REQUIRED)
  target_sources(detent-agent PRIVATE detent_agent/producer.cc)
  target_compile_definitions(detent-agent PRIVATE DETENT_WITH_PRODUCER=1)
  target_link_libraries(detent-agent PRIVATE http::client_tls OpenSSL::Crypto)
endif()

include(GNUInstallDirs)
if(DETENT_BUILD_RELAY)
  find_package(OpenSSL 3.0 REQUIRED)
  add_library(detent_relay_host detent_relay/host.cc)
  target_link_libraries(detent_relay_host PUBLIC detent::relay_http detent::relay_config PRIVATE detent_logging detent_cli reactor::tls)
  add_executable(detent-relay detent_relay/main.cc)
  detent_cli_main(detent-relay relay)
  target_link_libraries(detent-relay PRIVATE detent_relay_host detent_cli detent_cli_host detent_logging http::client_tls)
  install(TARGETS detent-relay RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(TARGETS detent-agent RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${PROJECT_SOURCE_DIR}/packaging/ DESTINATION ${CMAKE_INSTALL_DATADIR}/detent USE_SOURCE_PERMISSIONS
  PATTERN rpm EXCLUDE) # RPM build tooling, read from the source tree by rpm.yml
install(FILES ${PROJECT_SOURCE_DIR}/docs/SERVICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/detent)

add_executable(detent-reader detent_agent/main.cc detent_agent/config.cc detent_agent/reader_capacity.cc)
detent_cli_main(detent-reader reader)
set_target_properties(detent-reader PROPERTIES OUTPUT_NAME detent)
target_compile_definitions(detent-reader PRIVATE DETENT_READER=1)
target_link_libraries(detent-reader PRIVATE detent_cli detent_cli_host)
# Settings<GetInputs>::logging's type (detent_cli/logging.hh): the header only, detent links no logger.
target_include_directories(detent-reader PRIVATE $<TARGET_PROPERTY:logger::logger,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(detent-reader PRIVATE detent::local_view detent::reader)
install(TARGETS detent-reader RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Authority application semantics remain independent of transport and consensus.
add_subdirectory(detent_authority)

# detent-authority: the durable authority daemon (detent_authority/main.cc; its lifecycle is detent_cli's).
if(DETENT_BUILD_AUTHORITY)
  add_executable(detent-authority detent_authority/main.cc)
  detent_cli_main(detent-authority authority)
  target_compile_definitions(detent-authority PRIVATE REACTOR_TRACE_HEADER="logger.h")
  target_link_libraries(detent-authority PRIVATE detent_authority_service detent_cli detent_cli_host detent_logging http::http http::client_tls logger::logger)
  install(TARGETS detent-authority RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
