import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Button {
    id: btn

    property string variant: "default" // default | primary | success | warning | danger
    property bool loading: false
    property bool compact: false

    readonly property bool isInteractive: enabled && !loading

    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    implicitHeight: compact ? 24 : 32
    implicitWidth: Math.max(compact ? 24 : 52, contentRow.implicitWidth + (compact ? 12 : 20))
    hoverEnabled: true

    background: Rectangle {
        radius: compact ? Theme.radiusSm : Theme.radiusMd
        opacity: btn.enabled ? 1.0 : 0.45

        color: {
            if (variant === "primary") {
                return (btn.hovered && btn.isInteractive) ? Theme.accentHover : Theme.accent
            }
            if (variant === "danger") {
                return (btn.hovered && btn.isInteractive) ? Theme.errorBg : Theme.bgElevated
            }
            if (variant === "warning") {
                return (btn.hovered && btn.isInteractive) ? Theme.warningBg : Theme.bgElevated
            }
            if (variant === "success") {
                return (btn.hovered && btn.isInteractive) ? Theme.successBg : Theme.bgElevated
            }
            return (btn.hovered && btn.isInteractive) ? Theme.bgHover : Theme.bgElevated
        }

        border.width: variant === "primary" ? 0 : 1
        border.color: {
            if (variant === "danger") return Theme.error
            if (variant === "warning") return Theme.warning
            if (variant === "success") return Theme.success
            return Theme.borderSubtle
        }
    }

    contentItem: Item {
        implicitWidth: contentRow.implicitWidth
        implicitHeight: contentRow.implicitHeight

        RowLayout {
            id: contentRow
            anchors.centerIn: parent
            spacing: btn.loading ? 5 : 0

            BusyIndicator {
                visible: btn.loading
                running: btn.loading
                implicitWidth: btn.compact ? 11 : 13
                implicitHeight: btn.compact ? 11 : 13
            }

            Text {
                text: btn.text
                font.pixelSize: btn.compact ? 10 : 11
                font.weight: variant === "primary" ? Font.DemiBold : Font.Medium
                color: {
                    if (!btn.enabled) return Theme.textMuted
                    if (variant === "primary") return "#FFFFFF"
                    if (variant === "danger") return Theme.error
                    if (variant === "warning") return Theme.warning
                    if (variant === "success") return Theme.success
                    return Theme.textPrimary
                }
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
