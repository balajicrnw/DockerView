import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    signal openLogsRequested(string containerId, string containerName)
    signal openTerminalRequested(string containerId, string containerName)

    property string pendingRemoveId: ""
    property string pendingRemoveName: ""
    property bool pendingBulkRemove: false

    ConfirmDialog {
        id: removeConfirm
        dialogTitle: page.pendingBulkRemove ? "Remove Selected Containers" : "Remove Container"
        message: page.pendingBulkRemove
                 ? "Force remove " + ContainerModel.selectedCount + " selected container(s)? This cannot be undone."
                 : "Force remove container '" + page.pendingRemoveName + "'? This cannot be undone."
        confirmText: "Remove"
        destructive: true
        onConfirmed: {
            if (page.pendingBulkRemove) {
                ContainerModel.runBulkAction("remove")
            } else {
                ContainerModel.removeContainer(page.pendingRemoveId, page.pendingRemoveName)
            }
        }
    }

    Connections {
        target: ContainerModel
        function onInspectReady(title, jsonText) {
            inspectDrawer.openWith(title, jsonText)
        }
    }

    Shortcut {
        sequence: "Ctrl+F"
        onActivated: searchField.forceActiveFocus()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXl
        spacing: Theme.spacingMd

        // Header & Search/Filter Toolbar
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingMd

            ColumnLayout {
                spacing: 2
                Text {
                    text: "Containers"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.bold: true
                }
                Text {
                    text: ContainerModel.count + " of " + ContainerModel.totalCount + " shown"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            // Status Filter Chips
            Repeater {
                model: [
                    { key: "all", label: "All" },
                    { key: "running", label: "Running" },
                    { key: "stopped", label: "Stopped" },
                    { key: "paused", label: "Paused" }
                ]
                delegate: Button {
                    required property var modelData
                    text: modelData.label
                    onClicked: ContainerModel.statusFilter = modelData.key
                    background: Rectangle {
                        implicitHeight: 30
                        implicitWidth: chipText.implicitWidth + 20
                        radius: Theme.radiusMd
                        color: ContainerModel.statusFilter === modelData.key ? Theme.bgSelected : Theme.bgSurface
                        border.width: 1
                        border.color: ContainerModel.statusFilter === modelData.key ? Theme.accent : Theme.borderSubtle
                    }
                    contentItem: Text {
                        id: chipText
                        text: parent.text
                        color: ContainerModel.statusFilter === modelData.key ? Theme.textPrimary : Theme.textSecondary
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            TextField {
                id: searchField
                Layout.preferredWidth: 240
                implicitHeight: 32
                placeholderText: "Search name, ID, image, port..."
                placeholderTextColor: Theme.textMuted
                color: Theme.textPrimary
                font.pixelSize: 12
                onTextChanged: ContainerModel.searchQuery = text
                background: Rectangle {
                    radius: Theme.radiusMd
                    color: Theme.bgSurface
                    border.width: 1
                    border.color: searchField.activeFocus ? Theme.accent : Theme.borderSubtle
                }
            }

            ActionButton {
                text: ContainerModel.loading ? "Refreshing..." : "Refresh"
                loading: ContainerModel.loading
                enabled: !ContainerModel.loading
                onClicked: ContainerModel.refresh()
            }
        }

        // Inline Action Error Alert
        Rectangle {
            Layout.fillWidth: true
            height: visible ? 38 : 0
            visible: ContainerModel.lastError.length > 0
            radius: Theme.radiusMd
            color: Theme.errorBg
            border.width: 1
            border.color: Theme.error

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingMd
                spacing: Theme.spacingSm

                Text {
                    text: "!"
                    color: Theme.error
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    text: ContainerModel.lastError
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                ActionButton {
                    text: "Dismiss"
                    compact: true
                    onClicked: ContainerModel.clearError()
                }
            }
        }

        // Bulk Action Bar (visible when rows selected)
        Rectangle {
            Layout.fillWidth: true
            height: visible ? 40 : 0
            visible: ContainerModel.selectedCount > 0
            radius: Theme.radiusMd
            color: Theme.bgSelected
            border.width: 1
            border.color: Theme.accent

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingMd
                spacing: Theme.spacingSm

                Text {
                    text: ContainerModel.selectedCount + " selected"
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    font.bold: true
                }
                Item { Layout.fillWidth: true }

                ActionButton { text: "Start"; compact: true; variant: "success"; onClicked: ContainerModel.runBulkAction("start") }
                ActionButton { text: "Stop"; compact: true; variant: "warning"; onClicked: ContainerModel.runBulkAction("stop") }
                ActionButton { text: "Restart"; compact: true; onClicked: ContainerModel.runBulkAction("restart") }
                ActionButton {
                    text: "Remove"
                    compact: true
                    variant: "danger"
                    onClicked: {
                        page.pendingBulkRemove = true
                        removeConfirm.open()
                    }
                }
                ActionButton { text: "Clear"; compact: true; onClicked: ContainerModel.clearSelection() }
            }
        }

        // Table Container
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.bgSurface
            border.width: 1
            border.color: Theme.borderSubtle
            clip: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Sortable Column Header
                Rectangle {
                    Layout.fillWidth: true
                    height: 34
                    color: Theme.bgElevated

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.spacingMd
                        anchors.rightMargin: Theme.spacingMd
                        spacing: Theme.spacingSm

                        CheckBox {
                            checked: ContainerModel.count > 0 && ContainerModel.selectedCount === ContainerModel.count
                            onClicked: ContainerModel.selectAllVisible(checked)
                        }

                        Repeater {
                            model: [
                                { key: "name", label: "Name / ID", width: 190 },
                                { key: "image", label: "Image", width: 200 },
                                { key: "state", label: "State", width: 110 },
                                { key: "ports", label: "Ports", width: 130 },
                                { key: "cpu", label: "CPU", width: 64 },
                                { key: "mem", label: "Memory", width: 84 },
                                { key: "created", label: "Created", width: 120 }
                            ]
                            delegate: Text {
                                required property var modelData
                                text: modelData.label + (ContainerModel.sortKey === modelData.key ? (ContainerModel.sortAscending ? " ▲" : " ▼") : "")
                                color: ContainerModel.sortKey === modelData.key ? Theme.textPrimary : Theme.textSecondary
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                Layout.preferredWidth: modelData.width
                                Layout.fillWidth: modelData.key === "image"
                                elide: Text.ElideRight

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        if (modelData.key !== "ports") {
                                            ContainerModel.sortBy(modelData.key)
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            text: "Actions"
                            color: Theme.textSecondary
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            Layout.preferredWidth: 340
                            horizontalAlignment: Text.AlignRight
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        height: 1
                        color: Theme.borderSubtle
                    }
                }

                // Rows
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: ContainerModel

                    delegate: Rectangle {
                        id: rowItem
                        required property string containerId
                        required property string shortId
                        required property string name
                        required property string image
                        required property string state
                        required property string status
                        required property string createdText
                        required property string portsText
                        required property double cpuPercent
                        required property string memText
                        required property bool selected
                        required property bool busy
                        required property string pendingAction

                        width: ListView.view.width
                        height: 44
                        color: selected ? Theme.bgSelected : (rowMouse.containsMouse ? Theme.bgHover : "transparent")

                        MouseArea {
                            id: rowMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.NoButton
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacingMd
                            anchors.rightMargin: Theme.spacingMd
                            spacing: Theme.spacingSm

                            CheckBox {
                                checked: rowItem.selected
                                onClicked: ContainerModel.toggleSelect(rowItem.containerId)
                            }

                            ColumnLayout {
                                Layout.preferredWidth: 190
                                spacing: 1
                                Text {
                                    text: rowItem.name
                                    color: Theme.textPrimary
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: rowItem.shortId
                                    color: Theme.textMuted
                                    font.pixelSize: 10
                                    font.family: Theme.monoFont
                                }
                            }

                            Text {
                                text: rowItem.image
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                Layout.preferredWidth: 200
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }

                            // State pill (or inline loading pill when busy)
                            Item {
                                Layout.preferredWidth: 110
                                height: 22
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    height: 20
                                    width: Math.min(parent.width, stateRow.implicitWidth + 14)
                                    radius: 10
                                    color: rowItem.busy
                                           ? Theme.infoBg
                                           : (rowItem.state === "running"
                                              ? Theme.successBg
                                              : (rowItem.state === "paused" ? Theme.warningBg : Theme.bgElevated))
                                    border.width: 1
                                    border.color: rowItem.busy
                                                  ? Theme.info
                                                  : (rowItem.state === "running"
                                                     ? Theme.success
                                                     : (rowItem.state === "paused" ? Theme.warning : Theme.borderSubtle))

                                    RowLayout {
                                        id: stateRow
                                        anchors.centerIn: parent
                                        spacing: 4

                                        BusyIndicator {
                                            visible: rowItem.busy
                                            running: rowItem.busy
                                            implicitWidth: 12
                                            implicitHeight: 12
                                        }

                                        Text {
                                            text: rowItem.busy ? rowItem.pendingAction : rowItem.state
                                            color: rowItem.busy
                                                   ? Theme.info
                                                   : (rowItem.state === "running"
                                                      ? Theme.success
                                                      : (rowItem.state === "paused" ? Theme.warning : Theme.textSecondary))
                                            font.pixelSize: 10
                                            font.weight: Font.DemiBold
                                        }
                                    }
                                }
                            }

                            Text {
                                text: rowItem.portsText
                                color: Theme.textSecondary
                                font.pixelSize: 11
                                font.family: Theme.monoFont
                                Layout.preferredWidth: 130
                                elide: Text.ElideRight
                            }

                            Text {
                                text: rowItem.state === "running" ? rowItem.cpuPercent.toFixed(1) + "%" : "-"
                                color: Theme.textPrimary
                                font.pixelSize: 11
                                font.family: Theme.monoFont
                                Layout.preferredWidth: 64
                            }

                            Text {
                                text: rowItem.memText
                                color: Theme.textPrimary
                                font.pixelSize: 11
                                font.family: Theme.monoFont
                                Layout.preferredWidth: 84
                            }

                            Text {
                                text: rowItem.createdText
                                color: Theme.textMuted
                                font.pixelSize: 11
                                Layout.preferredWidth: 120
                                elide: Text.ElideRight
                            }

                            RowLayout {
                                Layout.preferredWidth: 340
                                spacing: 4
                                Item { Layout.fillWidth: true }

                                ActionButton {
                                    text: rowItem.state === "running" ? "Stop" : "Start"
                                    compact: true
                                    variant: rowItem.state === "running" ? "warning" : "success"
                                    enabled: !rowItem.busy
                                    loading: rowItem.busy && (rowItem.pendingAction === "Starting..." || rowItem.pendingAction === "Stopping...")
                                    onClicked: {
                                        if (rowItem.state === "running") {
                                            ContainerModel.stopContainer(rowItem.containerId, rowItem.name)
                                        } else {
                                            ContainerModel.startContainer(rowItem.containerId, rowItem.name)
                                        }
                                    }
                                }

                                ActionButton {
                                    text: "Restart"
                                    compact: true
                                    enabled: !rowItem.busy
                                    loading: rowItem.busy && rowItem.pendingAction === "Restarting..."
                                    onClicked: ContainerModel.restartContainer(rowItem.containerId, rowItem.name)
                                }

                                ActionButton {
                                    text: rowItem.state === "paused" ? "Resume" : "Pause"
                                    compact: true
                                    enabled: !rowItem.busy && (rowItem.state === "running" || rowItem.state === "paused")
                                    loading: rowItem.busy && (rowItem.pendingAction === "Pausing..." || rowItem.pendingAction === "Resuming...")
                                    onClicked: {
                                        if (rowItem.state === "paused") {
                                            ContainerModel.unpauseContainer(rowItem.containerId, rowItem.name)
                                        } else {
                                            ContainerModel.pauseContainer(rowItem.containerId, rowItem.name)
                                        }
                                    }
                                }

                                ActionButton {
                                    text: "Inspect"
                                    compact: true
                                    onClicked: {
                                        inspectDrawer.openLoading("Inspect: " + rowItem.name)
                                        ContainerModel.inspectContainer(rowItem.containerId, rowItem.name)
                                    }
                                }

                                ActionButton {
                                    text: "Logs"
                                    compact: true
                                    onClicked: page.openLogsRequested(rowItem.containerId, rowItem.name)
                                }

                                ActionButton {
                                    text: ">_"
                                    compact: true
                                    enabled: rowItem.state === "running" && !rowItem.busy
                                    onClicked: page.openTerminalRequested(rowItem.containerId, rowItem.name)
                                }

                                ActionButton {
                                    text: "✕"
                                    compact: true
                                    variant: "danger"
                                    enabled: !rowItem.busy
                                    loading: rowItem.busy && rowItem.pendingAction === "Removing..."
                                    onClicked: {
                                        page.pendingBulkRemove = false
                                        page.pendingRemoveId = rowItem.containerId
                                        page.pendingRemoveName = rowItem.name
                                        removeConfirm.open()
                                    }
                                }
                            }
                        }

                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: 1
                            color: Theme.borderSubtle
                            opacity: 0.45
                        }
                    }

                    EmptyState {
                        anchors.fill: parent
                        visible: ContainerModel.count === 0
                        title: ContainerModel.totalCount === 0 ? "No containers found" : "No matching containers"
                        subtitle: ContainerModel.totalCount === 0
                                  ? "Create or run a container on your local Docker Engine to see it here."
                                  : "Try clearing your search query or switching the status filter."
                    }
                }
            }
        }
    }

    InspectDrawer {
        id: inspectDrawer
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
    }
}
