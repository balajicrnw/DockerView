import QtQuick
import QtQuick.Layouts
import DockView

Item {
    id: root
    property string title: "Nothing here yet"
    property string subtitle: ""

    ColumnLayout {
        anchors.centerIn: parent
        spacing: Theme.spacingSm
        width: Math.min(parent.width - 48, 380)

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.title
            color: Theme.textPrimary
            font.pixelSize: 15
            font.weight: Font.DemiBold
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            visible: root.subtitle.length > 0
            text: root.subtitle
            color: Theme.textSecondary
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
    }
}
