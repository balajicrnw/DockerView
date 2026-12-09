import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Rectangle {
    id: banner
    visible: NotificationManager.bannerVisible
    Layout.fillWidth: true
    height: visible ? 38 : 0
    color: NotificationManager.bannerSeverity === "error"
           ? Theme.errorBg
           : (NotificationManager.bannerSeverity === "warning" ? Theme.warningBg : Theme.infoBg)

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: NotificationManager.bannerSeverity === "error"
               ? Theme.error
               : (NotificationManager.bannerSeverity === "warning" ? Theme.warning : Theme.info)
        opacity: 0.4
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingLg
        spacing: Theme.spacingSm

        Text {
            text: NotificationManager.bannerSeverity === "error" ? "!" : "i"
            color: NotificationManager.bannerSeverity === "error"
                   ? Theme.error
                   : (NotificationManager.bannerSeverity === "warning" ? Theme.warning : Theme.info)
            font.pixelSize: 13
            font.bold: true
        }

        Text {
            text: NotificationManager.bannerMessage
            color: Theme.textPrimary
            font.pixelSize: 12
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Button {
            text: "Dismiss"
            flat: true
            onClicked: NotificationManager.clearBanner()
            contentItem: Text {
                text: parent.text
                color: Theme.textSecondary
                font.pixelSize: 11
            }
        }
    }
}
