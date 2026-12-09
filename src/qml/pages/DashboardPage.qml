import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXl
        spacing: Theme.spacingLg

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingMd

            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                Text {
                    text: "Dashboard"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.bold: true
                }
                Text {
                    text: Dashboard.engineConnected
                          ? "Docker Engine v" + Dashboard.engineVersion + " • " + Dashboard.osName + " (" + Dashboard.architecture + ")"
                          : "Waiting for Docker Engine..."
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            Text {
                visible: Dashboard.lastUpdatedText.length > 0
                text: "Updated " + Dashboard.lastUpdatedText
                color: Theme.textMuted
                font.pixelSize: 11
            }

            Button {
                text: Dashboard.autoRefresh ? "Auto: 3s (On)" : "Auto: Paused"
                onClicked: Dashboard.autoRefresh = !Dashboard.autoRefresh
                background: Rectangle {
                    implicitWidth: 112
                    implicitHeight: 30
                    radius: Theme.radiusMd
                    color: parent.hovered ? Theme.bgHover : Theme.bgSurface
                    border.width: 1
                    border.color: Dashboard.autoRefresh ? Theme.accent : Theme.borderSubtle
                }
                contentItem: Text {
                    text: parent.text
                    color: Dashboard.autoRefresh ? Theme.accentHover : Theme.textSecondary
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            ActionButton {
                text: Dashboard.loading ? "Refreshing..." : "Refresh"
                loading: Dashboard.loading
                enabled: !Dashboard.loading
                onClicked: Dashboard.refreshNow()
            }
        }

        // Top KPI Cards
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: Theme.spacingMd
            rowSpacing: Theme.spacingMd

            KpiCard {
                Layout.fillWidth: true
                label: "Total Containers"
                value: Dashboard.totalContainers.toString()
                subtext: Dashboard.runningContainers + " running • " + Dashboard.stoppedContainers + " stopped"
                accentColor: Theme.accent
            }
            KpiCard {
                Layout.fillWidth: true
                label: "Running"
                value: Dashboard.runningContainers.toString()
                subtext: Dashboard.pausedContainers + " paused"
                accentColor: Theme.success
            }
            KpiCard {
                Layout.fillWidth: true
                label: "Stopped / Paused"
                value: (Dashboard.stoppedContainers + Dashboard.pausedContainers).toString()
                subtext: Dashboard.stoppedContainers + " exited • " + Dashboard.pausedContainers + " paused"
                accentColor: Theme.warning
            }
            KpiCard {
                Layout.fillWidth: true
                label: "Images • Vols • Nets"
                value: Dashboard.totalImages + " / " + Dashboard.totalVolumes + " / " + Dashboard.totalNetworks
                subtext: "Local Docker resources"
                accentColor: Theme.info
            }
        }

        // Resource Usage Row
        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: Theme.spacingMd

            // CPU Card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 96
                radius: Theme.radiusLg
                color: Theme.bgSurface
                border.width: 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingMd
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Container CPU"; color: Theme.textSecondary; font.pixelSize: 11; Layout.fillWidth: true }
                        Text { text: Dashboard.cpuCount + " cores"; color: Theme.textMuted; font.pixelSize: 11 }
                    }
                    Text {
                        text: Dashboard.totalCpuPercent.toFixed(1) + " %"
                        color: Theme.textPrimary
                        font.pixelSize: 20
                        font.bold: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        height: 6
                        radius: 3
                        color: Theme.bgBase
                        Rectangle {
                            width: parent.width * Math.min(1.0, Dashboard.totalCpuPercent / Math.max(1, Dashboard.cpuCount * 100.0))
                            height: parent.height
                            radius: 3
                            color: Theme.accent
                        }
                    }
                }
            }

            // Memory Card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 96
                radius: Theme.radiusLg
                color: Theme.bgSurface
                border.width: 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingMd
                    spacing: 6

                    Text { text: "Container Memory"; color: Theme.textSecondary; font.pixelSize: 11 }
                    Text {
                        text: Dashboard.memoryText
                        color: Theme.textPrimary
                        font.pixelSize: 16
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        height: 6
                        radius: 3
                        color: Theme.bgBase
                        Rectangle {
                            width: parent.width * (Dashboard.totalMemoryBytes > 0 ? Math.min(1.0, Dashboard.usedMemoryBytes / Dashboard.totalMemoryBytes) : 0)
                            height: parent.height
                            radius: 3
                            color: Theme.success
                        }
                    }
                }
            }

            // Disk Card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 96
                radius: Theme.radiusLg
                color: Theme.bgSurface
                border.width: 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingMd
                    spacing: 6

                    Text { text: "Docker Disk Usage"; color: Theme.textSecondary; font.pixelSize: 11 }
                    Text {
                        text: Dashboard.diskUsageText
                        color: Theme.textPrimary
                        font.pixelSize: 20
                        font.bold: true
                    }
                    Text {
                        text: "Reclaimable volumes: " + Dashboard.diskReclaimableText
                        color: Theme.textMuted
                        font.pixelSize: 11
                    }
                }
            }
        }

        // Top Resource-Consuming Containers
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.bgSurface
            border.width: 1
            border.color: Theme.borderSubtle

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingMd
                spacing: Theme.spacingSm

                Text {
                    text: "Top Resource-Consuming Containers"
                    color: Theme.textPrimary
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderSubtle }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: Dashboard.topContainers

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        height: 36
                        color: "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacingSm
                            anchors.rightMargin: Theme.spacingSm
                            spacing: Theme.spacingMd

                            Text {
                                text: modelData.name
                                color: Theme.textPrimary
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                Layout.preferredWidth: 200
                                elide: Text.ElideRight
                            }
                            Text {
                                text: modelData.image
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                            Text {
                                text: "CPU " + modelData.cpuPercent.toFixed(1) + "%"
                                color: Theme.accentHover
                                font.pixelSize: 12
                                font.family: Theme.monoFont
                                Layout.preferredWidth: 90
                                horizontalAlignment: Text.AlignRight
                            }
                            Text {
                                text: modelData.memText
                                color: Theme.textPrimary
                                font.pixelSize: 12
                                font.family: Theme.monoFont
                                Layout.preferredWidth: 90
                                horizontalAlignment: Text.AlignRight
                            }
                        }

                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: 1
                            color: Theme.borderSubtle
                            opacity: 0.5
                        }
                    }

                    EmptyState {
                        anchors.fill: parent
                        visible: Dashboard.topContainers.length === 0
                        title: "No running containers"
                        subtitle: "Start a container to see live CPU and memory usage here."
                    }
                }
            }
        }
    }
}
