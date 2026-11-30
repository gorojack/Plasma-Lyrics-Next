import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import "lyricsnext"

KCM.SimpleKCM {
    id: root

    property alias cfg_showAlbumArt: showAlbumArtCheck.checked
    property alias cfg_albumArtShape: albumArtShapeCombo.currentValue
    property alias cfg_rotateAlbumArt: rotateAlbumArtCheck.checked
    property alias cfg_showTrackTitle: showTrackTitleCheck.checked
    property alias cfg_showArtist: showArtistCheck.checked
    property alias cfg_trackInfoLayout: trackInfoLayoutCombo.currentValue
    property alias cfg_showControls: showControlsCombo.currentValue
    property alias cfg_showLyrics: showLyricsCheck.checked
    property alias cfg_hideWhenNoLyrics: hideWhenNoLyricsCheck.checked
    property alias cfg_showTranslation: showTranslationCheck.checked
    property alias cfg_lyricsDisplayMode: lyricsDisplayModeCombo.currentValue
    property alias cfg_lyricsTransitionEffect: transitionCombo.currentValue
    property alias cfg_karaokeHighlight: karaokeCheck.checked
    property alias cfg_showDuration: showDurationCheck.checked
    property alias cfg_showProgressBar: showProgressBarCheck.checked

    property alias cfg_panelMaxWidth: maxWidthSpin.value
    property alias cfg_panelFixedWidth: fixedWidthCheck.checked
    property alias cfg_elementSpacing: spacingSpin.value
    property alias cfg_backgroundStyle: bgStyleCombo.currentValue
    property alias cfg_backgroundOpacity: bgOpacitySlider.value
    property alias cfg_textAlignment: alignmentCombo.currentValue
    property alias cfg_marqueeEnabled: marqueeCheck.checked
    property alias cfg_marqueeSpeed: marqueeSpeedSpin.value
    property alias cfg_useThemeColors: themeColorsCheck.checked
    property alias cfg_useSystemFont: systemFontCheck.checked
    property alias cfg_lyricsFontSize: lyricsSizeSpin.value
    property alias cfg_lyricsBold: lyricsBoldCheck.checked
    property alias cfg_lyricsColor: lyricsColorField.text
    property alias cfg_translationFontSize: transSizeSpin.value
    property alias cfg_translationColor: transColorField.text
    property alias cfg_trackInfoFontSize: infoSizeSpin.value
    property alias cfg_trackInfoColor: infoColorField.text

    Kirigami.FormLayout {
        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("Panel 显示元素", "Panel Elements")
        }

        QQC2.CheckBox {
            id: showAlbumArtCheck
            Kirigami.FormData.label: Translator.t("专辑封面:", "Album art:")
            text: Translator.t("显示专辑封面", "Show album art")
        }

        QQC2.ComboBox {
            id: albumArtShapeCombo
            Kirigami.FormData.label: Translator.t("封面形状:", "Art shape:")
            enabled: showAlbumArtCheck.checked
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("圆角方形", "Rounded square"), value: "rounded" },
                { text: Translator.t("圆形黑胶", "Circular vinyl"), value: "circle" }
            ]
        }

        QQC2.CheckBox {
            id: rotateAlbumArtCheck
            enabled: showAlbumArtCheck.checked && albumArtShapeCombo.currentValue === "circle"
            text: Translator.t("播放时旋转封面", "Rotate art while playing")
        }

        QQC2.CheckBox {
            id: showTrackTitleCheck
            Kirigami.FormData.label: Translator.t("歌曲信息:", "Track info:")
            text: Translator.t("显示歌名", "Show track title")
        }

        QQC2.CheckBox {
            id: showArtistCheck
            text: Translator.t("显示歌手", "Show artist")
        }

        QQC2.ComboBox {
            id: trackInfoLayoutCombo
            Kirigami.FormData.label: Translator.t("歌名/歌手排版:", "Track info layout:")
            enabled: showTrackTitleCheck.checked || showArtistCheck.checked
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("单行拼接 (歌名 - 歌手)", "Inline (Title - Artist)"), value: "inline" },
                { text: Translator.t("上下双行", "Stacked two lines"), value: "stacked" }
            ]
        }

        QQC2.ComboBox {
            id: showControlsCombo
            Kirigami.FormData.label: Translator.t("控制按钮:", "Playback controls:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("悬停时显示", "Show on hover"), value: "hover" },
                { text: Translator.t("始终显示", "Always show"), value: "always" },
                { text: Translator.t("隐藏", "Hidden"), value: "never" }
            ]
        }

        QQC2.CheckBox {
            id: showLyricsCheck
            Kirigami.FormData.label: Translator.t("歌词:", "Lyrics:")
            text: Translator.t("显示歌词", "Show lyrics")
        }

        QQC2.CheckBox {
            id: hideWhenNoLyricsCheck
            enabled: showLyricsCheck.checked
            text: Translator.t("没有歌词时自动隐藏歌词", "Auto-hide lyrics when unavailable")
        }

        QQC2.CheckBox {
            id: showTranslationCheck
            enabled: showLyricsCheck.checked
            text: Translator.t("显示翻译", "Show translation")
        }

        QQC2.ComboBox {
            id: lyricsDisplayModeCombo
            Kirigami.FormData.label: Translator.t("歌词模式:", "Lyrics mode:")
            enabled: showLyricsCheck.checked
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("单行并排 (主歌词 + 翻译)", "Inline bilingual (Lyrics + Translation)"), value: "inlineBilingual" },
                { text: Translator.t("上下双行 (主歌词 + 翻译)", "Stacked bilingual (Lyrics + Translation)"), value: "bilingual" },
                { text: Translator.t("上下双行 (当前行 + 下一行)", "Stacked (Current + Next line)"), value: "nextLine" },
                { text: Translator.t("单行主歌词", "Single line"), value: "single" }
            ]
        }

        QQC2.ComboBox {
            id: transitionCombo
            Kirigami.FormData.label: Translator.t("切行动画:", "Line transition:")
            enabled: showLyricsCheck.checked
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("平滑过渡", "Smooth"), value: "slide" },
                { text: Translator.t("淡入淡出", "Fade"), value: "fade" },
                { text: Translator.t("无动画", "None"), value: "none" }
            ]
        }

        QQC2.CheckBox {
            id: karaokeCheck
            enabled: showLyricsCheck.checked
            text: Translator.t("启用卡拉OK进度高亮", "Enable karaoke progress highlight")
        }

        QQC2.CheckBox {
            id: showDurationCheck
            Kirigami.FormData.label: Translator.t("时长与进度:", "Duration & Progress:")
            text: Translator.t("显示时间文本 (mm:ss / mm:ss)", "Show duration text (mm:ss / mm:ss)")
        }

        QQC2.CheckBox {
            id: showProgressBarCheck
            text: Translator.t("显示底部细进度条", "Show thin bottom progress bar")
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("布局与外观", "Layout & Appearance")
        }

        QQC2.SpinBox {
            id: maxWidthSpin
            Kirigami.FormData.label: Translator.t("最大宽度 (px):", "Max width (px):")
            from: 120
            to: 1200
            stepSize: 20
        }

        QQC2.CheckBox {
            id: fixedWidthCheck
            text: Translator.t("固定为此宽度", "Use fixed width")
        }

        QQC2.SpinBox {
            id: spacingSpin
            Kirigami.FormData.label: Translator.t("元素间距 (px):", "Element spacing (px):")
            from: 0
            to: 24
        }

        QQC2.ComboBox {
            id: bgStyleCombo
            Kirigami.FormData.label: Translator.t("背景样式:", "Background style:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("透明融入 Panel", "Transparent"), value: "transparent" },
                { text: Translator.t("半透明圆角卡片", "Translucent card"), value: "card" },
                { text: Translator.t("主题强调色背景", "Theme accent"), value: "accent" }
            ]
        }

        QQC2.Slider {
            id: bgOpacitySlider
            Kirigami.FormData.label: Translator.t("背景透明度:", "Background opacity:")
            enabled: bgStyleCombo.currentValue !== "transparent"
            from: 0.05
            to: 0.9
            stepSize: 0.05
        }

        QQC2.ComboBox {
            id: alignmentCombo
            Kirigami.FormData.label: Translator.t("文本对齐:", "Text alignment:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("左对齐", "Left"), value: "left" },
                { text: Translator.t("居中", "Center"), value: "center" },
                { text: Translator.t("右对齐", "Right"), value: "right" }
            ]
        }

        QQC2.CheckBox {
            id: marqueeCheck
            Kirigami.FormData.label: Translator.t("长句滚动:", "Marquee scroll:")
            text: Translator.t("超出宽度时横向平滑滚动", "Scroll horizontally when text overflows")
        }

        QQC2.SpinBox {
            id: marqueeSpeedSpin
            Kirigami.FormData.label: Translator.t("滚动速度 (px/s):", "Scroll speed (px/s):")
            enabled: marqueeCheck.checked
            from: 15
            to: 120
            stepSize: 5
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("字体与颜色", "Fonts & Colors")
        }

        QQC2.CheckBox {
            id: themeColorsCheck
            Kirigami.FormData.label: Translator.t("颜色方案:", "Color scheme:")
            text: Translator.t("跟随 Plasma 主题颜色", "Follow Plasma theme colors")
        }

        QQC2.CheckBox {
            id: systemFontCheck
            Kirigami.FormData.label: Translator.t("字体大小:", "Font size:")
            text: Translator.t("跟随系统默认字体", "Follow system default font")
        }

        QQC2.SpinBox {
            id: lyricsSizeSpin
            Kirigami.FormData.label: Translator.t("主歌词字号:", "Lyrics font size:")
            enabled: !systemFontCheck.checked
            from: 8
            to: 28
        }

        QQC2.CheckBox {
            id: lyricsBoldCheck
            text: Translator.t("主歌词加粗", "Bold lyrics")
        }

        QQC2.TextField {
            id: lyricsColorField
            Kirigami.FormData.label: Translator.t("主歌词颜色:", "Lyrics color:")
            enabled: !themeColorsCheck.checked
            placeholderText: "#ffffff"
        }

        QQC2.SpinBox {
            id: transSizeSpin
            Kirigami.FormData.label: Translator.t("翻译字号:", "Translation font size:")
            enabled: !systemFontCheck.checked
            from: 7
            to: 24
        }

        QQC2.TextField {
            id: transColorField
            Kirigami.FormData.label: Translator.t("翻译颜色:", "Translation color:")
            enabled: !themeColorsCheck.checked
            placeholderText: "#b0b0b0"
        }

        QQC2.SpinBox {
            id: infoSizeSpin
            Kirigami.FormData.label: Translator.t("歌名/歌手字号:", "Track info font size:")
            enabled: !systemFontCheck.checked
            from: 7
            to: 24
        }

        QQC2.TextField {
            id: infoColorField
            Kirigami.FormData.label: Translator.t("歌名/歌手颜色:", "Track info color:")
            enabled: !themeColorsCheck.checked
            placeholderText: "#d0d0d0"
        }
    }
}
