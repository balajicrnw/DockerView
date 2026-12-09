import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    property string pendingRemoveId: ""
    property string pendingRemoveName: ""

    ConfirmDialog {
        id: removeConfirm
        dialogTitle: "Remove Network"
        message: "Remove Docker network '" + page.pendingRemoveName + "'?"
        confirmText: "Remove"
        destructive: true
        onConfirmed: NetworkModel.removeNetwork(page.pendingRemoveId, page.pendingRemoveName)
    }

    Dialog {
        id: createDialog
        modal: true
        anchors.centerIn: parent
        width: 400
        closePolicy: Popup.CloseOnEscape

        background: Rectangle { color: Theme.bgElevated; radius: Theme.radiusLg; border.width: 1; border.color: Theme.borderStrong }
        header: Item {
            implicitHeight: 44
            Text { anchors.left: parent.left; anchors.leftMargin: Theme.spacingLg; anchors.verticalCenter: parent.verticalCenter; text: "Create Docker Network"; color: Theme.textPrimary; font.pixelSize: 15; font.bold: true }
        }
        contentItem: ColumnLayout {
            spacing: Theme.spacingMd
            Text { text: "Network Name"; color: Theme.textSecondary; font.pixelSize: 11 }
            TextField {
                id: netNameField
                Layout.fillWidth: true; implicitHeight: 32
                placeholderText: "e.g. app-network"
                placeholderTextColor: Theme.textMuted; color: Theme.textPrimary; font.pixelSize: 12
                background: Rectangle { radius: Theme.radiusSm; color: Theme.bgBase; border.width: 1; border.color: Theme.borderSubtle }
            }
            Text { text: "Driver"; color: Theme.textSecondary; font.pixelSize: 11 }
            ComboBox {
                id: driverCombo
                Layout.fillWidth: true; implicitHeight: 32
                model: ["bridge", "overlay", "macvlan", "ipvlan"]
                background: Rectangle { radius: Theme.radiusSm; color: Theme.bgBase; border.width: 1; border.color: Theme.borderSubtle }
                contentItem: Text { leftPadding: 10; text: driverCombo.displayText; color: Theme.textPrimary; font.pixelSize: 12; verticalAlignment: Text.AlignVCenter }
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button { text: "Cancel"; onClicked: createDialog.reject() }
                Button {
                    text: "Create"
                    enabled: netNameField.text.trim().length > 0
                    onClicked: {
                        NetworkModel.createNetwork(netNameField.text, driverCombo.currentText)
                        netNameField.clear()
                        createDialog.accept()
                    }
                }
            }
        }
    }

    Connections {
        target: NetworkModel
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
                Text { text: "Networks"; color: Theme.textPrimary; font.pixelSize: 20; font.bold: true }
                Text { text: NetworkModel.count + " of " + NetworkModel.totalCount + " networks"; color: Theme.textSecondary; font.pixelSize: 12 }
            }

            Item { Layout.fillWidth: true }

            TextField {
                Layout.preferredWidth: 220; implicitHeight: 32
                placeholderText: "Filter networks..."
                placeholderTextColor: Theme.textMuted; color: Theme.textPrimary; font.pixelSize: 12
                onTextChanged: NetworkModel.searchQuery = text
                background: Rectangle { radius: Theme.radiusMd; color: Theme.bgSurface; border.width: 1; border.color: Theme.borderSubtle }
            }

            Button {
                text: "+ Create Network"
                onClicked: createDialog.open()
                background: Rectangle { implicitWidth: 124; implicitHeight: 32; radius: Theme.radiusMd; color: parent.hovered ? Theme.accentHover : Theme.accent }
                contentItem: Text { text: parent.text; color: "#FFFFFF"; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }

            ActionButton {
                text: NetworkModel.loading ? "Refreshing..." : "Refresh"
                loading: NetworkModel.loading
                enabled: !NetworkModel.loading
                onClicked: NetworkModel.refresh()
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            radius: Theme.radiusLg; color: Theme.bgSurface; border.width: 1; border.color: Theme.borderSubtle; clip: true

            ColumnLayout {
                anchors.fill: parent; spacing: 0

                Rectangle {
                    Layout.fillWidth: true; height: 34; color: Theme.bgElevated
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: Theme.spacingMd; anchors.rightMargin: Theme.spacingMd; spacing: Theme.spacingSm
                        Text { text: "Name"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 180 }
                        Text { text: "Network ID"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 115 }
                        Text { text: "Driver"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 80 }
                        Text { text: "Connected Containers"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.fillWidth: true }
                        Text { text: "Actions"; color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.preferredWidth: 110; horizontalAlignment: Text.AlignRight }
                    }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: NetworkModel
                    delegate: Rectangle {
                        required property string networkId
                        required property string shortId
                        required property string name
                        required property string driver
                        required property string containersText

                        width: ListView.view.width; height: 42
                        color: rowHover.containsMouse ? Theme.bgHover : "transparent"
                        MouseArea { id: rowHover; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: Theme.spacingMd; anchors.rightMargin: Theme.spacingMd; spacing: Theme.spacingSm
                            Text { text: name; color: Theme.textPrimary; font.pixelSize: 12; font.weight: Font.Medium; Layout.preferredWidth: 180; elide: Text.ElideRight }
                            Text { text: shortId; color: Theme.textMuted; font.pixelSize: 11; font.family: Theme.monoFont; Layout.preferredWidth: 115 }
                            Text { text: driver; color: Theme.accentHover; font.pixelSize: 11; Layout.preferredWidth: 80 }
                            Text { text: containersText; color: Theme.textSecondary; font.pixelSize: 11; Layout.fillWidth: true; elide: Text.ElideRight }

                            RowLayout {
                                Layout.preferredWidth: 110; spacing: 4
                                Item { Layout.fillWidth: true }
                                Button {
                                    text: "Inspect"
                                    onClicked: {
                                        inspectDrawer.openLoading("Inspect Network: " + name)
                                        NetworkModel.inspectNetwork(networkId, name)
                                    }
                                    background: Rectangle { implicitWidth: 52; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.bgHover : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle }
                                    contentItem: Text { text: parent.text; color: Theme.textPrimary; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                                Button {
                                    text: "✕"
                                    enabled: name !== "bridge" && name !== "host" && name !== "none"
                                    onClicked: {
                                        page.pendingRemoveId = networkId
                                        page.pendingRemoveName = name
                                        removeConfirm.open()
                                    }
                                    background: Rectangle { implicitWidth: 26; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.errorBg : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle; opacity: parent.enabled ? 1.0 : 0.35 }
                                    contentItem: Text { text: parent.text; color: Theme.error; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                            }
                        }
                        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle; opacity: 0.45 }
                    }

                    EmptyState {
                        anchors.fill: parent
                        visible: NetworkModel.count === 0
                        title: "No networks found"
                        subtitle: "Create a custom Docker network or refresh to load networks."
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
