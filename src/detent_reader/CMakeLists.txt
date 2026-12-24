# libdetent_reader: the reader core behind one C ABI (docs/mechanisms/reader-core.md). It starts no
# thread and does not use a RetirementDomain.
# detent_version() in one archive, linked by libdetent_reader and every binary (detent_cli); it alone
# includes the commit header, regenerated at each build (cmake/Version.cmake).
add_library(detent_version STATIC version.cc)
target_include_directories(detent_version PUBLIC "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
                           "$<BUILD_INTERFACE:${detent_version_include}>" PRIVATE "${detent_commit_include}")
add_dependencies(detent_version detent_source_commit)
add_library(detent::version ALIAS detent_version)
add_library(detent_reader core.cc)
target_include_directories(detent_reader PUBLIC "${PROJECT_SOURCE_DIR}/include"
                           PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
target_link_libraries(detent_reader PRIVATE detent::local_view detent::version)
target_compile_features(detent_reader PUBLIC cxx_std_20)
add_library(detent::reader ALIAS detent_reader)
# The same core as a shared library for Python and Rust: it exports only the `detent_*` C symbols and
# carries its C++ dependencies inside (docs/design/client-local-source.md D6).
if(DETENT_BUILD_PYTHON OR DETENT_BUILD_RUST OR DETENT_BUILD_TESTS OR DETENT_INSTALL_TESTING)
  add_library(detent_reader_shared SHARED core.cc)
  # D228: the install name carries the ABI's major, libdetent_reader.so.1 and libdetent_reader.1.dylib
  # with compatibility version 1.0.0; a compatible release keeps them (docs/DEPENDENCY_UPGRADES.md).
  set_target_properties(detent_reader_shared PROPERTIES OUTPUT_NAME detent_reader EXPORT_NAME reader
                        VERSION ${PROJECT_VERSION} SOVERSION 1
                        MACHO_COMPATIBILITY_VERSION 1.0.0 MACHO_CURRENT_VERSION ${PROJECT_VERSION})
  target_include_directories(detent_reader_shared PUBLIC "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
                             "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
                             PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  # The whole archive: detent_version() is exported, and nothing in core.cc pulls it in.
  target_link_libraries(detent_reader_shared PRIVATE detent::local_view "$<LINK_LIBRARY:WHOLE_ARCHIVE,detent_version>")
  target_compile_features(detent_reader_shared PUBLIC cxx_std_20)
  detent_export_only(detent_reader_shared "${CMAKE_CURRENT_SOURCE_DIR}/exports.list")
  add_library(detent::reader_shared ALIAS detent_reader_shared)
  # The opt-in development component (D149) in every profile: this library, its C and C++ headers with
  # the generated version.h (D12), and the `Detent` package; libdetent_testing joins it where it builds.
  install(TARGETS detent_reader_shared EXPORT DetentDevelopment
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT development EXCLUDE_FROM_ALL
          RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT development EXCLUDE_FROM_ALL)
  install(FILES "${PROJECT_SOURCE_DIR}/include/detent/reader.h" "${PROJECT_SOURCE_DIR}/include/detent/reader.hh"
          "${detent_version_header}" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/detent
          COMPONENT development EXCLUDE_FROM_ALL)
  install(EXPORT DetentDevelopment NAMESPACE detent:: FILE DetentConfig.cmake
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Detent COMPONENT development EXCLUDE_FROM_ALL)
endif()
# Test-only twin with the park hooks and stats (DETENT_READER_TEST_HOOKS); never installed or shipped.
if(DETENT_BUILD_TESTS)
  add_library(detent_reader_hooked STATIC core.cc)
  target_compile_definitions(detent_reader_hooked PUBLIC DETENT_READER_TEST_HOOKS=1)
  target_include_directories(detent_reader_hooked PUBLIC "${PROJECT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}"
                             PRIVATE "${PROJECT_SOURCE_DIR}/src/detent_local")
  target_link_libraries(detent_reader_hooked PRIVATE detent::local_view detent::version)
  target_compile_features(detent_reader_hooked PUBLIC cxx_std_20)
endif()
