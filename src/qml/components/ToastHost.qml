import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: toastHost
    anchors.fill: parent
    z: 999

    ColumnLayout {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.spacingLg
        spacing: Theme.spacingSm
        width: 340

        Repeater {
            model: NotificationManager.toasts
            delegate: Rectangle {
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: Math.max(42, msgText.implicitHeight + 20)
                radius: Theme.radiusMd
                color: Theme.bgElevated
                border.width: 1
                border.color: modelData.severity === "error"
                              ? Theme.error
                              : (modelData.severity === "success"
                                 ? Theme.success
                                 : (modelData.severity === "warning" ? Theme.warning : Theme.accent))

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingMd
                    spacing: Theme.spacingSm

                    Rectangle {
                        width: 6
                        height: 6
                        radius: 3
                        color: parent.parent.border.color
                    }

                    Text {
                        id: msgText
                        text: modelData.message
                        color: Theme.textPrimary
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Text {
                        text: "✕"
                        color: Theme.textMuted
                        font.pixelSize: 12
                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -4
                            cursorShape: Qt.PointingHandCursor
                            onClicked: NotificationManager.dismissToast(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
