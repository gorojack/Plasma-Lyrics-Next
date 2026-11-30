qt_add_qml_module(lyricsnextplugin
    URI "com.github.gorojack.lyricsnext"
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/com/github/gorojack/lyricsnext"
    SOURCES
        lyricstypes.h
        translator.h
        translator.cpp
        lrcparser.h
        lrcparser.cpp
        mpriscontroller.h
        mpriscontroller.cpp
        lyricsmanager.h
        lyricsmanager.cpp
        providers/lyricsprovider.h
        providers/lyricsprovider.cpp
        providers/localfileprovider.h
        providers/localfileprovider.cpp
        providers/lrclibprovider.h
        providers/lrclibprovider.cpp
        providers/neteaseprovider.h
        providers/neteaseprovider.cpp
        providers/qqmusicprovider.h
        providers/qqmusicprovider.cpp
)

target_link_libraries(lyricsnextplugin PRIVATE
    Qt6::Core
    Qt6::DBus
    Qt6::Network
    Qt6::Qml
)

set_target_properties(lyricsnextpluginplugin PROPERTIES
    INSTALL_RPATH "$ORIGIN:$ORIGIN/../../../.."
)

set(PLASMOID_QML_PLUGIN_DIR "${CMAKE_INSTALL_DATADIR}/plasma/plasmoids/com.github.gorojack.lyricsnext/contents/ui/lyricsnext")

install(TARGETS lyricsnextplugin
    LIBRARY DESTINATION "${PLASMOID_QML_PLUGIN_DIR}"
)

install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/com/github/gorojack/lyricsnext/"
    DESTINATION "${PLASMOID_QML_PLUGIN_DIR}"
)
