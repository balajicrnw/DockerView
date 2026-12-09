import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    property string pendingRemoveName: ""
    property bool pendingPrune: false

    ConfirmDialog {
        id: confirmDialog
        dialogTitle: page.pendingPrune ? "Prune Unused Volumes" : "Remove Volume"
        message: page.pendingPrune
                 ? "Remove all unused local volumes? Data stored in unused volumes will be permanently deleted."
                 : "Remove volume '" + page.pendingRemoveName + "'? All data in this volume will be lost."
        confirmText: page.pendingPrune ? "Prune Unused" : "Remove"
        destructive: true
        onConfirmed: {
            if (page.pendingPrune) {
                VolumeModel.pruneUnused()
            } else {
                VolumeModel.removeVolume(page.pendingRemoveName)
            }
        }
    }

    Connections {
        target: VolumeModel
        function onInspectReady(title, jsonText) {
            inspectDrawer.openWith(title, jsonText)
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
                Text { text: "Volumes"; color: Theme.textPrimary; font.pixelSize: 20; font.bold: true }
                Text { text: VolumeModel.count + " of " + VolumeModel.totalCount + " volumes"; color: Theme.textSecondary; font.pixelSize: 12 }
            }

            Item { Layout.fillWidth: true }

            TextField {
                Layout.preferredWidth: 220
                implicitHeight: 32
                placeholderText: "Filter volumes..."
                placeholderTextColor: Theme.textMuted
                color: Theme.textPrimary
                font.pixelSize: 12
                onTextChanged: VolumeModel.searchQuery = text
                background: Rectangle { radius: Theme.radiusMd; color: Theme.bgSurface; border.width: 1; border.color: Theme.borderSubtle }
            }

            Button {
                text: "Prune Unused"
                onClicked: {
                    page.pendingPrune = true
                    confirmDialog.open()
                }
                background: Rectangle {
                    implicitWidth: 108; implicitHeight: 32; radius: Theme.radiusMd
                    color: parent.hovered ? Theme.errorBg : Theme.bgSurface
                    border.width: 1; border.color: Theme.error
                }
                contentItem: Text {
                    text: parent.text; color: Theme.error; font.pixelSize: 11; font.bold: true
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
            }

            ActionButton {
                text: VolumeModel.loading ? "Refreshing..." : "Refresh"
                loading: VolumeModel.loading
                enabled: !VolumeModel.loading
                onClicked: VolumeModel.refresh()
            }
        }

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

                Rectangle {
                    Layout.fillWidth: true; height: 34; color: Theme.bgElevated
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: Theme.spacingMd; anchors.rightMargin: Theme.spacingMd; spacing: Theme.spacingSm
                        Text { text: "Name"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 220 }
                        Text { text: "Driver"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 80 }
                        Text { text: "Mountpoint"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.fillWidth: true }
                        Text { text: "Status"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 80 }
                        Text { text: "Actions"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 110; horizontalAlignment: Text.AlignRight }
                    }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: VolumeModel
                    delegate: Rectangle {
                        required property string name
                        required property string driver
                        required property string mountpoint
                        required property bool inUse

                        width: ListView.view.width; height: 42
                        color: rowHover.containsMouse ? Theme.bgHover : "transparent"
                        MouseArea { id: rowHover; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: Theme.spacingMd; anchors.rightMargin: Theme.spacingMd; spacing: Theme.spacingSm
                            Text { text: name; color: Theme.textPrimary; font.pixelSize: 12; font.weight: Font.Medium; Layout.preferredWidth: 220; elide: Text.ElideRight }
                            Text { text: driver; color: Theme.textSecondary; font.pixelSize: 11; Layout.preferredWidth: 80 }
                            Text { text: mountpoint; color: Theme.textMuted; font.pixelSize: 11; font.family: Theme.monoFont; Layout.fillWidth: true; elide: Text.ElideMiddle }
                            Item {
                                Layout.preferredWidth: 80; height: 22
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    height: 20; width: useLbl.implicitWidth + 12; radius: 10
                                    color: inUse ? Theme.successBg : Theme.bgElevated
                                    border.width: 1; border.color: inUse ? Theme.success : Theme.borderSubtle
                                    Text { id: useLbl; anchors.centerIn: parent; text: inUse ? "In Use" : "Unused"; color: inUse ? Theme.success : Theme.textMuted; font.pixelSize: 10 }
                                }
                            }
                            RowLayout {
                                Layout.preferredWidth: 110; spacing: 4
                                Item { Layout.fillWidth: true }
                                Button {
                                    text: "Inspect"
                                    onClicked: {
                                        inspectDrawer.openLoading("Inspect Volume: " + name)
                                        VolumeModel.inspectVolume(name)
                                    }
                                    background: Rectangle { implicitWidth: 52; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.bgHover : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle }
                                    contentItem: Text { text: parent.text; color: Theme.textPrimary; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                                Button {
                                    text: "✕"
                                    onClicked: {
                                        page.pendingPrune = false
                                        page.pendingRemoveName = name
                                        confirmDialog.open()
                                    }
                                    background: Rectangle { implicitWidth: 26; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.errorBg : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle }
                                    contentItem: Text { text: parent.text; color: Theme.error; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                            }
                        }
                        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle; opacity: 0.45 }
                    }

                    EmptyState {
                        anchors.fill: parent
                        visible: VolumeModel.count === 0
                        title: "No volumes found"
                        subtitle: "Docker volumes created by containers or Compose stacks will appear here."
                    }
                }
            }
        }
    }

    InspectDrawer {
        id: inspectDrawer
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right
    }
}
