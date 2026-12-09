import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Rectangle {
    id: drawer
    width: 520
    visible: isOpen
    color: Theme.bgSurface
    z: 50

    property bool isOpen: false
    property string titleText: "Inspect"
    property string jsonContent: ""
    property bool loading: false

    function openWith(title, json) {
        titleText = title
        jsonContent = json
        loading = false
        isOpen = true
    }

    function openLoading(title) {
        titleText = title
        jsonContent = ""
        loading = true
        isOpen = true
    }

    function close() {
        isOpen = false
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 1
        color: Theme.borderStrong
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingLg
        spacing: Theme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            Text {
                text: drawer.titleText
                color: Theme.textPrimary
                font.pixelSize: 15
                font.bold: true
                elide: Text.ElideRight
                Layout.fillWidth: true
            }

            Button {
                text: "Copy JSON"
                enabled: !drawer.loading && drawer.jsonContent.length > 0
                onClicked: {
                    if (ClipboardHelper.copyText(drawer.jsonContent)) {
                        NotificationManager.showToast("Copied inspect JSON to clipboard", "success")
                    } else {
                        NotificationManager.showToast("Failed to copy JSON", "error")
                    }
                }
                background: Rectangle {
                    implicitWidth: 84
                    implicitHeight: 28
                    radius: Theme.radiusSm
                    color: parent.hovered ? Theme.bgHover : Theme.bgElevated
                    border.width: 1
                    border.color: Theme.borderSubtle
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.textPrimary
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                text: "Close"
                onClicked: drawer.close()
                background: Rectangle {
                    implicitWidth: 64
                    implicitHeight: 28
                    radius: Theme.radiusSm
                    color: parent.hovered ? Theme.bgHover : Theme.bgElevated
                    border.width: 1
                    border.color: Theme.borderSubtle
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.textSecondary
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderSubtle }

        BusyIndicator {
            Layout.alignment: Qt.AlignCenter
            running: drawer.loading
            visible: drawer.loading
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !drawer.loading
            clip: true

            TextArea {
                readOnly: true
                text: drawer.jsonContent
                color: Theme.textPrimary
                font.family: Theme.monoFont
                font.pixelSize: 11
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                background: Rectangle {
                    color: Theme.bgBase
                    radius: Theme.radiusMd
                    border.width: 1
                    border.color: Theme.borderSubtle
                }
            }
        }
    }
}
