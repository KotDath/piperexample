import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    objectName: "defaultCover"

    CoverTemplate {
        objectName: "applicationCover"
        primaryText: "Piper"
        secondaryText: qsTr("TTS")
        icon {
            source: Qt.resolvedUrl("../icons/piperexample.svg")
            sourceSize { width: icon.width; height: icon.height }
        }
    }
}
