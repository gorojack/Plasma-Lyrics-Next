import QtQuick

Item {
    id: root

    property string text: ""
    property string suffixText: ""
    property font font
    property color color: "#ffffff"
    property color suffixColor: "#b0b0b0"
    property color highlightColor: "#4da6ff"
    property int horizontalAlignment: Text.AlignLeft
    property bool marqueeEnabled: true
    property int marqueeSpeed: 35
    property bool karaokeEnabled: false
    property real progress: 0.0
    property bool hasWordLyrics: false
    property string wordPrefixText: ""
    property string activeWordText: ""
    property real activeWordProgress: 0.0
    property bool allowVerticalFit: false

    TextMetrics {
        id: prefixMetrics
        font: baseText.font
        text: root.wordPrefixText
    }

    TextMetrics {
        id: activeMetrics
        font: baseText.font
        text: root.activeWordText
    }

    readonly property real totalContentWidth: textRow.implicitWidth
    readonly property bool needsScroll: marqueeEnabled && (totalContentWidth > width + 2)
    readonly property real overflowWidth: Math.max(0, totalContentWidth - width)

    clip: true
    implicitHeight: Math.max(baseText.implicitHeight, suffixLabel.visible ? suffixLabel.implicitHeight : 0)
    implicitWidth: totalContentWidth

    Item {
        id: scrollContainer
        height: root.height
        width: Math.max(root.width, root.totalContentWidth)
        x: marqueeX

        property real marqueeX: 0

        Row {
            id: textRow
            height: parent.height
            spacing: 8
            x: {
                if (root.needsScroll) return 0;
                if (root.horizontalAlignment === Text.AlignHCenter) {
                    return Math.max(0, (root.width - width) / 2);
                }
                if (root.horizontalAlignment === Text.AlignRight) {
                    return Math.max(0, root.width - width);
                }
                return 0;
            }

            Item {
                implicitWidth: baseText.implicitWidth
                implicitHeight: baseText.implicitHeight
                width: baseText.implicitWidth
                height: parent.height

                Text {
                    id: baseText
                    width: root.needsScroll || root.suffixText.length > 0 ? implicitWidth : Math.min(implicitWidth, root.width)
                    height: parent.height
                    text: root.text
                    font: root.font
                    fontSizeMode: root.allowVerticalFit ? Text.VerticalFit : Text.FixedSize
                    minimumPixelSize: 8
                    color: root.color
                    verticalAlignment: Text.AlignVCenter
                    elide: (!root.marqueeEnabled && root.suffixText.length === 0) ? Text.ElideRight : Text.ElideNone
                }

                Item {
                    id: karaokeClip
                    visible: root.karaokeEnabled && root.text.length > 0
                    x: 0
                    y: 0
                    height: parent.height
                    width: root.hasWordLyrics
                        ? Math.min(baseText.contentWidth,
                                   prefixMetrics.advanceWidth
                                   + activeMetrics.advanceWidth * Math.max(0, Math.min(1, root.activeWordProgress)))
                        : baseText.contentWidth * Math.max(0, Math.min(1, root.progress))
                    clip: true

                    Text {
                        width: baseText.contentWidth
                        height: parent.height
                        text: root.text
                        font: root.font
                        fontSizeMode: root.allowVerticalFit ? Text.VerticalFit : Text.FixedSize
                        minimumPixelSize: 8
                        color: root.highlightColor
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }
            }

            Text {
                id: suffixLabel
                visible: root.suffixText.length > 0
                height: parent.height
                text: root.suffixText
                font: root.font
                fontSizeMode: root.allowVerticalFit ? Text.VerticalFit : Text.FixedSize
                minimumPixelSize: 8
                color: root.suffixColor
                verticalAlignment: Text.AlignVCenter
            }
        }

        SequentialAnimation {
            id: marqueeAnim
            running: root.needsScroll && root.visible
            loops: Animation.Infinite

            PropertyAction {
                target: scrollContainer
                property: "marqueeX"
                value: 0
            }
            PauseAnimation { duration: 1200 }
            NumberAnimation {
                target: scrollContainer
                property: "marqueeX"
                from: 0
                to: -root.overflowWidth
                duration: Math.max(800, (root.overflowWidth / Math.max(10, root.marqueeSpeed)) * 1000)
                easing.type: Easing.InOutSine
            }
            PauseAnimation { duration: 1000 }
            NumberAnimation {
                target: scrollContainer
                property: "marqueeX"
                from: -root.overflowWidth
                to: 0
                duration: Math.max(600, (root.overflowWidth / Math.max(10, root.marqueeSpeed)) * 600)
                easing.type: Easing.InOutSine
            }
        }
    }

    onTextChanged: {
        scrollContainer.marqueeX = 0;
        if (marqueeAnim.running) {
            marqueeAnim.restart();
        }
    }
    onSuffixTextChanged: {
        scrollContainer.marqueeX = 0;
        if (marqueeAnim.running) {
            marqueeAnim.restart();
        }
    }
}
