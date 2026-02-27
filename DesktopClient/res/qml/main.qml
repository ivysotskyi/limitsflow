import QtQuick 2.9
import QtQuick.Window 2.2
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.2

Window {
    visible: true
    width: 800
    height: 600
    title: "LimitsFlow"
    color: "#222222" // dark gray
    
    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        Rectangle {
            color: "#222222"
            width: 250
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                spacing: 10
                Button {
                    Layout.fillWidth: true
                    background: Rectangle {
                        color: "#2ecc71"   // Green
                        radius: 5
                    }
                    text: "Buy"
                    onClicked: {
                        ordersModel.append({ price: inputPrice.text, type: "buy" })
                    }
                }
                TextField {
                    id: inputPrice
                    Layout.fillWidth: true
                    placeholderText: "price"
                    horizontalAlignment: Text.AlignRight
                    background: Rectangle {
                        color: "#ecf0f1"   // Light gray
                        radius: 5
                    }
                }
                Button {
                    Layout.fillWidth: true
                    background: Rectangle {
                        color: "#e74c3c"   // Red
                        radius: 5
                    }
                    text: "Sell"
                    onClicked: {
                        ordersModel.append({ price: inputPrice.text, type: "sell" })
                    }
                }
                Item { Layout.fillHeight: true } // spacer
            }
        }

        Rectangle {
            color: "#202020"
            Layout.fillHeight: true
            Layout.fillWidth: true
            ListView {
                anchors.fill: parent
                model: ordersModel
                delegate: Rectangle {
                    height: 40
                    color: "#34495e"
                    RowLayout {
                        anchors.fill: parent
                        spacing: 10
                        Text {
                            text: type === "buy" ? "Buy" : "Sell"
                            color: type === "buy" ? "#2ecc71" : "#e74c3c"
                            font.bold: true
                            Layout.alignment: Qt.AlignVCenter
                        }
                        Text {
                            text: price
                            color: "#ecf0f1"
                            font.bold: true
                            Layout.alignment: Qt.AlignVCenter
                        }
                    }
                }
            }
        }
    }

    ListModel {
        id: ordersModel
    }
}
