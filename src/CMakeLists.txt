add_library(clipboardhistory SHARED
    clipboardhistory.cpp
    clipboardentry.h
)

target_link_libraries(clipboardhistory PRIVATE
    Fcitx5::Core
    Fcitx5::Utils
    Fcitx5::Module::Clipboard)

set_target_properties(clipboardhistory PROPERTIES PREFIX "")

configure_file(clipboardhistory-addon.conf.in.in clipboardhistory.conf @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/clipboardhistory.conf"
        DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")

install(TARGETS clipboardhistory DESTINATION "${FCITX_INSTALL_LIBDIR}/fcitx5")
