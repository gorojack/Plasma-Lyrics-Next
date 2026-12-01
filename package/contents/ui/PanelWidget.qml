import QtQuick
import QtQuick.Effects
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import "lyricsnext"

Item {
    id: root

    required property var mpris
    required property var lyricsManager
    required property var cfg
    signal togglePopupRequested()

    Text {
        id: systemFontProbe
        visible: false
        font: Kirigami.Theme.defaultFont
        text: "Ag"
    }

    readonly property bool isHovered: hoverHandler.hovered
    readonly property color resolvedLyricsColor: cfg.useThemeColors ? Kirigami.Theme.textColor : cfg.lyricsColor
    readonly property color resolvedTransColor: cfg.useThemeColors ? Kirigami.Theme.disabledTextColor : cfg.translationColor
    readonly property color resolvedInfoColor: cfg.useThemeColors ? Kirigami.Theme.disabledTextColor : cfg.trackInfoColor
    readonly property string resolvedFontFamily: cfg.useSystemFont ? Kirigami.Theme.defaultFont.family : cfg.lyricsFontFamily
    readonly property int resolvedSystemPx: Math.max(10, systemFontProbe.fontInfo.pixelSize)
    readonly property int resolvedLyricsPx: cfg.useSystemFont ? resolvedSystemPx : cfg.lyricsFontSize
    readonly property int resolvedTransPx: cfg.useSystemFont ? Math.max(9, resolvedSystemPx - 1) : cfg.translationFontSize
    readonly property int resolvedInfoPx: cfg.useSystemFont ? resolvedSystemPx : cfg.trackInfoFontSize
    readonly property int resolvedAlignment: {
        if (cfg.textAlignment === "center") return Text.AlignHCenter;
        if (cfg.textAlignment === "right") return Text.AlignRight;
        return Text.AlignLeft;
    }

    function formatTime(ms) {
        if (ms <= 0) return "0:00";
        const totalSec = Math.floor(ms / 1000);
        const mins = Math.floor(totalSec / 60);
        const secs = totalSec % 60;
        return mins + ":" + (secs < 10 ? "0" + secs : secs);
    }

    readonly property string primaryLyricDisplay: {
        if (!mpris.hasPlayer) return "";
        if (lyricsManager.status === "Loading") return Translator.t("正在获取歌词...", "Fetching lyrics...");
        if (lyricsManager.status === "Instrumental") return Translator.t("纯音乐，请欣赏", "Instrumental");
        if (lyricsManager.hasSyncedLyrics) {
            return lyricsManager.currentLineText.length > 0
                ? lyricsManager.currentLineText
                : (mpris.title.length > 0 ? mpris.title : "♪ ♪ ♪");
        }
        if (lyricsManager.status === "Plain" && lyricsManager.lines.length > 0) {
            return lyricsManager.lines[0].text;
        }
        return mpris.title.length > 0 ? mpris.title : Translator.t("暂无歌词", "No lyrics");
    }

    readonly property string secondaryLyricDisplay: {
        if (!mpris.hasPlayer || !lyricsManager.hasSyncedLyrics) return "";
        if ((cfg.lyricsDisplayMode === "bilingual" || cfg.lyricsDisplayMode === "inlineBilingual") && cfg.showTranslation) {
            return lyricsManager.currentTranslation;
        }
        if (cfg.lyricsDisplayMode === "nextLine") {
            return lyricsManager.nextLineText;
        }
        return "";
    }

    readonly property bool isMediaIdle: !mpris.hasPlayer
        || mpris.playbackStatus === "Stopped"
        || (mpris.title.length === 0 && !mpris.isPlaying)
    readonly property bool shouldHideWidget: cfg.idleBehavior === "hide" && isMediaIdle
    readonly property bool hasDisplayableLyrics: mpris.hasPlayer && (
        lyricsManager.hasSyncedLyrics
        || (lyricsManager.status === "Plain" && lyricsManager.lines.length > 0)
        || lyricsManager.status === "Instrumental"
        || lyricsManager.status === "Loading"
    )

    readonly property bool isTallLayout: height >= 90

    visible: !shouldHideWidget
    enabled: !shouldHideWidget
    opacity: shouldHideWidget ? 0.0 : 1.0
    clip: true
    implicitWidth: shouldHideWidget
        ? 0
        : (isTallLayout
            ? 280
            : (cfg.panelFixedWidth
                ? cfg.panelMaxWidth
                : Math.min(cfg.panelMaxWidth, mainRow.implicitWidth + 16)))
    implicitHeight: isTallLayout ? 320 : Math.max(28, mainRow.implicitHeight + 4)

    Layout.preferredWidth: shouldHideWidget ? 0 : implicitWidth
    Layout.maximumWidth: shouldHideWidget ? 0 : (isTallLayout ? Number.POSITIVE_INFINITY : cfg.panelMaxWidth)
    Layout.minimumWidth: shouldHideWidget ? 0 : (cfg.panelFixedWidth && !isTallLayout ? cfg.panelMaxWidth : 28)
    Layout.fillHeight: true

    // Background styling
    Rectangle {
        id: bgRect
        anchors.fill: parent
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        radius: 6
        visible: cfg.backgroundStyle !== "transparent"
        color: {
            if (cfg.backgroundStyle === "accent") {
                return Qt.alpha(Kirigami.Theme.highlightColor, cfg.backgroundOpacity);
            }
            return Qt.alpha(Kirigami.Theme.backgroundColor, cfg.backgroundOpacity);
        }
        border.width: cfg.backgroundStyle === "card" ? 1 : 0
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.12)
    }

    HoverHandler {
        id: hoverHandler
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.LeftButton) {
                if (cfg.leftClickAction === "playPause") {
                    mpris.playPause();
                } else {
                    root.togglePopupRequested();
                }
            } else if (mouse.button === Qt.MiddleButton) {
                if (cfg.middleClickAction === "playPause") {
                    mpris.playPause();
                } else if (cfg.middleClickAction === "next") {
                    mpris.next();
                }
            }
        }
        onWheel: (wheel) => {
            if (cfg.wheelAction === "offset") {
                const delta = wheel.angleDelta.y > 0 ? cfg.offsetStepMs : -cfg.offsetStepMs;
                lyricsManager.adjustOffset(delta);
            } else if (cfg.wheelAction === "seek") {
                const step = wheel.angleDelta.y > 0 ? 5000 : -5000;
                mpris.seek(mpris.positionMs + step);
            }
        }
    }

    // Idle icon-only fallback when no player is active
    RowLayout {
        anchors.centerIn: parent
        visible: !mpris.hasPlayer && cfg.idleBehavior === "icon"
        spacing: 4

        Image {
            source: Qt.resolvedUrl("../icons/logo.svg")
            fillMode: Image.PreserveAspectFit
            Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
            Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
        }
    }

    RowLayout {
        id: mainRow
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: cfg.elementSpacing
        clip: true
        visible: !root.isTallLayout && (mpris.hasPlayer || cfg.idleBehavior === "keep")

        // 1. Album Art Slot
        Item {
            id: albumArtSlot
            visible: cfg.showAlbumArt
            Layout.preferredWidth: Math.min(36, Math.max(22, root.height - 8))
            Layout.preferredHeight: Layout.preferredWidth
            Layout.alignment: Qt.AlignVCenter

            Rectangle {
                anchors.fill: parent
                radius: cfg.albumArtShape === "circle" ? width / 2 : 5
                color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
                visible: artImage.status !== Image.Ready

                Image {
                    anchors.centerIn: parent
                    width: parent.width * 0.72
                    height: width
                    source: Qt.resolvedUrl("../icons/logo.svg")
                    fillMode: Image.PreserveAspectFit
                }
            }

            Image {
                id: artImage
                anchors.fill: parent
                source: mpris.artUrl
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                visible: false
            }

            Rectangle {
                id: artMaskSource
                anchors.fill: parent
                radius: cfg.albumArtShape === "circle" ? width / 2 : 5
                color: "#ffffff"
                visible: false
                layer.enabled: true
            }

            MultiEffect {
                anchors.fill: parent
                source: artImage
                maskEnabled: true
                maskSource: artMaskSource
                maskThresholdMin: 0.5
                maskSpreadAtMin: 1.0
                visible: artImage.status === Image.Ready

                RotationAnimator on rotation {
                    from: 0
                    to: 360
                    duration: 12000
                    loops: Animation.Infinite
                    running: cfg.rotateAlbumArt && cfg.albumArtShape === "circle" && mpris.isPlaying && artImage.status === Image.Ready
                }
            }
        }

        // 2. Track Info Slot (Title & Artist)
        Item {
            id: trackInfoSlot
            visible: (cfg.showTrackTitle || cfg.showArtist) && (mpris.title.length > 0 || mpris.artist.length > 0)
            Layout.alignment: Qt.AlignVCenter
            Layout.minimumWidth: 0
            Layout.preferredWidth: Math.min(96, trackInfoCol.implicitWidth)
            Layout.maximumWidth: Math.min(100, Math.max(0, mainRow.width - (albumArtSlot.visible ? albumArtSlot.width + mainRow.spacing : 0)))
            Layout.maximumHeight: Math.max(18, root.height - (cfg.showProgressBar ? 6 : 2))
            Layout.preferredHeight: Layout.maximumHeight
            clip: true

            readonly property bool isStackedTwoLines: cfg.trackInfoLayout === "stacked"
                && cfg.showTrackTitle && mpris.title.length > 0
                && cfg.showArtist && mpris.artist.length > 0

            ColumnLayout {
                id: trackInfoCol
                anchors.fill: parent
                spacing: 0

                MarqueeText {
                    visible: cfg.trackInfoLayout === "inline"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: {
                        const parts = [];
                        if (cfg.showTrackTitle && mpris.title.length > 0) parts.push(mpris.title);
                        if (cfg.showArtist && mpris.artist.length > 0) parts.push(mpris.artist);
                        return parts.join(" - ");
                    }
                    font.family: root.resolvedFontFamily
                    font.pixelSize: root.resolvedInfoPx
                    color: root.resolvedInfoColor
                    horizontalAlignment: root.resolvedAlignment
                    marqueeEnabled: cfg.marqueeEnabled
                    marqueeSpeed: cfg.marqueeSpeed
                }

                    MarqueeText {
                        visible: cfg.trackInfoLayout === "stacked" && cfg.showTrackTitle && mpris.title.length > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: trackInfoSlot.isStackedTwoLines ? parent.height * 0.54 : parent.height
                        text: mpris.title
                        font.family: root.resolvedFontFamily
                        font.pixelSize: root.resolvedInfoPx
                        font.bold: true
                        color: root.resolvedLyricsColor
                        horizontalAlignment: root.resolvedAlignment
                        marqueeEnabled: cfg.marqueeEnabled
                        marqueeSpeed: cfg.marqueeSpeed
                        allowVerticalFit: trackInfoSlot.isStackedTwoLines
                    }

                    MarqueeText {
                        visible: cfg.trackInfoLayout === "stacked" && cfg.showArtist && mpris.artist.length > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: trackInfoSlot.isStackedTwoLines ? parent.height * 0.46 : parent.height
                        text: mpris.artist
                        font.family: root.resolvedFontFamily
                        font.pixelSize: Math.max(8, root.resolvedInfoPx - 1)
                        color: root.resolvedInfoColor
                        horizontalAlignment: root.resolvedAlignment
                        marqueeEnabled: cfg.marqueeEnabled
                        marqueeSpeed: cfg.marqueeSpeed
                        allowVerticalFit: trackInfoSlot.isStackedTwoLines
                    }
            }
        }

        // 3. Playback Controls Slot (only inline when set to "always")
        RowLayout {
            id: controlsSlot
            spacing: 2
            Layout.alignment: Qt.AlignVCenter
            visible: mpris.hasPlayer && cfg.showControls === "always"

            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-backward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 24
                implicitHeight: 24
                onClicked: mpris.previous()
            }
            PlasmaComponents3.ToolButton {
                icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 26
                implicitHeight: 26
                onClicked: mpris.playPause()
            }
            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-forward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 24
                implicitHeight: 24
                onClicked: mpris.next()
            }
        }

        // 4. Lyrics & Translation Slot
        Item {
            id: lyricsSlot
            visible: cfg.showLyrics && (!cfg.hideWhenNoLyrics || root.hasDisplayableLyrics)
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredWidth: lyricsCol.implicitWidth
            Layout.maximumHeight: Math.max(20, root.height - 2)
            Layout.preferredHeight: Layout.maximumHeight
            Layout.alignment: Qt.AlignVCenter
            clip: true

            readonly property bool isInlineBilingual: cfg.lyricsDisplayMode === "inlineBilingual" && root.secondaryLyricDisplay.length > 0
            readonly property bool isStackedMode: (cfg.lyricsDisplayMode === "bilingual" || cfg.lyricsDisplayMode === "nextLine") && root.secondaryLyricDisplay.length > 0

            ColumnLayout {
                id: lyricsCol
                anchors.fill: parent
                spacing: 0

                MarqueeText {
                    id: primaryLyricItem
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: lyricsSlot.isStackedMode ? parent.height * 0.54 : parent.height
                    text: root.primaryLyricDisplay
                    suffixText: lyricsSlot.isInlineBilingual ? root.secondaryLyricDisplay : ""
                    suffixColor: root.resolvedTransColor
                    font.family: root.resolvedFontFamily
                    font.pixelSize: root.resolvedLyricsPx
                    font.bold: cfg.lyricsBold
                    color: root.resolvedLyricsColor
                    highlightColor: Kirigami.Theme.highlightColor
                    horizontalAlignment: root.resolvedAlignment
                    marqueeEnabled: cfg.marqueeEnabled
                    marqueeSpeed: cfg.marqueeSpeed
                    karaokeEnabled: cfg.karaokeHighlight && lyricsManager.hasSyncedLyrics
                    progress: lyricsManager.lineProgress
                    hasWordLyrics: lyricsManager.hasWordLyrics
                    wordPrefixText: lyricsManager.wordPrefixText
                    activeWordText: lyricsManager.activeWordText
                    activeWordProgress: lyricsManager.activeWordProgress
                    allowVerticalFit: lyricsSlot.isStackedMode

                    Behavior on text {
                        enabled: cfg.lyricsTransitionEffect !== "none"
                        SequentialAnimation {
                            NumberAnimation {
                                target: primaryLyricItem
                                property: "opacity"
                                from: 1.0
                                to: 0.35
                                duration: 45
                            }
                            NumberAnimation {
                                target: primaryLyricItem
                                property: "opacity"
                                from: 0.35
                                to: 1.0
                                duration: 75
                            }
                        }
                    }
                }

                MarqueeText {
                    id: secondaryLyricItem
                    visible: lyricsSlot.isStackedMode
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: parent.height * 0.46
                    text: root.secondaryLyricDisplay
                    font.family: root.resolvedFontFamily
                    font.pixelSize: root.resolvedTransPx
                    color: root.resolvedTransColor
                    horizontalAlignment: root.resolvedAlignment
                    marqueeEnabled: cfg.marqueeEnabled
                    marqueeSpeed: cfg.marqueeSpeed
                    allowVerticalFit: true
                }
            }
        }

        // 5. Duration Text Slot
        PlasmaComponents3.Label {
            id: durationSlot
            visible: cfg.showDuration && mpris.hasPlayer && mpris.durationMs > 0
            Layout.alignment: Qt.AlignVCenter
            text: root.formatTime(mpris.positionMs) + " / " + root.formatTime(mpris.durationMs)
            font.family: root.resolvedFontFamily
            font.pixelSize: root.resolvedInfoPx
            font.features: ({ "tnum": 1 })
            color: root.resolvedInfoColor
        }
    }

    // Desktop / Tall adaptive vertical layout
    ColumnLayout {
        id: desktopCol
        anchors.fill: parent
        anchors.margins: 10
        spacing: Math.max(6, cfg.elementSpacing)
        visible: root.isTallLayout && (mpris.hasPlayer || cfg.idleBehavior === "keep")

        readonly property bool isNarrowControls: root.width < 260

        // 1. Top: Album Art + Track Info (+ Inline/Hover Controls)
        Item {
            id: desktopHeaderArea
            Layout.fillWidth: true
            implicitHeight: desktopTopRow.implicitHeight
            visible: cfg.showAlbumArt
                || ((cfg.showTrackTitle || cfg.showArtist) && (mpris.title.length > 0 || mpris.artist.length > 0))
                || (mpris.hasPlayer && cfg.showControls === "always" && !desktopCol.isNarrowControls)

            RowLayout {
                id: desktopTopRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10
                opacity: desktopHoverControls.opacity > 0.1 ? (1.0 - desktopHoverControls.opacity * 0.75) : 1.0

                Item {
                    visible: cfg.showAlbumArt
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    Layout.alignment: Qt.AlignVCenter

                    Rectangle {
                        anchors.fill: parent
                        radius: cfg.albumArtShape === "circle" ? width / 2 : 8
                        color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
                        visible: desktopArtImage.status !== Image.Ready

                        Image {
                            anchors.centerIn: parent
                            width: parent.width * 0.72
                            height: width
                            source: Qt.resolvedUrl("../icons/logo.svg")
                            fillMode: Image.PreserveAspectFit
                        }
                    }

                    Image {
                        id: desktopArtImage
                        anchors.fill: parent
                        source: mpris.artUrl
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        visible: false
                    }

                    Rectangle {
                        id: desktopArtMask
                        anchors.fill: parent
                        radius: cfg.albumArtShape === "circle" ? width / 2 : 8
                        color: "#ffffff"
                        visible: false
                        layer.enabled: true
                    }

                    MultiEffect {
                        anchors.fill: parent
                        source: desktopArtImage
                        maskEnabled: true
                        maskSource: desktopArtMask
                        maskThresholdMin: 0.5
                        maskSpreadAtMin: 1.0
                        visible: desktopArtImage.status === Image.Ready

                        RotationAnimator on rotation {
                            from: 0
                            to: 360
                            duration: 12000
                            loops: Animation.Infinite
                            running: cfg.rotateAlbumArt && cfg.albumArtShape === "circle" && mpris.isPlaying && desktopArtImage.status === Image.Ready
                        }
                    }
                }

                ColumnLayout {
                    id: desktopTrackInfoCol
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 2
                    visible: cfg.showTrackTitle || cfg.showArtist

                    MarqueeText {
                        visible: cfg.showTrackTitle
                        Layout.fillWidth: true
                        text: mpris.title.length > 0 ? mpris.title : Translator.t("未在播放媒体", "No media playing")
                        font.family: root.resolvedFontFamily
                        font.pixelSize: root.resolvedLyricsPx + 1
                        font.bold: true
                        color: root.resolvedLyricsColor
                        horizontalAlignment: Text.AlignLeft
                        marqueeEnabled: cfg.marqueeEnabled
                        marqueeSpeed: cfg.marqueeSpeed
                    }

                    MarqueeText {
                        visible: cfg.showArtist && mpris.artist.length > 0
                        Layout.fillWidth: true
                        text: mpris.artist
                        font.family: root.resolvedFontFamily
                        font.pixelSize: root.resolvedInfoPx
                        color: root.resolvedInfoColor
                        horizontalAlignment: Text.AlignLeft
                        marqueeEnabled: cfg.marqueeEnabled
                        marqueeSpeed: cfg.marqueeSpeed
                    }
                }

                // Controls on the right of track info when "always" and wide enough
                RowLayout {
                    spacing: 2
                    Layout.alignment: Qt.AlignVCenter
                    visible: mpris.hasPlayer && cfg.showControls === "always" && !desktopCol.isNarrowControls

                    PlasmaComponents3.ToolButton {
                        icon.name: "media-skip-backward"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 26
                        implicitHeight: 26
                        onClicked: mpris.previous()
                    }
                    PlasmaComponents3.ToolButton {
                        icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 30
                        implicitHeight: 30
                        onClicked: mpris.playPause()
                    }
                    PlasmaComponents3.ToolButton {
                        icon.name: "media-skip-forward"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 26
                        implicitHeight: 26
                        onClicked: mpris.next()
                    }
                }
            }

            // Floating hover controls covering the entire track info area
            Rectangle {
                id: desktopHoverControls
                z: 10
                anchors.fill: parent
                anchors.margins: -4
                radius: 10
                color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.88)
                border.width: 1
                border.color: Qt.alpha(Kirigami.Theme.textColor, 0.18)
                opacity: (mpris.hasPlayer && cfg.showControls === "hover" && root.isHovered) ? 1.0 : 0.0
                visible: opacity > 0

                Behavior on opacity {
                    NumberAnimation {
                        duration: 140
                        easing.type: Easing.OutCubic
                    }
                }

                RowLayout {
                    id: desktopHoverRow
                    anchors.centerIn: parent
                    spacing: 2

                    PlasmaComponents3.ToolButton {
                        icon.name: "media-skip-backward"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 24
                        implicitHeight: 24
                        onClicked: mpris.previous()
                    }
                    PlasmaComponents3.ToolButton {
                        icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 26
                        implicitHeight: 26
                        onClicked: mpris.playPause()
                    }
                    PlasmaComponents3.ToolButton {
                        icon.name: "media-skip-forward"
                        display: PlasmaComponents3.AbstractButton.IconOnly
                        implicitWidth: 24
                        implicitHeight: 24
                        onClicked: mpris.next()
                    }
                }
            }
        }

        // 2. Fallback separate controls row when "always" and width < 260
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            visible: mpris.hasPlayer && cfg.showControls === "always" && desktopCol.isNarrowControls

            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-backward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 26
                implicitHeight: 26
                onClicked: mpris.previous()
            }
            PlasmaComponents3.ToolButton {
                icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 30
                implicitHeight: 30
                onClicked: mpris.playPause()
            }
            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-forward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 26
                implicitHeight: 26
                onClicked: mpris.next()
            }
        }

        // 3. Dedicated Progress Bar row
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            visible: mpris.hasPlayer && (cfg.showProgressBar || cfg.showDuration)

            PlasmaComponents3.Label {
                visible: mpris.durationMs > 0
                text: root.formatTime(mpris.positionMs)
                font.family: root.resolvedFontFamily
                font.pixelSize: Math.max(9, root.resolvedInfoPx - 1)
                font.features: ({ "tnum": 1 })
                color: root.resolvedInfoColor
            }

            PlasmaComponents3.Slider {
                visible: cfg.showProgressBar
                Layout.fillWidth: true
                from: 0
                to: Math.max(1, mpris.durationMs)
                value: pressed ? value : mpris.positionMs
                enabled: mpris.durationMs > 0
                onMoved: mpris.seek(value)
            }

            PlasmaComponents3.Label {
                visible: mpris.durationMs > 0
                text: root.formatTime(mpris.durationMs)
                font.family: root.resolvedFontFamily
                font.pixelSize: Math.max(9, root.resolvedInfoPx - 1)
                font.features: ({ "tnum": 1 })
                color: root.resolvedInfoColor
            }
        }

        // 4. Bottom Lyrics & Translation Area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: cfg.showLyrics && (!cfg.hideWhenNoLyrics || root.hasDisplayableLyrics)
            clip: true

            ListView {
                id: desktopLyricsList
                anchors.fill: parent
                spacing: 6
                model: lyricsManager.lines
                visible: lyricsManager.lines.length > 0
                highlightMoveDuration: 220

                delegate: Item {
                    width: desktopLyricsList.width
                    height: dCol.implicitHeight + 6

                    required property int index
                    required property var modelData
                    readonly property bool isCurrent: lyricsManager.hasSyncedLyrics && (index === lyricsManager.currentLineIndex)

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        color: isCurrent
                            ? Qt.alpha(Kirigami.Theme.highlightColor, 0.16)
                            : (dHover.hovered ? Qt.alpha(Kirigami.Theme.textColor, 0.06) : "transparent")
                    }

                    HoverHandler {
                        id: dHover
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
                        id: dCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 4
                        spacing: 2

                        PlasmaComponents3.Label {
                            Layout.fillWidth: true
                            text: modelData.text && modelData.text.length > 0 ? modelData.text : "♪"
                            wrapMode: Text.WordWrap
                            horizontalAlignment: root.resolvedAlignment
                            font.family: root.resolvedFontFamily
                            font.pixelSize: isCurrent ? root.resolvedLyricsPx + 1 : root.resolvedLyricsPx
                            font.bold: isCurrent || cfg.lyricsBold
                            color: isCurrent ? Kirigami.Theme.highlightColor : root.resolvedLyricsColor
                            opacity: isCurrent ? 1.0 : 0.68
                        }

                        PlasmaComponents3.Label {
                            Layout.fillWidth: true
                            visible: cfg.showTranslation && modelData.translation && modelData.translation.length > 0
                            text: modelData.translation || ""
                            wrapMode: Text.WordWrap
                            horizontalAlignment: root.resolvedAlignment
                            font.family: root.resolvedFontFamily
                            font.pixelSize: root.resolvedTransPx
                            color: root.resolvedTransColor
                            opacity: isCurrent ? 0.92 : 0.55
                        }
                    }
                }

                Connections {
                    target: lyricsManager
                    function onCurrentLineChanged() {
                        if (root.isTallLayout && lyricsManager.currentLineIndex >= 0 && lyricsManager.currentLineIndex < desktopLyricsList.count) {
                            desktopLyricsList.positionViewAtIndex(lyricsManager.currentLineIndex, ListView.Center);
                        }
                    }
                }
            }

            PlasmaComponents3.Label {
                anchors.centerIn: parent
                width: parent.width - 16
                visible: lyricsManager.lines.length === 0
                text: root.primaryLyricDisplay
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                font.family: root.resolvedFontFamily
                font.pixelSize: root.resolvedLyricsPx
                color: root.resolvedInfoColor
            }
        }
    }

    // Floating hover playback controls overlay (does not squeeze mainRow in Panel mode)
    Rectangle {
        id: hoverControlsOverlay
        z: 10
        anchors.centerIn: parent
        height: Math.min(32, Math.max(24, root.height - 6))
        width: hoverControlsRow.implicitWidth + 12
        radius: height / 2
        color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.88)
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.2)
        opacity: (!root.isTallLayout && mpris.hasPlayer && cfg.showControls === "hover" && root.isHovered) ? 1.0 : 0.0
        visible: opacity > 0

        Behavior on opacity {
            NumberAnimation {
                duration: 140
                easing.type: Easing.OutCubic
            }
        }

        RowLayout {
            id: hoverControlsRow
            anchors.centerIn: parent
            spacing: 2

            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-backward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 24
                implicitHeight: 24
                onClicked: mpris.previous()
            }
            PlasmaComponents3.ToolButton {
                icon.name: mpris.isPlaying ? "media-playback-pause" : "media-playback-start"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 26
                implicitHeight: 26
                onClicked: mpris.playPause()
            }
            PlasmaComponents3.ToolButton {
                icon.name: "media-skip-forward"
                display: PlasmaComponents3.AbstractButton.IconOnly
                implicitWidth: 24
                implicitHeight: 24
                onClicked: mpris.next()
            }
        }
    }

    // Thin bottom progress bar (Panel mode only)
    Rectangle {
        visible: !root.isTallLayout && cfg.showProgressBar && mpris.hasPlayer && mpris.durationMs > 0
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        height: 2
        radius: 1
        color: Qt.alpha(Kirigami.Theme.textColor, 0.15)

        Rectangle {
            height: parent.height
            radius: 1
            width: parent.width * Math.max(0, Math.min(1, mpris.positionMs / Math.max(1, mpris.durationMs)))
            color: Kirigami.Theme.highlightColor
        }
    }
}
