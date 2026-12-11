import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import DockView

Item {
    id: page

    FileDialog {
        id: saveDialog
        title: "Save Container Logs"
        fileMode: FileDialog.SaveFile
        nameFilters: ["Log files (*.log)", "Text files (*.txt)", "All files (*)"]
        defaultSuffix: "log"
        onAccepted: LogModel.saveLogsToFile(selectedFile)
    }

    Connections {
        target: LogModel
        function onCountChanged() {
            if (LogModel.autoScroll && logListView.count > 0) {
                Qt.callLater(function() { logListView.positionViewAtEnd() })
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXl
        spacing: Theme.spacingMd

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingMd

            ColumnLayout {
                spacing: 2
                Text {
                    text: LogModel.containerName.length > 0
                          ? "Logs — " + LogModel.containerName
                          : "Container Logs"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.bold: true
                }
                Text {
                    text: LogModel.count + " visible • " + LogModel.totalBuffered + " buffered (10,000 max)"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            // Tail selector
            Text { text: "Tail:"; color: Theme.textSecondary; font.pixelSize: 12 }
            ComboBox {
                id: tailCombo
                implicitWidth: 96
                implicitHeight: 30
                model: ["100", "500", "2000", "all"]
                currentIndex: 1
                onActivated: LogModel.tailCount = currentText
                background: Rectangle {
                    radius: Theme.radiusMd
                    color: Theme.bgSurface
                    border.width: 1
                    border.color: Theme.borderSubtle
                }
                contentItem: Text {
                    leftPadding: 10
                    text: tailCombo.displayText
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                }
            }

            // Stream filter
            Repeater {
                model: [
                    { key: "all", label: "All" },
                    { key: "stdout", label: "stdout" },
                    { key: "stderr", label: "stderr" }
                ]
                delegate: Button {
                    required property var modelData
                    text: modelData.label
                    onClicked: LogModel.streamFilter = modelData.key
                    background: Rectangle {
                        implicitHeight: 30
                        implicitWidth: stText.implicitWidth + 16
                        radius: Theme.radiusMd
                        color: LogModel.streamFilter === modelData.key ? Theme.bgSelected : Theme.bgSurface
                        border.width: 1
                        border.color: LogModel.streamFilter === modelData.key ? Theme.accent : Theme.borderSubtle
                    }
                    contentItem: Text {
                        id: stText
                        text: parent.text
                        color: LogModel.streamFilter === modelData.key ? Theme.textPrimary : Theme.textSecondary
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            CheckBox {
                text: "Timestamps"
                checked: LogModel.showTimestamps
                onClicked: LogModel.showTimestamps = checked
                contentItem: Text {
                    leftPadding: parent.indicator.width + 6
                    text: parent.text
                    color: Theme.textSecondary
                    font.pixelSize: 11
                    verticalAlignment: Text.AlignVCenter
                }
            }

            CheckBox {
                text: "Auto-scroll"
                checked: LogModel.autoScroll
                onClicked: LogModel.autoScroll = checked
                contentItem: Text {
                    leftPadding: parent.indicator.width + 6
                    text: parent.text
                    color: Theme.textSecondary
                    font.pixelSize: 11
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Action Bar (all 7 required buttons + Search)
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            TextField {
                id: logSearchField
                Layout.preferredWidth: 240
                implicitHeight: 30
                placeholderText: "Search logs..."
                placeholderTextColor: Theme.textMuted
                color: Theme.textPrimary
                font.pixelSize: 12
                onTextChanged: LogModel.searchQuery = text
                background: Rectangle {
                    radius: Theme.radiusMd
                    color: Theme.bgSurface
                    border.width: 1
                    border.color: logSearchField.activeFocus ? Theme.accent : Theme.borderSubtle
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: LogModel.paused ? "Resume" : "Pause"
                enabled: LogModel.containerId.length > 0
                onClicked: LogModel.togglePause()
                background: Rectangle {
                    implicitWidth: 74
                    implicitHeight: 30
                    radius: Theme.radiusMd
                    color: LogModel.paused ? Theme.warningBg : Theme.bgElevated
                    border.width: 1
                    border.color: LogModel.paused ? Theme.warning : Theme.borderSubtle
                }
                contentItem: Text {
                    text: parent.text
                    color: LogModel.paused ? Theme.warning : Theme.textPrimary
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                text: "Refresh"
                enabled: LogModel.containerId.length > 0
                onClicked: LogModel.refresh()
                background: Rectangle {
                    implicitWidth: 70
                    implicitHeight: 30
                    radius: Theme.radiusMd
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
                text: "Clear Logs"
                enabled: LogModel.totalBuffered > 0
                onClicked: LogModel.clearLogs()
                background: Rectangle {
                    implicitWidth: 82
                    implicitHeight: 30
                    radius: Theme.radiusMd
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

            Button {
                text: "Copy All"
                enabled: LogModel.count > 0
                onClicked: LogModel.copyAllToClipboard()
                background: Rectangle {
                    implicitWidth: 74
                    implicitHeight: 30
                    radius: Theme.radiusMd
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
                text: LogModel.selectedCount > 0 ? "Copy Selected (" + LogModel.selectedCount + ")" : "Copy Selected"
                enabled: LogModel.count > 0
                onClicked: LogModel.copySelectedToClipboard()
                background: Rectangle {
                    implicitWidth: 116
                    implicitHeight: 30
                    radius: Theme.radiusMd
                    color: parent.hovered ? Theme.bgHover : Theme.bgElevated
                    border.width: 1
                    border.color: LogModel.selectedCount > 0 ? Theme.accent : Theme.borderSubtle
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
                text: "Download Logs"
                enabled: LogModel.count > 0
                onClicked: saveDialog.open()
                background: Rectangle {
                    implicitWidth: 108
                    implicitHeight: 30
                    radius: Theme.radiusMd
                    color: parent.hovered ? Theme.accentHover : Theme.accent
                }
                contentItem: Text {
                    text: parent.text
                    color: "#FFFFFF"
                    font.pixelSize: 11
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Log Output Area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: "#090B10"
            border.width: 1
            border.color: Theme.borderSubtle
            clip: true

            ListView {
                id: logListView
                anchors.fill: parent
                anchors.margins: Theme.spacingSm
                clip: true
                model: LogModel

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    required property int index
                    required property string stream
                    required property string richFormatted
                    required property bool selected

                    width: logListView.width
                    implicitHeight: Math.max(20, logText.implicitHeight + 4)
                    color: selected ? Theme.bgSelected : (lineMouse.containsMouse ? "#121620" : "transparent")

                    Text {
                        id: logText
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6
                        text: richFormatted
                        textFormat: Text.RichText
                        color: stream === "stderr" ? "#FCA5A5" : Theme.textPrimary
                        font.family: Theme.monoFont
                        font.pixelSize: 12
                        wrapMode: Text.WrapAnywhere
                    }

                    MouseArea {
                        id: lineMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: LogModel.toggleSelectRow(index)
                    }
                }

                EmptyState {
                    anchors.fill: parent
                    visible: LogModel.count === 0
                    title: LogModel.containerId.length === 0 ? "No container selected" : "No logs to display"
                    subtitle: LogModel.containerId.length === 0
                              ? "Click 'Logs' on any container in the Containers page to stream its output here."
                              : "Waiting for log output or matching filter results."
                }
            }
        }
    }
}
