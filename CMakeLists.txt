cmake_minimum_required(VERSION 3.25)
# Release version (semver, may carry a -alpha.N/-beta.N/-rc.N suffix). Bumped by
# .github/scripts/bump-version.sh together with packaging/; project() only takes the numeric part.
set(NEXTRAY_VERSION 0.1.1-alpha.1)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" NEXTRAY_VERSION_NUMERIC "${NEXTRAY_VERSION}")
project(nextray VERSION ${NEXTRAY_VERSION_NUMERIC} DESCRIPTION "NextDNS in the KDE Plasma system tray" LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # build/compile_commands.json, which clangd finds

include(GNUInstallDirs)
include(CheckIPOSupported)
check_ipo_supported(RESULT NEXTRAY_IPO LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets DBus Network)
qt_standard_project_setup()

add_compile_options(-Wall -Wextra -Wpedantic)

# Where the nextdns CLI keeps its configuration, and the programs the helper runs (by absolute path, as root).
set(NEXTRAY_NEXTDNS "/usr/bin/nextdns" CACHE FILEPATH "The nextdns CLI")
set(NEXTRAY_SYSTEMCTL "/usr/bin/systemctl" CACHE FILEPATH "systemctl")
set(NEXTRAY_CONFIG "/etc/nextdns.conf" CACHE FILEPATH "The nextdns configuration file")
set(NEXTRAY_HELPER_PATH "${CMAKE_INSTALL_FULL_LIBEXECDIR}/nextray/nextray-helper")

# What both programs build on: the helper's command line and what they know about the nextdns service.
set(NEXTRAY_COMMON common/helperprotocol.h common/nextdnsservice.h)

# Runs as root through pkexec: plain C++, no Qt, no exceptions.
add_executable(nextray-helper helper/main.cpp ${NEXTRAY_COMMON})
target_include_directories(nextray-helper PRIVATE common)
target_compile_options(nextray-helper PRIVATE -fno-exceptions -fno-rtti)
target_link_options(nextray-helper PRIVATE -Wl,--as-needed)
target_compile_definitions(nextray-helper PRIVATE
    NEXTRAY_NEXTDNS="${NEXTRAY_NEXTDNS}"
    NEXTRAY_SYSTEMCTL="${NEXTRAY_SYSTEMCTL}"
    NEXTRAY_CONFIG="${NEXTRAY_CONFIG}"
)

qt_add_executable(nextray
    src/app.cpp src/app.h
    src/autostart.cpp src/autostart.h
    src/connectiontest.cpp src/connectiontest.h
    src/icons.h
    src/main.cpp
    src/mainwindow.cpp src/mainwindow.h
    src/nextdns.cpp src/nextdns.h
    src/notifier.cpp src/notifier.h
    src/settings.cpp src/settings.h
    ${NEXTRAY_COMMON}
)
target_include_directories(nextray PRIVATE common)
qt_add_resources(nextray resources PREFIX / BASE data FILES
    data/icons/hicolor/scalable/apps/nextray.svg
    data/nextray-off.svg
)
target_link_libraries(nextray PRIVATE Qt6::Widgets Qt6::DBus Qt6::Network)
target_link_options(nextray PRIVATE -Wl,--as-needed)
target_compile_definitions(nextray PRIVATE
    NEXTRAY_VERSION="${NEXTRAY_VERSION}"
    NEXTRAY_HELPER_PATH="${NEXTRAY_HELPER_PATH}"
    NEXTRAY_CONFIG="${NEXTRAY_CONFIG}"
    # Where the package puts nextray. Only that binary manages the start-at-login entry, see applyAutostart() in src/autostart.cpp.
    NEXTRAY_INSTALLED_PATH="${CMAKE_INSTALL_FULL_BINDIR}/nextray"
    QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII
    QT_NO_URL_CAST_FROM_STRING
    QT_NO_KEYWORDS
    QT_NO_FOREACH
    QT_USE_QSTRINGBUILDER
)

if(NEXTRAY_IPO)
    set_target_properties(nextray nextray-helper PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

# pkexec only runs the helper from the path the polkit action names.
configure_file(data/io.github.almeidx.nextray.policy.in io.github.almeidx.nextray.policy @ONLY)

install(TARGETS nextray RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS nextray-helper RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/nextray)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.almeidx.nextray.policy DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions)
install(FILES data/nextray.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(DIRECTORY data/icons/hicolor/ DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor)

# The Debian package: cpack -G DEB in a build configured with -DCMAKE_INSTALL_PREFIX=/usr. The Arch and RPM packages
# are packaging/PKGBUILD and packaging/nextray.spec.
set(CPACK_PACKAGE_CONTACT "almeidx <github@almeidx.dev>")
# '~' sorts a prerelease before its release, as in the RPM.
string(REPLACE "-" "~" CPACK_DEBIAN_PACKAGE_VERSION "${NEXTRAY_VERSION}")
set(CPACK_DEBIAN_PACKAGE_RELEASE 1)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/almeidx/nextray")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
# dpkg-shlibdeps adds the libraries. nextdns is in the NextDNS repository; pkexec runs nextray-helper as root.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "nextdns, pkexec, polkitd, systemd, hicolor-icon-theme")
include(CPack)
