# The release and the source commit every binary and libdetent_reader name (docs/design/release-candidate.md D12).
# project(VERSION) is the release; the commit comes from git, else .git_archival.txt (a `git archive` export),
# else -DDETENT_SOURCE_COMMIT, else "unknown". Included from CMakeLists.txt, it defines detent::version, whose
# detent/version.h is regenerated at each build; run as a script, it writes the header:
#   cmake -DSOURCE=DIR -DOUTPUT=FILE -DVERSION=X.Y.Z [-DDETENT_SOURCE_COMMIT=SHA] -P cmake/Version.cmake

# Sets OUT to the commit SOURCE was built from.
function(detent_source_commit source out)
  get_filename_component(source "${source}" REALPATH)
  find_package(Git QUIET)
  if(GIT_FOUND)
    # Only SOURCE's own repository: a tarball unpacked inside another checkout is not that checkout's commit.
    # safe.directory: another user's build of this checkout (`sudo make install`) still reads its commit.
    execute_process(COMMAND "${GIT_EXECUTABLE}" -c "safe.directory=${source}" -C "${source}"
                            rev-parse --show-toplevel HEAD
                    RESULT_VARIABLE code OUTPUT_VARIABLE lines ERROR_VARIABLE error OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT code EQUAL 0 AND EXISTS "${source}/.git")
      message(WARNING "git cannot read the checkout ${source}: ${error}")
    endif()
    if(code EQUAL 0)
      string(REPLACE "\n" ";" lines "${lines}")
      list(GET lines 0 top)
      list(GET lines 1 head)
      get_filename_component(top "${top}" REALPATH)
      if(top STREQUAL source AND head MATCHES "^[0-9a-f]+$")
        set(${out} "${head}" PARENT_SCOPE)
        return()
      endif()
    endif()
  endif()
  # .gitattributes marks the file export-subst, so `git archive` writes the commit into it.
  if(EXISTS "${source}/.git_archival.txt")
    file(STRINGS "${source}/.git_archival.txt" archival REGEX "^commit: [0-9a-f]+$")
    if(archival)
      string(REGEX REPLACE "^commit: " "" archival "${archival}")
      set(${out} "${archival}" PARENT_SCOPE)
      return()
    endif()
  endif()
  if(DETENT_SOURCE_COMMIT)
    if(NOT DETENT_SOURCE_COMMIT MATCHES "^[0-9a-f]+$")
      message(FATAL_ERROR "DETENT_SOURCE_COMMIT must be a hexadecimal commit, not '${DETENT_SOURCE_COMMIT}'")
    endif()
    set(${out} "${DETENT_SOURCE_COMMIT}" PARENT_SCOPE)
    return()
  endif()
  set(${out} "unknown" PARENT_SCOPE)
endfunction()

# Writes OUTPUT from version.h.in; an unchanged header keeps its timestamp, so nothing rebuilds.
function(detent_write_version_header source output version)
  detent_source_commit("${source}" commit)
  string(REPLACE "." ";" parts "${version}")
  list(GET parts 0 DETENT_VERSION_MAJOR)
  list(GET parts 1 DETENT_VERSION_MINOR)
  list(GET parts 2 DETENT_VERSION_PATCH)
  set(DETENT_VERSION_STRING "${version}")
  set(DETENT_COMMIT "${commit}")
  configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/version.h.in" "${output}" @ONLY)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE)
  detent_write_version_header("${SOURCE}" "${OUTPUT}" "${VERSION}")
  return()
endif()

if(NOT PROJECT_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
  message(FATAL_ERROR "project(detent VERSION MAJOR.MINOR.PATCH) is the release, not '${PROJECT_VERSION}'")
endif()
set(DETENT_SOURCE_COMMIT "" CACHE STRING "The source commit when neither git nor .git_archival.txt names one")
set(detent_version_include "${PROJECT_BINARY_DIR}/generated/include")
set(detent_version_header "${detent_version_include}/detent/version.h")
detent_write_version_header("${PROJECT_SOURCE_DIR}" "${detent_version_header}" "${PROJECT_VERSION}")
# Runs at every build, so a new commit reaches the header without a reconfigure.
add_custom_target(detent_version_header
  COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DOUTPUT=${detent_version_header}"
          "-DVERSION=${PROJECT_VERSION}" "-DDETENT_SOURCE_COMMIT=${DETENT_SOURCE_COMMIT}"
          "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}" -P "${CMAKE_CURRENT_LIST_FILE}"
  BYPRODUCTS "${detent_version_header}"
  VERBATIM)
add_library(detent_version INTERFACE)
target_include_directories(detent_version INTERFACE "$<BUILD_INTERFACE:${detent_version_include}>")
add_dependencies(detent_version detent_version_header)
add_library(detent::version ALIAS detent_version)
