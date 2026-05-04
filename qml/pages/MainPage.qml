import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    objectName: "mainPage"
    allowedOrientations: Orientation.All

    PageHeader {
        id: pageHeader
        objectName: "pageHeader"
        title: qsTr("Piper TTS")
        extraContent.children: [
            IconButton {
                objectName: "aboutButton"
                icon.source: "image://theme/icon-m-about"
                anchors.verticalCenter: parent.verticalCenter

                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
        ]
    }

    Column {
        anchors {
            top: pageHeader.bottom
            left: parent.left
            right: parent.right
            margins: Theme.horizontalPageMargin
        }
        spacing: Theme.paddingLarge

        TextField {
            id: textField
            width: parent.width
            label: qsTr("Text to speak")
            placeholderText: qsTr("Enter Russian text...")
            text: "Привет, мир! Это тест русского синтеза речи."
            enabled: ttsRunner.isReady && !ttsRunner.isSpeaking
            EnterKey.onClicked: ttsRunner.speak(textField.text)
        }

        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: ttsRunner.isSpeaking ? qsTr("Speaking...") : qsTr("Speak")
            enabled: ttsRunner.isReady && !ttsRunner.isSpeaking && textField.text.length > 0
            onClicked: ttsRunner.speak(textField.text)
        }

        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            running: ttsRunner.isSpeaking
            size: BusyIndicatorSize.Medium
        }

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: ttsRunner.statusText
            color: Theme.secondaryHighlightColor
            font.pixelSize: Theme.fontSizeSmall
        }
    }
}
