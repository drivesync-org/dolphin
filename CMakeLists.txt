cmake_minimum_required(VERSION 3.22)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" DRIVESYNC_VERSION LIMIT_COUNT 1)
string(REGEX MATCH "^[0-9]+[.][0-9]+[.][0-9]+" DRIVESYNC_NUMERIC_VERSION "${DRIVESYNC_VERSION}")
project(drivesync-dolphin VERSION "${DRIVESYNC_NUMERIC_VERSION}" LANGUAGES CXX)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH "${ECM_MODULE_PATH}")
include(KDEInstallDirs6)
find_package(Qt6 REQUIRED COMPONENTS DBus Gui Widgets)
find_package(KF6KIO REQUIRED)
find_package(KF6CoreAddons REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

add_library(drivesyncoverlay MODULE overlay.cpp)
target_link_libraries(drivesyncoverlay PRIVATE KF6::KIOCore Qt6::DBus Qt6::Gui)
add_library(drivesyncactions MODULE actions.cpp)
target_link_libraries(drivesyncactions PRIVATE KF6::KIOWidgets KF6::CoreAddons Qt6::DBus Qt6::Widgets)
set_target_properties(drivesyncoverlay drivesyncactions PROPERTIES PREFIX "")
install(TARGETS drivesyncoverlay DESTINATION "${KDE_INSTALL_PLUGINDIR}/kf6/overlayicon")
install(TARGETS drivesyncactions DESTINATION "${KDE_INSTALL_PLUGINDIR}/kf6/kfileitemaction")

option(BUILD_TESTING "Run integration tests on a private D-Bus" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
    add_executable(drivesynctest test.cpp)
    target_link_libraries(drivesynctest PRIVATE KF6::KIOWidgets KF6::CoreAddons Qt6::DBus Qt6::Widgets)
    add_test(NAME integration COMMAND "${DBUS_RUN_SESSION}" -- "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/mock.py" $<TARGET_FILE:drivesynctest>
        $<TARGET_FILE:drivesyncoverlay> $<TARGET_FILE:drivesyncactions>)
    set_tests_properties(integration PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 15)
endif()

foreach(status remote download syncing)
    foreach(size 8 16 22)
        install(FILES icons/${status}-${size}.svg
            DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/${size}x${size}/emblems"
            RENAME emblem-drivesync-${status}.svg)
    endforeach()
    install(FILES icons/${status}-22.svg DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/scalable/emblems"
        RENAME emblem-drivesync-${status}.svg)
endforeach()

foreach(provider dropbox google onedrive)
    install(FILES icons/${provider}.svg DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/scalable/places"
        RENAME drivesync-folder-${provider}.svg)
endforeach()

# Isolate Dolphin's private model API from the portable KIO plugins.
set(DOLPHIN_SOURCE_DIR "" CACHE PATH "Dolphin 26.12.0 source tree for centered logos")
if(DOLPHIN_SOURCE_DIR)
    file(READ "${DOLPHIN_SOURCE_DIR}/CMakeLists.txt" dolphin_project)
    if(NOT dolphin_project MATCHES "RELEASE_SERVICE_VERSION_MAJOR \"26\""
       OR NOT dolphin_project MATCHES "RELEASE_SERVICE_VERSION_MINOR \"12\""
       OR NOT dolphin_project MATCHES "RELEASE_SERVICE_VERSION_MICRO \"0\"")
        message(FATAL_ERROR "Centered logos require Dolphin 26.12.0 headers")
    endif()
    find_package(KF6I18n REQUIRED)
    find_file(DOLPHIN_PRIVATE_LIBRARY NAMES libdolphinprivate.so.26.12.0
        PATHS "${KDE_INSTALL_FULL_LIBDIR}" "/usr/lib64" "/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}" REQUIRED)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/dolphin_export.h" "#define DOLPHIN_EXPORT Q_DECL_IMPORT\n")
    add_library(drivesyncfolders MODULE folders.cpp)
    target_compile_features(drivesyncfolders PRIVATE cxx_std_20)
    target_include_directories(drivesyncfolders PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${DOLPHIN_SOURCE_DIR}/src")
    target_link_libraries(drivesyncfolders PRIVATE "${DOLPHIN_PRIVATE_LIBRARY}" KF6::KIOCore KF6::I18n Qt6::Widgets)
    set_target_properties(drivesyncfolders PROPERTIES PREFIX "" OUTPUT_NAME "folders-26.12.0")
    install(TARGETS drivesyncfolders DESTINATION "${KDE_INSTALL_PLUGINDIR}/drivesync")
endif()

install(FILES data/com.rtosta.DriveSync.Dolphin.metainfo.xml DESTINATION "${KDE_INSTALL_METAINFODIR}")
install(FILES data/icons/hicolor/scalable/apps/com.rtosta.DriveSync.Dolphin.svg DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps")
