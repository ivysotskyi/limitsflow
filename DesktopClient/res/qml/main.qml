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
    
    property string orderType: "limit" // limit or market
    property real lastPrice: marketDataModel.lastPrice

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        ColumnLayout {

            Panel {
                title: "ORDER"
                width: 300


                // limit/market switcher
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Button {
                        Layout.fillWidth: true
                        checkable: true
                        checked: orderType === "limit"
                        Layout.preferredWidth: 100

                        background: Rectangle {
                            color: parent.checked ? "#6CADD9" : "#444444"
                            radius: 3
                        }

                        contentItem: Text {
                            text: "LIMIT"
                            font.bold: true
                            color: parent.checked ? "#111111" : "#aaaaaa"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: orderType = "limit"
                    }

                    Button {
                        Layout.fillWidth: true
                        checkable: true
                        checked: orderType === "market"
                        Layout.preferredWidth: 100

                        background: Rectangle {
                            color: parent.checked ? "#6CADD9" : "#444444"
                            radius: 3
                        }

                        contentItem: Text {
                            text: "MARKET"
                            font.bold: true
                            color: parent.checked ? "#111111" : "#aaaaaa"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: orderType = "market"
                    }
                }
                // price
                Text {
                    text: lastPrice.toFixed(2)
                    font.bold: true
                    color: "#6CADD9"
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                }
                // input amount
                TextField {
                    id: inputAmount
                    Layout.fillWidth: true
                    placeholderText: "amount"
                    horizontalAlignment: Text.AlignRight
                    background: Rectangle {
                        color: "#cccccc"   // Light gray
                        radius: 3
                    }
                }
                // input price
                TextField {
                    id: inputPrice
                    Layout.fillWidth: true
                    visible: orderType === "limit"
                    placeholderText: "price"
                    horizontalAlignment: Text.AlignRight
                    background: Rectangle {
                        color: "#cccccc"   // Light gray
                        radius: 3
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    // BUY
                    Button {
                        Layout.fillWidth: true
                        background: Rectangle {
                            gradient: Gradient {
                                GradientStop {position: 0.1; color: "#40ba34"}
                                GradientStop {position: 0.9; color: "#1d8719"}
                            }
                            radius: 2
                        }
                        text: "BUY"
                        font.bold: true
                        onClicked: {
                            //ordersModel.append({ price: inputPrice.text, amount : inputAmount.text, type: "buy", mode: orderType });
                            marketDataModel.placeOrder(Number(inputPrice.text), Number(inputAmount.text), "buy", orderType);
                        }
                    }
                    // SELL
                    Button {
                        Layout.fillWidth: true
                        background: Rectangle {
                            gradient: Gradient {
                                GradientStop {position: 0.1; color: "#ed131e"}
                                GradientStop {position: 0.95; color: "#9c1112"}
                            }
                            radius: 2
                        }
                        text: "SELL"
                        font.bold: true
                        onClicked: {
                            //ordersModel.append({ price: inputPrice.text, amount: inputAmount.text, type: "sell", mode: orderType })
                            marketDataModel.placeOrder(Number(inputPrice.text), Number(inputAmount.text), "sell", orderType);
                        }
                    }
                }
            }


            Item { Layout.fillHeight: true } // spacer
        }

        ColumnLayout {
            CandlestickChart{
                Layout.fillWidth: true
                Layout.fillHeight: true
            }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: 200
                Layout.minimumHeight: 100
                Layout.maximumHeight: 200
                model: ordersModel
                delegate: Rectangle {
                    height: 40
                    color: "#34495e"
                    RowLayout {
                        anchors.fill: parent
                        spacing: 10
                        Text {
                            text: mode
                            color: "#ecf0f1"
                            font.bold: true
                            Layout.alignment: Qt.AlignVCenter
                        }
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
                        Text {
                            text: amount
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
