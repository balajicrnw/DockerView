import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Item {
    id: page

    property string pendingRemoveId: ""
    property string pendingRemoveLabel: ""

    ConfirmDialog {
        id: removeConfirm
        dialogTitle: "Remove Image"
        message: "Remove image '" + page.pendingRemoveLabel + "'? Containers using this image may prevent removal."
        confirmText: "Remove"
        destructive: true
        onConfirmed: ImageModel.removeImage(page.pendingRemoveId, page.pendingRemoveLabel)
    }

    Dialog {
        id: registryDialog
        modal: true
        anchors.centerIn: parent
        width: 560
        height: 440
        closePolicy: Popup.CloseOnEscape

        background: Rectangle {
            color: Theme.bgElevated
            radius: Theme.radiusLg
            border.width: 1
            border.color: Theme.borderStrong
        }

        header: Item {
            implicitHeight: 48
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLg
                anchors.rightMargin: Theme.spacingLg
                Text {
                    text: "Docker Hub Registry Search"
                    color: Theme.textPrimary
                    font.pixelSize: 15
                    font.bold: true
                    Layout.fillWidth: true
                }
                Rectangle {
                    height: 20; width: 54; radius: 10
                    color: Theme.infoBg; border.width: 1; border.color: Theme.info
                    Text { anchors.centerIn: parent; text: "Online"; color: Theme.info; font.pixelSize: 10; font.bold: true }
                }
            }
        }

        contentItem: ColumnLayout {
            spacing: Theme.spacingMd

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSm
                TextField {
                    id: regSearchField
                    Layout.fillWidth: true
                    implicitHeight: 32
                    placeholderText: "Search Docker Hub (e.g. nginx, postgres, redis)..."
                    placeholderTextColor: Theme.textMuted
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    onAccepted: ImageModel.searchRegistry(text)
                    background: Rectangle {
                        radius: Theme.radiusMd; color: Theme.bgSurface
                        border.width: 1; border.color: Theme.borderSubtle
                    }
                }
                Button {
                    text: ImageModel.searchingRegistry ? "Searching..." : "Search"
                    enabled: !ImageModel.searchingRegistry
                    onClicked: ImageModel.searchRegistry(regSearchField.text)
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: ImageModel.registryResults
                delegate: Rectangle {
                    required property var modelData
                    width: ListView.view.width
                    height: 52
                    color: "transparent"

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: Theme.spacingSm

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                spacing: 6
                                Text { text: modelData.name; color: Theme.textPrimary; font.pixelSize: 12; font.bold: true }
                                Text {
                                    visible: modelData.official
                                    text: "Official"
                                    color: Theme.success
                                    font.pixelSize: 10
                                }
                                Text { text: "★ " + modelData.stars; color: Theme.textMuted; font.pixelSize: 10 }
                            }
                            Text {
                                text: modelData.description
                                color: Theme.textSecondary
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Button {
                            text: "Pull"
                            enabled: !ImageModel.pulling
                            onClicked: {
                                ImageModel.pullImage(modelData.name)
                                registryDialog.close()
                            }
                        }
                    }

                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle; opacity: 0.4 }
                }

                EmptyState {
                    anchors.fill: parent
                    visible: ImageModel.registryResults.length === 0
                    title: "Search Docker Hub"
                    subtitle: "Requires an active internet connection. Offline errors are handled gracefully."
                }
            }
        }
    }

    Connections {
        target: ImageModel
        function onInspectReady(title, content) {
            inspectDrawer.openWith(title, content)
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
                    text: "Images (Local)"
                    color: Theme.textPrimary
                    font.pixelSize: 20
                    font.bold: true
                }
                Text {
                    text: ImageModel.count + " of " + ImageModel.totalCount + " local images • Works offline"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            TextField {
                Layout.preferredWidth: 210
                implicitHeight: 32
                placeholderText: "Filter local images..."
                placeholderTextColor: Theme.textMuted
                color: Theme.textPrimary
                font.pixelSize: 12
                onTextChanged: ImageModel.searchQuery = text
                background: Rectangle {
                    radius: Theme.radiusMd; color: Theme.bgSurface
                    border.width: 1; border.color: Theme.borderSubtle
                }
            }

            Button {
                text: "Registry Search (Online)"
                onClicked: registryDialog.open()
                background: Rectangle {
                    implicitWidth: 162; implicitHeight: 32; radius: Theme.radiusMd
                    color: parent.hovered ? Theme.bgHover : Theme.bgSurface
                    border.width: 1; border.color: Theme.info
                }
                contentItem: Text {
                    text: parent.text; color: Theme.info; font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
            }

            ActionButton {
                text: ImageModel.loading ? "Refreshing..." : "Refresh"
                loading: ImageModel.loading
                enabled: !ImageModel.loading
                onClicked: ImageModel.refresh()
            }
        }

        // Online Pull Bar
        Rectangle {
            Layout.fillWidth: true
            height: 46
            radius: Theme.radiusMd
            color: Theme.bgSurface
            border.width: 1
            border.color: Theme.borderSubtle

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingMd
                spacing: Theme.spacingSm

                Rectangle {
                    height: 20; width: 52; radius: 10
                    color: Theme.infoBg; border.width: 1; border.color: Theme.info
                    Text { anchors.centerIn: parent; text: "Online"; color: Theme.info; font.pixelSize: 10; font.bold: true }
                }

                TextField {
                    id: pullField
                    Layout.fillWidth: true
                    implicitHeight: 30
                    placeholderText: "Pull image by name:tag (e.g. alpine:latest, nginx:alpine) — requires internet"
                    placeholderTextColor: Theme.textMuted
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    enabled: !ImageModel.pulling
                    onAccepted: ImageModel.pullImage(text)
                    background: Rectangle {
                        radius: Theme.radiusSm; color: Theme.bgBase
                        border.width: 1; border.color: Theme.borderSubtle
                    }
                }

                Text {
                    visible: ImageModel.pulling
                    text: ImageModel.pullStatus
                    color: Theme.accentHover
                    font.pixelSize: 11
                    Layout.maximumWidth: 240
                    elide: Text.ElideRight
                }

                Button {
                    text: ImageModel.pulling ? "Pulling..." : "Pull Image"
                    enabled: !ImageModel.pulling && pullField.text.trim().length > 0
                    onClicked: ImageModel.pullImage(pullField.text)
                    background: Rectangle {
                        implicitWidth: 94; implicitHeight: 30; radius: Theme.radiusSm
                        color: parent.enabled ? (parent.hovered ? Theme.accentHover : Theme.accent) : Theme.bgElevated
                    }
                    contentItem: Text {
                        text: parent.text; color: parent.enabled ? "#FFFFFF" : Theme.textMuted
                        font.pixelSize: 11; font.bold: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }

        // Local Images Table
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
                    Layout.fillWidth: true
                    height: 34
                    color: Theme.bgElevated

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.spacingMd
                        anchors.rightMargin: Theme.spacingMd
                        spacing: Theme.spacingSm

                        Repeater {
                            model: [
                                { key: "repository", label: "Repository", width: 240 },
                                { key: "tag", label: "Tag", width: 120 },
                                { key: "id", label: "Image ID", width: 120 },
                                { key: "size", label: "Size", width: 90 },
                                { key: "created", label: "Created", width: 130 }
                            ]
                            delegate: Text {
                                required property var modelData
                                text: modelData.label + (ImageModel.sortKey === modelData.key ? (ImageModel.sortAscending ? " ▲" : " ▼") : "")
                                color: ImageModel.sortKey === modelData.key ? Theme.textPrimary : Theme.textSecondary
                                font.pixelSize: 11; font.weight: Font.DemiBold
                                Layout.preferredWidth: modelData.width
                                Layout.fillWidth: modelData.key === "repository"
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: { if (modelData.key !== "id") ImageModel.sortBy(modelData.key) }
                                }
                            }
                        }

                        Text {
                            text: "Actions"
                            color: Theme.textSecondary; font.pixelSize: 11; font.weight: Font.DemiBold
                            Layout.preferredWidth: 190
                            horizontalAlignment: Text.AlignRight
                        }
                    }

                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: Theme.borderSubtle }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: ImageModel

                    delegate: Rectangle {
                        required property string imageId
                        required property string shortId
                        required property string repository
                        required property string tag
                        required property string sizeText
                        required property string createdText

                        width: ListView.view.width
                        height: 40
                        color: rowHover.containsMouse ? Theme.bgHover : "transparent"
                        MouseArea { id: rowHover; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacingMd
                            anchors.rightMargin: Theme.spacingMd
                            spacing: Theme.spacingSm

                            Text { text: repository; color: Theme.textPrimary; font.pixelSize: 12; font.weight: Font.Medium; Layout.preferredWidth: 240; Layout.fillWidth: true; elide: Text.ElideRight }
                            Text { text: tag; color: Theme.accentHover; font.pixelSize: 12; font.family: Theme.monoFont; Layout.preferredWidth: 120; elide: Text.ElideRight }
                            Text { text: shortId; color: Theme.textMuted; font.pixelSize: 11; font.family: Theme.monoFont; Layout.preferredWidth: 120 }
                            Text { text: sizeText; color: Theme.textPrimary; font.pixelSize: 11; font.family: Theme.monoFont; Layout.preferredWidth: 90 }
                            Text { text: createdText; color: Theme.textMuted; font.pixelSize: 11; Layout.preferredWidth: 130 }

                            RowLayout {
                                Layout.preferredWidth: 190
                                spacing: 4
                                Item { Layout.fillWidth: true }

                                Button {
                                    text: "Layers"
                                    onClicked: {
                                        inspectDrawer.openLoading("Image Layers: " + repository + ":" + tag)
                                        ImageModel.viewLayers(imageId, repository + ":" + tag)
                                    }
                                    background: Rectangle { implicitWidth: 50; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.bgHover : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle }
                                    contentItem: Text { text: parent.text; color: Theme.textPrimary; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                                Button {
                                    text: "Inspect"
                                    onClicked: {
                                        inspectDrawer.openLoading("Inspect Image: " + repository + ":" + tag)
                                        ImageModel.inspectImage(imageId, repository + ":" + tag)
                                    }
                                    background: Rectangle { implicitWidth: 50; implicitHeight: 24; radius: Theme.radiusSm; color: parent.hovered ? Theme.bgHover : Theme.bgElevated; border.width: 1; border.color: Theme.borderSubtle }
                                    contentItem: Text { text: parent.text; color: Theme.textPrimary; font.pixelSize: 10; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                                Button {
                                    text: "✕"
                                    onClicked: {
                                        page.pendingRemoveId = imageId
                                        page.pendingRemoveLabel = repository + ":" + tag
                                        removeConfirm.open()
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
                        visible: ImageModel.count === 0
                        title: "No local images found"
                        subtitle: "Pull an image above (requires internet) or build images locally."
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
