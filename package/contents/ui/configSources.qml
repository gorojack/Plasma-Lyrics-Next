import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import "lyricsnext"

KCM.SimpleKCM {
    id: root

    property alias cfg_providerOrder: providerOrderField.text
    property alias cfg_cacheEnabled: cacheEnabledCheck.checked
    property alias cfg_offsetStepMs: offsetStepSpin.value
    property alias cfg_globalOffsetMs: globalOffsetSpin.value

    Kirigami.FormLayout {
        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("歌词源优先级", "Lyrics Sources Priority")
        }

        QQC2.TextField {
            id: providerOrderField
            Kirigami.FormData.label: Translator.t("源顺序 (逗号分隔):", "Provider order (comma-separated):")
            Layout.fillWidth: true
            placeholderText: "local,lrclib,netease,qqmusic"
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            opacity: 0.7
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            text: Translator.t(
                "可用标识: local (本地 .lrc), lrclib (LRCLIB), netease (网易云音乐), qqmusic (QQ 音乐)。按从左到右顺序依次匹配回退。",
                "Available IDs: local (Local .lrc), lrclib (LRCLIB), netease (NetEase Cloud Music), qqmusic (QQ Music). Queried left-to-right with fallback."
            )
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: Translator.t("缓存与同步微调", "Cache & Sync Offset")
        }

        QQC2.CheckBox {
            id: cacheEnabledCheck
            Kirigami.FormData.label: Translator.t("本地缓存:", "Local cache:")
            text: Translator.t("启用歌词本地磁盘缓存", "Enable local disk cache for lyrics")
        }

        QQC2.SpinBox {
            id: offsetStepSpin
            Kirigami.FormData.label: Translator.t("偏移微调步长 (ms):", "Offset step (ms):")
            from: 100
            to: 2000
            stepSize: 100
        }

        QQC2.SpinBox {
            id: globalOffsetSpin
            Kirigami.FormData.label: Translator.t("全局延迟补偿 (ms):", "Global sync offset (ms):")
            from: -5000
            to: 5000
            stepSize: 50
        }
    }
}
