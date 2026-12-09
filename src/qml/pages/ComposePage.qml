import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    Connections {
        target: ComposeModel
        function onOutputReady(title, content) {
            inspectDrawer.openWith(title, content)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXl
        spacing: Theme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingMd

            ColumnLayout {
                spacing: 2
                Text { text: "Docker Compose"; color: Theme.textPrimary; font.pixelSize: 20; font.bold: true }
                Text { text: ComposeModel.count + " detected Compose project(s)"; color: Theme.textSecondary; font.pixelSize: 12 }
            }

            Item { Layout.fillWidth: true }

            ActionButton {
                text: ComposeModel.loading ? "Refreshing..." : "Refresh"
                loading: ComposeModel.loading
                enabled: !ComposeModel.loading
                onClicked: ComposeModel.refresh()
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacingMd
            clip: true
            model: ComposeModel

            delegate: Rectangle {
                required property string name
                required property string workingDir
                required property string configFiles
                required property int totalCount
                required property int runningCount
                required property var containers
                required property bool busy

                width: ListView.view.width
                implicitHeight: cardCol.implicitHeight + 24
                radius: Theme.radiusLg
                color: Theme.bgSurface
                border.width: 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    id: cardCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.spacingMd
                    spacing: Theme.spacingSm

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacingSm

                        ColumnLayout {
                            spacing: 2
                            Layout.fillWidth: true
                            RowLayout {
                                spacing: 8
                                Text { text: name; color: Theme.textPrimary; font.pixelSize: 15; font.bold: true }
                                Rectangle {
                                    height: 20; width: stText.implicitWidth + 12; radius: 10
                                    color: runningCount === totalCount ? Theme.successBg : Theme.warningBg
                                    border.width: 1; border.color: runningCount === totalCount ? Theme.success : Theme.warning
                                    Text {
                                        id: stText; anchors.centerIn: parent
                                        text: runningCount + "/" + totalCount + " running"
                                        color: runningCount === totalCount ? Theme.success : Theme.warning
                                        font.pixelSize: 10
                                    }
                                }
                            }
                            Text {
                                visible: configFiles.length > 0
                                text: configFiles
                                color: Theme.textMuted
                                font.pixelSize: 11
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                            }
                        }

                        TextField {
                            id: profilesField
                            Layout.preferredWidth: 165
                            implicitHeight: 26
                            placeholderText: "Profile(s): dev,debug"
                            placeholderTextColor: Theme.textMuted
                            color: Theme.textPrimary
                            font.pixelSize: 11
                            enabled: !busy
                            background: Rectangle {
                                radius: Theme.radiusSm
                                color: Theme.bgBase
                                border.width: 1
                                border.color: profilesField.activeFocus ? Theme.accent : Theme.borderSubtle
                            }
                        }

                        ActionButton {
                            text: busy ? "Working..." : "Up"
                            compact: true
                            variant: "primary"
                            enabled: !busy
                            loading: busy
                            onClicked: ComposeModel.upProject(name, configFiles, workingDir, profilesField.text)
                        }
                        ActionButton {
                            text: "Start"
                            compact: true
                            variant: "success"
                            enabled: !busy
                            onClicked: ComposeModel.startProject(name, configFiles, workingDir, profilesField.text)
                        }
                        ActionButton {
                            text: "Stop"
                            compact: true
                            variant: "warning"
                            enabled: !busy
                            onClicked: ComposeModel.stopProject(name, configFiles, workingDir, profilesField.text)
                        }
                        ActionButton {
                            text: "Restart"
                            compact: true
                            enabled: !busy
                            onClicked: ComposeModel.restartProject(name, configFiles, workingDir, profilesField.text)
                        }
                        ActionButton {
                            text: "Logs"
                            compact: true
                            onClicked: {
                                inspectDrawer.openLoading("Compose Logs: " + name)
                                ComposeModel.viewProjectLogs(name, configFiles, workingDir, profilesField.text)
                            }
                        }
                        ActionButton {
                            text: "Config"
                            compact: true
                            onClicked: {
                                inspectDrawer.openLoading("Compose Config: " + name)
                                ComposeModel.viewProjectConfig(name, configFiles, workingDir, profilesField.text)
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderSubtle }

                    Repeater {
                        model: containers
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: Theme.spacingMd

                            Text { text: modelData.service.length > 0 ? modelData.service : modelData.name; color: Theme.textPrimary; font.pixelSize: 12; Layout.preferredWidth: 160; elide: Text.ElideRight }
                            Text { text: modelData.name; color: Theme.textSecondary; font.pixelSize: 11; Layout.preferredWidth: 200; elide: Text.ElideRight }
                            Text { text: modelData.state; color: modelData.state === "running" ? Theme.success : Theme.textMuted; font.pixelSize: 11; Layout.preferredWidth: 80 }
                            Text { text: modelData.status; color: Theme.textMuted; font.pixelSize: 11; Layout.fillWidth: true; elide: Text.ElideRight }
                        }
                    }
                }
            }

            EmptyState {
                anchors.fill: parent
                visible: ComposeModel.count === 0
                title: "No Compose projects detected"
                subtitle: "Start a Docker Compose stack to manage its services, logs, and configuration here."
            }
        }
    }

    InspectDrawer {
        id: inspectDrawer
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right
    }
}
