pragma Singleton
import QtQuick

QtObject {
    // Modern Developer Dark Palette
    readonly property color bgBase: "#0E1117"
    readonly property color bgSurface: "#161B22"
    readonly property color bgElevated: "#1C2129"
    readonly property color bgHover: "#222834"
    readonly property color bgSelected: "#1F2D42"

    readonly property color borderSubtle: "#262C36"
    readonly property color borderStrong: "#363E4B"

    readonly property color textPrimary: "#E6EDF3"
    readonly property color textSecondary: "#8B949E"
    readonly property color textMuted: "#6E7681"

    readonly property color accent: "#3B82F6"
    readonly property color accentHover: "#60A5FA"
    readonly property color accentSubtle: "#1D3557"

    readonly property color success: "#22C55E"
    readonly property color successBg: "#122B1E"
    readonly property color warning: "#F59E0B"
    readonly property color warningBg: "#2E2211"
    readonly property color error: "#EF4444"
    readonly property color errorBg: "#311518"
    readonly property color info: "#06B6D4"
    readonly property color infoBg: "#112A33"

    readonly property int radiusSm: 4
    readonly property int radiusMd: 6
    readonly property int radiusLg: 8

    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 12
    readonly property int spacingLg: 16
    readonly property int spacingXl: 24

    readonly property int sidebarWidth: 216
    readonly property int topBarHeight: 48

    readonly property string monoFont: "monospace"
}
