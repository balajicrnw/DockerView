import QtQuick
import QtQuick.Layouts
import DockView

Rectangle {
    id: card
    property string label: ""
    property string value: "0"
    property string subtext: ""
    property color accentColor: Theme.accent

    implicitHeight: 84
    radius: Theme.radiusLg
    color: Theme.bgSurface
    border.width: 1
    border.color: Theme.borderSubtle

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: card.label
                color: Theme.textSecondary
                font.pixelSize: 11
                font.weight: Font.Medium
                Layout.fillWidth: true
            }
            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: card.accentColor
            }
        }

        Text {
            text: card.value
            color: Theme.textPrimary
            font.pixelSize: 22
            font.bold: true
        }

        Text {
            visible: card.subtext.length > 0
            text: card.subtext
            color: Theme.textMuted
            font.pixelSize: 11
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
}
