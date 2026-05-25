cmake_minimum_required(VERSION 3.16)
project(fcitx5-clipboardhistory VERSION 1.0.0 LANGUAGES CXX)

find_package(Fcitx5Core 5.0.0 REQUIRED)
find_package(Fcitx5Utils 5.0.0 REQUIRED)
find_package(PkgConfig REQUIRED)

include("${FCITX_INSTALL_CMAKECONFIG_DIR}/Fcitx5Utils/Fcitx5CompilerSettings.cmake")

option(ENABLE_X11 "Build X11 clipboard monitoring via xcb module" ON)

find_package(Fcitx5Module REQUIRED COMPONENTS Clipboard)

if(ENABLE_X11)
    find_package(Fcitx5Module REQUIRED COMPONENTS XCB)
    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)
    pkg_check_modules(XCB_EWMH REQUIRED IMPORTED_TARGET xcb-ewmh)
endif()

add_subdirectory(src)
