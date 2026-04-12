import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.3

Item {
    id: root
    property string title: ""

    // Allow children to be added to the panel
    default property alias content: contentItem.data

    // Height is implicit: header height + content height + margins
    implicitHeight: header.height + contentItem.height + 10
    Rectangle {
        anchors.fill: parent
        color: "#151525"
        border.color: "#444444"
        border.width: 1
    }
    ColumnLayout {
        spacing:0
        Rectangle {
            id: header
            height: 26
            width: root.width
            border.color: "#444444"
            border.width: 1
            Text {
                anchors.centerIn: parent
                text: root.title
                color: "#bbbbbb"
                font.bold: true
            }
            gradient: Gradient {
                GradientStop { position: 0.1; color: "#333333" }
                GradientStop { position: 0.9; color: "#222222" }
            }
        }

        ColumnLayout {
            id: contentItem
            Layout.margins: 5
            spacing: 5
        }
    }
}