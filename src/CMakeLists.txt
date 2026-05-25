add_library(clipboardhistory SHARED
    clipboardhistory.cpp
    clipboardentry.h
)

target_link_libraries(clipboardhistory PRIVATE
    Fcitx5::Core
    Fcitx5::Utils
    Fcitx5::Module::Clipboard)

if(ENABLE_X11)
    target_sources(clipboardhistory PRIVATE xcbclipboard.cpp xcbclipboard.h)
    target_link_libraries(clipboardhistory PRIVATE
        Fcitx5::Module::XCB
        PkgConfig::XCB
        PkgConfig::XCB_EWMH)
    if(XCB_EWMH_INCLUDE_DIRS)
        target_include_directories(clipboardhistory SYSTEM PRIVATE
            ${XCB_EWMH_INCLUDE_DIRS})
    endif()
    target_compile_definitions(clipboardhistory PRIVATE ENABLE_X11=1)
endif()

set_target_properties(clipboardhistory PROPERTIES PREFIX "")

configure_file(clipboardhistory-addon.conf.in.in clipboardhistory.conf @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/clipboardhistory.conf"
        DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")

install(TARGETS clipboardhistory DESTINATION "${FCITX_INSTALL_LIBDIR}/fcitx5")
