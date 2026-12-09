import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    property var runningList: []

    function refreshRunningList() {
        runningList = ContainerModel.runningContainersList()
    }

    onVisibleChanged: {
        if (visible) refreshRunningList()
    }

    Connections {
        target: ContainerModel
        function onCountChanged() {
            if (page.visible) page.refreshRunningList()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXl
        spacing: Theme.spacingMd

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            ColumnLayout {
                spacing: 2
                Text {
                    text: TerminalVM.containerName.length > 0
                          ? "Terminal — " + TerminalVM.containerName
                          : "Container Terminal"
                    color: Theme.textPrimary; font.pixelSize: 20; font.bold: true
                }
                Text {
                    text: TerminalVM.connected ? "Connected (interactive shell)" : "Select a running container to open a shell"
                    color: TerminalVM.connected ? Theme.success : Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            ComboBox {
                id: containerCombo
                Layout.preferredWidth: 220
                implicitHeight: 32
                model: page.runningList
                textRole: "name"
                background: Rectangle { radius: Theme.radiusMd; color: Theme.bgSurface; border.width: 1; border.color: Theme.borderSubtle }
                contentItem: Text {
                    leftPadding: 10
                    text: containerCombo.currentIndex >= 0 && page.runningList[containerCombo.currentIndex]
                          ? page.runningList[containerCombo.currentIndex].name
                          : "Select running container..."
                    color: Theme.textPrimary; font.pixelSize: 12; verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                text: "Connect"
                enabled: containerCombo.currentIndex >= 0 && page.runningList.length > 0
                onClicked: {
                    const item = page.runningList[containerCombo.currentIndex]
                    TerminalVM.connectToContainer(item.id, item.name)
                }
                background: Rectangle {
                    implicitWidth: 80; implicitHeight: 32; radius: Theme.radiusMd
                    color: parent.enabled ? (parent.hovered ? Theme.accentHover : Theme.accent) : Theme.bgElevated
                }
                contentItem: Text { text: parent.text; color: parent.enabled ? "#FFFFFF" : Theme.textMuted; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            Button {
                text: "Disconnect"
                enabled: TerminalVM.connected
                onClicked: TerminalVM.disconnectSession()
            }

            Button {
                text: "Ctrl+C"
                enabled: TerminalVM.connected
                onClicked: TerminalVM.sendInterrupt()
            }

            Button {
                text: "Clear"
                onClicked: TerminalVM.clearOutput()
            }
        }

        // Terminal Output
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: "#090B10"
            border.width: 1
            border.color: Theme.borderSubtle
            clip: true

            ScrollView {
                id: termScroll
                anchors.fill: parent
                anchors.margins: Theme.spacingSm

                TextArea {
                    id: termOutput
                    readOnly: true
                    text: TerminalVM.outputText
                    color: "#E6EDF3"
                    font.family: Theme.monoFont
                    font.pixelSize: 12
                    wrapMode: TextEdit.WrapAnywhere
                    selectByMouse: true
                    background: null
                    onTextChanged: cursorPosition = length
                }
            }

            EmptyState {
                anchors.fill: parent
                visible: TerminalVM.outputText.length === 0
                title: "No active terminal session"
                subtitle: "Choose a running container above or click '>_ ' on a running container row."
            }
        }

        // Command Input
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            Text {
                text: "$"
                color: Theme.accentHover
                font.family: Theme.monoFont
                font.pixelSize: 14
                font.bold: true
            }

            TextField {
                id: cmdInput
                Layout.fillWidth: true
                implicitHeight: 36
                enabled: TerminalVM.connected
                placeholderText: TerminalVM.connected ? "Type command and press Enter..." : "Connect to a container first"
                placeholderTextColor: Theme.textMuted
                color: Theme.textPrimary
                font.family: Theme.monoFont
                font.pixelSize: 12
                onAccepted: {
                    TerminalVM.sendCommand(text)
                    clear()
                }
                background: Rectangle {
                    radius: Theme.radiusMd; color: Theme.bgSurface
                    border.width: 1; border.color: cmdInput.activeFocus ? Theme.accent : Theme.borderSubtle
                }
            }

            Button {
                text: "Send"
                enabled: TerminalVM.connected
                onClicked: {
                    TerminalVM.sendCommand(cmdInput.text)
                    cmdInput.clear()
                }
            }
        }
    }
}
