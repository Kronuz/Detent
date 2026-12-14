# CPack settings of the portable RPM (docs/design/release-candidate.md D11). packaging/rpm/build.sh
# passes this file as CMAKE_PROJECT_INCLUDE, so the build changes no CMake file. CMake includes it
# after every project() call; the guard keeps the first, Detent's own.
include_guard(GLOBAL)
if(NOT PROJECT_NAME STREQUAL "detent")
  message(FATAL_ERROR "packaging/rpm/cpack.cmake is Detent's project include, not ${PROJECT_NAME}'s")
endif()
include(GNUInstallDirs)
set(detent_rpm "${CMAKE_CURRENT_LIST_DIR}")

# The units in /usr/lib/systemd/system, their binaries at this prefix's bindir (/usr/bin).
foreach(name agent authority relay)
  file(READ "${PROJECT_SOURCE_DIR}/packaging/systemd/detent-${name}.service" unit)
  string(REPLACE "/usr/local/bin/" "${CMAKE_INSTALL_FULL_BINDIR}/" unit "${unit}")
  file(WRITE "${PROJECT_BINARY_DIR}/rpm/detent-${name}.service" "${unit}")
  install(FILES "${PROJECT_BINARY_DIR}/rpm/detent-${name}.service" DESTINATION lib/systemd/system)
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/packaging/systemd/detent-agent.service"
  "${PROJECT_SOURCE_DIR}/packaging/systemd/detent-authority.service"
  "${PROJECT_SOURCE_DIR}/packaging/systemd/detent-relay.service")

# The agent's public configuration, and samples of the authority's and the relay's.
install(FILES "${detent_rpm}/config/detent-agent.json" "${detent_rpm}/config/detent-authority.json.sample"
  "${detent_rpm}/config/detent-relay.json.sample" DESTINATION /etc/detent)

if(PROJECT_VERSION)
  set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
else()
  # rpm.yml's release job refuses a file whose version is not the tag's.
  message(WARNING "project(detent) names no VERSION: the RPM is version 0.0.0")
  set(CPACK_PACKAGE_VERSION "0.0.0")
endif()
set(CPACK_GENERATOR RPM)
set(CPACK_PACKAGE_NAME detent)
set(CPACK_PACKAGE_VENDOR "Germán Méndez Bravo")
set(CPACK_PACKAGE_CONTACT "Germán Méndez Bravo <german.mb@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Runtime knobs: feature flags, kill switches and live settings")
set(CPACK_PACKAGE_DESCRIPTION "Detent delivers runtime knobs from a durable authority to every host: \
detent-authority (the authority), detent-relay (a mirroring relay), detent-agent (the host's agent) \
and detent (the shell reader), with their systemd units.")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_RPM_PACKAGE_RELEASE 1)
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE MIT)
set(CPACK_RPM_PACKAGE_GROUP "System Environment/Daemons")
set(CPACK_RPM_PACKAGE_URL "https://kronuz.com/Detent/")
set(CPACK_RPM_COMPRESSION_TYPE xz)
set(CPACK_RPM_PACKAGE_REQUIRES_PRE "/usr/sbin/useradd, /usr/sbin/groupadd")
set(CPACK_RPM_PRE_INSTALL_SCRIPT_FILE "${detent_rpm}/scriptlets/pre.sh")
set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE "${detent_rpm}/scriptlets/post.sh")
set(CPACK_RPM_PRE_UNINSTALL_SCRIPT_FILE "${detent_rpm}/scriptlets/preun.sh")
set(CPACK_RPM_POST_UNINSTALL_SCRIPT_FILE "${detent_rpm}/scriptlets/postun.sh")
# The file permissions table's owners and modes; an edited configuration survives an upgrade.
set(CPACK_RPM_USER_FILELIST
  "%dir %attr(0755,root,root) /etc/detent"
  "%config(noreplace) %attr(0644,root,root) /etc/detent/detent-agent.json"
  "%config(noreplace) %attr(0640,root,detent) /etc/detent/detent-authority.json.sample"
  "%config(noreplace) %attr(0640,root,detent) /etc/detent/detent-relay.json.sample")
# Directories the distribution owns.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/lib/systemd /usr/lib/systemd/system)
include(CPack)
