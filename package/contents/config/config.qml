import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    readonly property bool isZh: Qt.locale().name.toLowerCase().startsWith("zh")

    ConfigCategory {
        name: isZh ? "外观与显示" : "Appearance & Display"
        icon: "preferences-desktop-theme"
        source: "configAppearance.qml"
    }
    ConfigCategory {
        name: isZh ? "歌词源与缓存" : "Lyrics Sources & Cache"
        icon: "network-server"
        source: "configSources.qml"
    }
    ConfigCategory {
        name: isZh ? "行为与交互" : "Behavior & Interaction"
        icon: "preferences-desktop-mouse"
        source: "configBehavior.qml"
    }
}
