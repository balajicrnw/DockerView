import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DockView

Rectangle {
    id: sidebar
    width: Theme.sidebarWidth
    color: Theme.bgSurface

    property int currentIndex: 0
    property bool engineConnected: false
    property string engineVersion: ""

    signal pageSelected(int index)

    readonly property var navItems: [
        { label: "Dashboard", icon: "◈", shortcut: "1" },
        { label: "Containers", icon: "◫", shortcut: "2" },
        { label: "Logs", icon: "≡", shortcut: "3" },
        { label: "Terminal", icon: ">_", shortcut: "4" },
        { label: "Images", icon: "◎", shortcut: "5" },
        { label: "Volumes", icon: "⛁", shortcut: "6" },
        { label: "Networks", icon: "☍", shortcut: "7" },
        { label: "Compose", icon: "❖", shortcut: "8" }
    ]

    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 1
        color: Theme.borderSubtle
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingSm

        // Brand Header
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacingXs
            Layout.bottomMargin: Theme.spacingMd
            spacing: Theme.spacingSm

            Rectangle {
                width: 28
                height: 28
                radius: Theme.radiusMd
                color: Theme.accent

                Text {
                    anchors.centerIn: parent
                    text: "D"
                    color: "#FFFFFF"
                    font.pixelSize: 15
                    font.bold: true
                }
            }

            ColumnLayout {
                spacing: 1
                Text {
                    text: "DockView"
                    color: Theme.textPrimary
                    font.pixelSize: 15
                    font.bold: true
                }
                Text {
                    text: "Native Engine Manager"
                    color: Theme.textMuted
                    font.pixelSize: 11
                }
            }
        }

        // Navigation Items
        Repeater {
            model: sidebar.navItems
            delegate: Rectangle {
                id: navBtn
                required property int index
                required property var modelData

                Layout.fillWidth: true
                height: 34
                radius: Theme.radiusMd
                color: sidebar.currentIndex === index
                       ? Theme.bgSelected
                       : (navMouse.containsMouse ? Theme.bgHover : "transparent")
                border.width: sidebar.currentIndex === index ? 1 : 0
                border.color: Theme.accentSubtle

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.spacingSm
                    anchors.rightMargin: Theme.spacingSm
                    spacing: Theme.spacingSm

                    Text {
                        text: modelData.icon
                        color: sidebar.currentIndex === index ? Theme.accentHover : Theme.textSecondary
                        font.pixelSize: 13
                        font.family: Theme.monoFont
                        Layout.preferredWidth: 18
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        text: modelData.label
                        color: sidebar.currentIndex === index ? Theme.textPrimary : Theme.textSecondary
                        font.pixelSize: 13
                        font.weight: sidebar.currentIndex === index ? Font.DemiBold : Font.Normal
                        Layout.fillWidth: true
                    }

                    Text {
                        text: "Ctrl+" + modelData.shortcut
                        color: Theme.textMuted
                        font.pixelSize: 10
                        visible: navMouse.containsMouse
                    }
                }

                MouseArea {
                    id: navMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: sidebar.pageSelected(index)
                }
            }
        }

        Item { Layout.fillHeight: true }

        // Engine Footer Status
        Rectangle {
            Layout.fillWidth: true
            height: 44
            radius: Theme.radiusMd
            color: Theme.bgElevated
            border.width: 1
            border.color: Theme.borderSubtle

            RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingSm
                spacing: Theme.spacingSm

                Rectangle {
                    width: 8
                    height: 8
                    radius: 4
                    color: sidebar.engineConnected ? Theme.success : Theme.warning
                }

                ColumnLayout {
                    spacing: 1
                    Layout.fillWidth: true
                    Text {
                        text: sidebar.engineConnected ? "Engine Connected" : "Engine Pending"
                        color: Theme.textPrimary
                        font.pixelSize: 11
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: sidebar.engineVersion.length > 0 ? "v" + sidebar.engineVersion : "/var/run/docker.sock"
                        color: Theme.textMuted
                        font.pixelSize: 10
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
}
