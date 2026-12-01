import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import "lyricsnext"

PlasmoidItem {
    id: root

    preferredRepresentation: compactRepresentation

    readonly property bool isMediaIdle: !mprisController.hasPlayer
        || mprisController.playbackStatus === "Stopped"
        || (mprisController.title.length === 0 && !mprisController.isPlaying)

    Plasmoid.status: (isMediaIdle && Plasmoid.configuration.idleBehavior === "hide")
        ? PlasmaCore.Types.HiddenStatus
        : PlasmaCore.Types.ActiveStatus

    toolTipMainText: Plasmoid.formFactor === PlasmaCore.Types.Planar
        ? ""
        : (mprisController.hasPlayer && mprisController.title.length > 0 ? mprisController.title : "")
    toolTipSubText: ""

    Binding {
        target: Translator
        property: "languageMode"
        value: Plasmoid.configuration.language
    }

    MprisController {
        id: mprisController
        ignoredPlayers: Plasmoid.configuration.ignoredPlayers
            .split(",")
            .map(s => s.trim())
            .filter(s => s.length > 0)
    }

    LyricsManager {
        id: lyricsManagerObj
        mprisController: mprisController
        cacheEnabled: Plasmoid.configuration.cacheEnabled
        globalOffsetMs: Plasmoid.configuration.globalOffsetMs
        providerOrder: Plasmoid.configuration.providerOrder
            .split(",")
            .map(s => s.trim())
            .filter(s => s.length > 0)
    }

    compactRepresentation: PanelWidget {
        mpris: mprisController
        lyricsManager: lyricsManagerObj
        cfg: Plasmoid.configuration
        onTogglePopupRequested: root.expanded = !root.expanded
    }

    fullRepresentation: FullLyricsPopup {
        mpris: mprisController
        lyricsManager: lyricsManagerObj
        cfg: Plasmoid.configuration
    }
}
