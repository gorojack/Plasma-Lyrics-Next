cmake_minimum_required(VERSION 3.20)

project(plasma-lyrics-next VERSION 0.1.1 LANGUAGES CXX)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Default install prefix in user directory" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)
include(CTest)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    DBus
    Network
    Qml
    Quick
)

qt_standard_project_setup(REQUIRES 6.5)

if(NOT DEFINED KDE_INSTALL_QMLDIR)
    set(KDE_INSTALL_QMLDIR "${CMAKE_INSTALL_LIBDIR}/qt6/qml")
endif()

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/package/"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/plasma/plasmoids/com.github.gorojack.lyricsnext"
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/assets/logo.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    RENAME "com.github.gorojack.lyricsnext.svg"
)

add_subdirectory(src)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
