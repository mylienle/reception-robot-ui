import QtQuick 2.9

QtObject {
    // App surfaces
    readonly property color pageBackground: "#eef4ff"
    readonly property color surface: "#ffffff"
    readonly property color surfacePressed: "#f0f6ff"
    readonly property color surfaceSelected: "#f7faff"
    readonly property color surfaceHover: "#e3edf8"
    readonly property color controlTrack: "#eaf0f6"

    // Brand and text
    readonly property color primary: "#00294d"
    readonly property color accent: "#2d7ed4"
    readonly property color primarySoft: "#d8e5fe"
    readonly property color textPrimary: "#00294d"
    readonly property color textBody: "#27313a"
    readonly property color textMuted: "#6b7a8d"
    readonly property color textOnPrimary: "#ffffff"

    // Borders and states
    readonly property color border: "#d8e5fe"
    readonly property color borderSubtle: "#1f00294d"
    readonly property color borderSelected: "#c8d9ee"
    readonly property color switchOff: "#aab6c5"
    readonly property color buttonDisabled: "#9aabba"
    readonly property color danger: "#ac0000"
    readonly property color dangerAccent: "#e53935"
    readonly property color scheduleWarning: "#f0a800"
    readonly property color scheduleSuccess: "#00a896"

    // Overlays
    readonly property color overlayLight: "#1aFFFFFF"
    readonly property color overlayBorder: "#33FFFFFF"
    readonly property color overlayStrong: "#40FFFFFF"
    readonly property color overlayScrim: "#80000000"
}
