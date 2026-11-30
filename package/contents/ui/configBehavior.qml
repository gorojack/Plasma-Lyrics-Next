import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import "lyricsnext"

KCM.SimpleKCM {
    id: root

    property alias cfg_language: languageCombo.currentValue
    property alias cfg_idleBehavior: idleCombo.currentValue
    property alias cfg_ignoredPlayers: ignoredPlayersField.text
    property alias cfg_leftClickAction: leftClickCombo.currentValue
    property alias cfg_middleClickAction: middleClickCombo.currentValue
    property alias cfg_wheelAction: wheelCombo.currentValue

    Kirigami.FormLayout {
        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("语言设置", "Language")
        }

        QQC2.ComboBox {
            id: languageCombo
            Kirigami.FormData.label: Translator.t("界面语言:", "Display language:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("跟随系统", "Follow System"), value: "system" },
                { text: "简体中文", value: "zh" },
                { text: "English", value: "en" }
            ]
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("播放器与空闲行为", "Player & Idle Behavior")
        }

        QQC2.ComboBox {
            id: idleCombo
            Kirigami.FormData.label: Translator.t("无活跃播放器时:", "When idle / no player:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("自动隐藏组件", "Hide widget"), value: "hide" },
                { text: Translator.t("仅显示图标", "Show icon only"), value: "icon" },
                { text: Translator.t("保持占位显示", "Keep placeholder"), value: "keep" }
            ]
        }

        QQC2.TextField {
            id: ignoredPlayersField
            Kirigami.FormData.label: Translator.t("忽略播放器 (逗号分隔):", "Ignored players (comma-separated):")
            Layout.fillWidth: true
            placeholderText: "firefox,chromium,google-chrome,chrome,plasma-browser-integration,brave"
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("鼠标交互", "Mouse Actions")
        }

        QQC2.ComboBox {
            id: leftClickCombo
            Kirigami.FormData.label: Translator.t("左键点击:", "Left click:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("展开/收起完整歌词弹窗", "Toggle full lyrics popup"), value: "popup" },
                { text: Translator.t("播放 / 暂停", "Play / Pause"), value: "playPause" }
            ]
        }

        QQC2.ComboBox {
            id: middleClickCombo
            Kirigami.FormData.label: Translator.t("中键点击:", "Middle click:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("播放 / 暂停", "Play / Pause"), value: "playPause" },
                { text: Translator.t("下一曲", "Next track"), value: "next" },
                { text: Translator.t("无操作", "None"), value: "none" }
            ]
        }

        QQC2.ComboBox {
            id: wheelCombo
            Kirigami.FormData.label: Translator.t("滚轮滚动:", "Mouse wheel:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: Translator.t("微调歌词时间偏移", "Adjust lyrics offset"), value: "offset" },
                { text: Translator.t("快进 / 快退 5 秒", "Seek +/- 5s"), value: "seek" },
                { text: Translator.t("无操作", "None"), value: "none" }
            ]
        }
    }
}
