cmake_minimum_required(VERSION 3.16)
project(fcitx5-clipboardhistory VERSION 1.0.0 LANGUAGES CXX)

find_package(Fcitx5Core 5.0.0 REQUIRED)
find_package(Fcitx5Utils 5.0.0 REQUIRED)
find_package(Fcitx5Module REQUIRED COMPONENTS Clipboard)

include("${FCITX_INSTALL_CMAKECONFIG_DIR}/Fcitx5Utils/Fcitx5CompilerSettings.cmake")

add_subdirectory(src)
