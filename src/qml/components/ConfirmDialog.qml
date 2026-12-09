import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Dialog {
    id: dialog
    modal: true
    anchors.centerIn: parent
    width: 420
    closePolicy: Popup.CloseOnEscape

    property string dialogTitle: "Confirm Action"
    property string message: "Are you sure you want to proceed?"
    property string confirmText: "Confirm"
    property bool destructive: true

    signal confirmed()

    background: Rectangle {
        color: Theme.bgElevated
        radius: Theme.radiusLg
        border.width: 1
        border.color: Theme.borderStrong
    }

    header: Item {
        implicitHeight: 48
        Text {
            anchors.left: parent.left
            anchors.leftMargin: Theme.spacingLg
            anchors.verticalCenter: parent.verticalCenter
            text: dialog.dialogTitle
            color: Theme.textPrimary
            font.pixelSize: 15
            font.bold: true
        }
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacingLg
        Text {
            text: dialog.message
            color: Theme.textSecondary
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }

            Button {
                text: "Cancel"
                onClicked: dialog.reject()
                background: Rectangle {
                    implicitWidth: 84
                    implicitHeight: 32
                    radius: Theme.radiusMd
                    color: parent.hovered ? Theme.bgHover : Theme.bgSurface
                    border.width: 1
                    border.color: Theme.borderSubtle
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                text: dialog.confirmText
                onClicked: {
                    dialog.confirmed()
                    dialog.accept()
                }
                background: Rectangle {
                    implicitWidth: 96
                    implicitHeight: 32
                    radius: Theme.radiusMd
                    color: dialog.destructive
                           ? (parent.hovered ? "#DC2626" : Theme.error)
                           : (parent.hovered ? Theme.accentHover : Theme.accent)
                }
                contentItem: Text {
                    text: parent.text
                    color: "#FFFFFF"
                    font.pixelSize: 12
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
