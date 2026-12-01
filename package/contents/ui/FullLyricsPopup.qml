import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import "lyricsnext"

Item {
    id: root

    required property var mpris
    required property var lyricsManager
    required property var cfg

    implicitWidth: 380
    implicitHeight: 480

    function formatTime(ms) {
        if (ms <= 0) return "0:00";
        const totalSec = Math.floor(ms / 1000);
        const mins = Math.floor(totalSec / 60);
        const secs = totalSec % 60;
        return mins + ":" + (secs < 10 ? "0" + secs : secs);
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        spacing: Kirigami.Units.smallSpacing

        // Header: Album Art + Track Info + Player Switcher
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.mediumSpacing

            Rectangle {
                Layout.preferredWidth: 56
                Layout.preferredHeight: 56
                radius: 8
                color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
                clip: true

                Image {
                    id: popupArt
                    anchors.fill: parent
                    source: mpris.artUrl
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    visible: status === Image.Ready
                }

                Image {
                    anchors.centerIn: parent
                    width: 36
                    height: 36
                    source: Qt.resolvedUrl("../icons/logo.svg")
                    fillMode: Image.PreserveAspectFit
                    visible: !popupArt.visible
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                PlasmaComponents3.Label {
                    Layout.fillWidth: true
                    text: mpris.hasPlayer && mpris.title.length > 0 ? mpris.title : Translator.t("未在播放媒体", "No media playing")
                    font.bold: true
                    font.pointSize: Kirigami.Theme.defaultFont.pointSize + 1
                    elide: Text.ElideRight
                }

                PlasmaComponents3.Label {
                    Layout.fillWidth: true
                    text: [mpris.artist, mpris.album].filter(s => s && s.length > 0).join(" · ")
                    opacity: 0.75
                    elide: Text.ElideRight
                    visible: text.length > 0
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    visible: mpris.availablePlayers.length > 1

                    PlasmaComponents3.ComboBox {
                        id: playerCombo
                        Layout.fillWidth: true
                        model: mpris.availablePlayers
                        textRole: "identity"
                        valueRole: "service"
                        currentIndex: {
                            for (let i = 0; i < mpris.availablePlayers.length; ++i) {
                                if (mpris.availablePlayers[i].service === mpris.activePlayerService) return i;
                            }
                            return 0;
                        }
                        onActivated: (index) => {
                            if (index >= 0 && index < mpris.availablePlayers.length) {
                                mpris.preferredPlayer = mpris.availablePlayers[index].service;
                            }
                        }
                    }
                }
            }
        }

        // Playback Controls & Progress Slider
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            visible: mpris.hasPlayer

            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-backward"
                onClicked: mpris.previous()
            }
            PlasmaComponents3.ToolButton {
                icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                onClicked: mpris.playPause()
            }
            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-forward"
                onClicked: mpris.next()
            }

            PlasmaComponents3.Label {
                text: root.formatTime(mpris.positionMs)
                font.features: ({ "tnum": 1 })
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                opacity: 0.75
            }

            PlasmaComponents3.Slider {
                id: seekSlider
                Layout.fillWidth: true
                from: 0
                to: Math.max(1, mpris.durationMs)
                value: pressed ? value : mpris.positionMs
                enabled: mpris.durationMs > 0
                onMoved: mpris.seek(value)
            }

            PlasmaComponents3.Label {
                text: root.formatTime(mpris.durationMs)
                font.features: ({ "tnum": 1 })
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                opacity: 0.75
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        // Full Lyrics ListView
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: lyricsList
                anchors.fill: parent
                clip: true
                spacing: 8
                model: lyricsManager.lines
                visible: lyricsManager.lines.length > 0
                highlightMoveDuration: 250

                delegate: Item {
                    id: lineDelegate
                    width: lyricsList.width
                    height: delegateCol.implicitHeight + 8

                    required property int index
                    required property var modelData
                    readonly property bool isCurrent: lyricsManager.hasSyncedLyrics && (index === lyricsManager.currentLineIndex)

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        color: isCurrent
                            ? Qt.alpha(Kirigami.Theme.highlightColor, 0.16)
                            : (lineHover.hovered ? Qt.alpha(Kirigami.Theme.textColor, 0.06) : "transparent")
                    }

                    HoverHandler {
                        id: lineHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: lyricsManager.hasSyncedLyrics ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            if (lyricsManager.hasSyncedLyrics && modelData.timestampMs >= 0) {
                                mpris.seek(modelData.timestampMs);
                            }
                        }
                    }

                    ColumnLayout {
                        id: delegateCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 6
                        spacing: 2

                        PlasmaComponents3.Label {
                            Layout.fillWidth: true
                            text: modelData.text && modelData.text.length > 0 ? modelData.text : "♪"
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                            font.bold: isCurrent
                            font.pointSize: isCurrent
                                ? Kirigami.Theme.defaultFont.pointSize + 2
                                : Kirigami.Theme.defaultFont.pointSize
                            color: isCurrent ? Kirigami.Theme.highlightColor : Kirigami.Theme.textColor
                            opacity: isCurrent ? 1.0 : 0.72
                        }

                        PlasmaComponents3.Label {
                            Layout.fillWidth: true
                            visible: cfg.showTranslation && modelData.translation && modelData.translation.length > 0
                            text: modelData.translation || ""
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: isCurrent ? 0.9 : 0.55
                        }
                    }
                }

                Connections {
                    target: lyricsManager
                    function onCurrentLineChanged() {
                        if (lyricsManager.currentLineIndex >= 0 && lyricsManager.currentLineIndex < lyricsList.count) {
                            lyricsList.positionViewAtIndex(lyricsManager.currentLineIndex, ListView.Center);
                        }
                    }
                }
            }

            // Empty / Loading / Error state
            Kirigami.PlaceholderMessage {
                anchors.centerIn: parent
                width: parent.width - 32
                visible: lyricsManager.lines.length === 0
                icon.name: lyricsManager.status === "Loading" ? "view-refresh" : "view-media-lyrics"
                text: {
                    if (!mpris.hasPlayer) return Translator.t("当前没有检测到活跃媒体播放器", "No active media player detected");
                    if (lyricsManager.status === "Loading") return Translator.t("正在搜索歌词...", "Searching for lyrics...");
                    if (lyricsManager.status === "Instrumental") return Translator.t("纯音乐，无歌词", "Instrumental track");
                    return Translator.t("未找到匹配歌词", "No matching lyrics found");
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        // Footer: Provider switcher + Offset adjustment
        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            PlasmaComponents3.ComboBox {
                id: providerCombo
                Layout.preferredWidth: 120
                model: lyricsManager.availableProviders
                textRole: "name"
                valueRole: "id"
                currentIndex: {
                    for (let i = 0; i < lyricsManager.availableProviders.length; ++i) {
                        if (lyricsManager.availableProviders[i].id === lyricsManager.activeProviderId) return i;
                    }
                    return 0;
                }
                onActivated: (index) => {
                    if (index >= 0 && index < lyricsManager.availableProviders.length) {
                        lyricsManager.searchWithProvider(lyricsManager.availableProviders[index].id);
                    }
                }
            }

            PlasmaComponents3.ToolButton {
                icon.name: "view-refresh"
                PlasmaComponents3.ToolTip.text: Translator.t("重新搜索歌词", "Retry lyrics search")
                PlasmaComponents3.ToolTip.visible: hovered
                onClicked: lyricsManager.retrySearch()
            }

            Item { Layout.fillWidth: true }

            PlasmaComponents3.ToolButton {
                text: "-" + (cfg.offsetStepMs / 1000).toFixed(1) + "s"
                onClicked: lyricsManager.adjustOffset(-cfg.offsetStepMs)
            }

            PlasmaComponents3.Label {
                text: (lyricsManager.offsetMs >= 0 ? "+" : "") + (lyricsManager.offsetMs / 1000).toFixed(1) + "s"
                font.features: ({ "tnum": 1 })
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                MouseArea {
                    anchors.fill: parent
                    onDoubleClicked: lyricsManager.resetOffset()
                }
            }

            PlasmaComponents3.ToolButton {
                text: "+" + (cfg.offsetStepMs / 1000).toFixed(1) + "s"
                onClicked: lyricsManager.adjustOffset(cfg.offsetStepMs)
            }
        }
    }
}
