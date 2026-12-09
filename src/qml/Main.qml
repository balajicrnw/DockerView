import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import DockView

ApplicationWindow {
    id: root
    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 640
    visible: true
    title: qsTr("DockView")
    color: Theme.bgBase

    property int currentPageIndex: 0

    // Keyboard shortcuts for quick navigation (Ctrl+1..8)
    Shortcut { sequence: "Ctrl+1"; onActivated: root.currentPageIndex = 0 }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.currentPageIndex = 1 }
    Shortcut { sequence: "Ctrl+3"; onActivated: root.currentPageIndex = 2 }
    Shortcut { sequence: "Ctrl+4"; onActivated: root.currentPageIndex = 3 }
    Shortcut { sequence: "Ctrl+5"; onActivated: root.currentPageIndex = 4 }
    Shortcut { sequence: "Ctrl+6"; onActivated: root.currentPageIndex = 5 }
    Shortcut { sequence: "Ctrl+7"; onActivated: root.currentPageIndex = 6 }
    Shortcut { sequence: "Ctrl+8"; onActivated: root.currentPageIndex = 7 }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.fillHeight: true
            currentIndex: root.currentPageIndex
            engineConnected: SystemHealth.connected
            engineVersion: SystemHealth.engineVersion
            onPageSelected: (idx) => { root.currentPageIndex = idx }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            StatusBanner {}

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.currentPageIndex

                DashboardPage {}
                ContainersPage {
                    onOpenLogsRequested: (cid, cname) => {
                        LogModel.openContainer(cid, cname)
                        root.currentPageIndex = 2
                    }
                    onOpenTerminalRequested: (cid, cname) => {
                        TerminalVM.connectToContainer(cid, cname)
                        root.currentPageIndex = 3
                    }
                }
                LogsPage {}
                TerminalPage {}
                ImagesPage {}
                VolumesPage {}
                NetworksPage {}
                ComposePage {}
            }
        }
    }

    ToastHost {}
}
