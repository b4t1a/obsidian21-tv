import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQml.Models 2.15
import QtQuick.Dialogs

ApplicationWindow {
    id: mainWindow
    visible: true
    width: 370
    minimumWidth: 370
    maximumWidth: 370
    height: 630
    minimumHeight: 420
    title: "USSM TV Player // Obsidian21"
    color: "transparent"

    property int currentTab: 0 // 0 = ВСЕ, 1 = ИЗБРАННОЕ, 2 = RUTUBE
    property var epgData: ({})
    property int nowUnix: Math.floor(Date.now() / 1000)
    property bool isRecording: false
    property string activeChannelName: "TV"

    Timer {
        interval: 30000; running: true; repeat: true
        onTriggered: mainWindow.nowUnix = Math.floor(Date.now() / 1000)
    }

    function normChannel(name) {
        if (!name) return "";
        var raw = name.toLowerCase().replace(/ё/g, "е").replace(/\([^)]*\)/g, " ");
        var s = " " + raw.replace(/[^a-zа-я0-9+]+/g, " ") + " ";
        for (var pass = 0; pass < 3; pass++) {
            s = s.replace(/ (full hd|fhd|uhd|4k|hd|sd|orig|tv|тв|телеканал|канал) /g, " ");
        }
        s = s.replace(/\+\d+/g, " ");
        var k = s.replace(/[^a-zа-я0-9]/g, "");
        var map = {
            "первыйканал": "первый", "1канал": "первый", "1tv": "первый",
            "россия": "россия1", "rossia1": "россия1",
            "россияк": "культура", "россиякультура": "культура",
            "твцентр": "центр", "твц": "центр", "tvc": "центр",
            "рентв": "рен", "rentv": "рен",
            "пятыйканал": "пятый", "5канал": "пятый",
            "матчтв": "матч", "matchtv": "матч",
            "стс": "ctc", "домашний": "domashniy", "пятница": "pyatnitsa",
            "телеканалзвезда": "звезда", "zvezda": "звезда",
            "карусель": "karusel", "музтв": "муз", "2х2": "2x2", "шансон": "радиошансон", "свое": "своеставрополь"
        };
        return map[k] || k;
    }

    function fmtTime(unixSec) {
        var d = new Date(unixSec * 1000);
        var hh = ("0" + d.getHours()).slice(-2);
        var mm = ("0" + d.getMinutes()).slice(-2);
        return hh + ":" + mm;
    }

    function getEpgInfo(chName) {
        var k1 = normChannel(chName); var k0 = chName ? chName.toLowerCase().replace(/ё/g, "е").replace(/[^a-zа-я0-9]/g, "") : ""; var list = epgData[k1] || epgData[k0];
        if (!list || list.length === 0) return null;
        var t = mainWindow.nowUnix;
        for (var i = 0; i < list.length; i++) {
            var it = list[i];
            if (t >= it.start && t < it.stop) {
                var frac = (t - it.start) / Math.max(1, it.stop - it.start);
                var left = Math.max(0, Math.floor((it.stop - t) / 60));
                var nextTitle = (i + 1 < list.length) ? (fmtTime(list[i + 1].start) + " " + list[i + 1].title) : "";
                return { title: it.title, frac: Math.min(1, Math.max(0, frac)), left: left, next: nextTitle };
            }
        }
        return null;
    }

    function loadFastEpg() {
        var xhr = new XMLHttpRequest();
        xhr.open("GET", backend.epgCacheUrl, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE && (xhr.status === 200 || xhr.status === 0)) {
                try {
                    if (xhr.responseText && xhr.responseText.length > 2) {
                        mainWindow.epgData = JSON.parse(xhr.responseText);
                    }
                } catch (e) {}
            }
        };
        xhr.send();
    }

    background: Rectangle {
        color: "#F2181818"
        radius: 10
        border.color: "#333333"
        border.width: 1
    }

    Component.onCompleted: {
        loadFastEpg();
        var s = backend.load();
        mainWindow.x = s.x || 100;
        mainWindow.y = s.y || 100;
        mainWindow.width = 370;
        mainWindow.height = (s.height > 0) ? s.height : 630;
        mainWindow.flags = s.stayOnTop ? (Qt.Window | Qt.WindowStaysOnTopHint) : Qt.Window;
        chkTop.checked = s.stayOnTop;
        chkAuto.checked = s.autoStart;
    }

    onClosing: {
        if (chkSavePos.checked) {
            backend.save(mainWindow.x, mainWindow.y, mainWindow.width, mainWindow.height, chkTop.checked, chkAuto.checked, "auto");
        }
    }

    ListModel { id: liveRutubeModel }

    Rectangle {
        id: header
        width: parent.width
        height: 118
        color: "#212121"
        border.color: "#323232"
        border.width: 1

        Row {
            id: topRow
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 12
            anchors.rightMargin: 10

            Text {
                text: "◈ OBSIDIAN21 // ТВ ПУЛЬТ"
                color: "#cfd8e3"
                font.pixelSize: 13
                font.bold: true
                font.letterSpacing: 0.8
                font.family: "MesloLGS NF"
                width: parent.width - 34
                anchors.verticalCenter: parent.verticalCenter
            }

            Button {
                id: settingsBtn
                width: 30; height: 28
                contentItem: Text {
                    text: "⚙"; color: "#e6eaee"; font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: settingsBtn.hovered ? "#2c2c2c" : "#181818"
                    border.color: settingsBtn.hovered ? "#cfd8e3" : "#3c3c3c"
                    radius: 6
                }
                onClicked: settingsPopup.open()
            }
        }

        Row {
            id: tabsRow
            anchors.top: topRow.bottom
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Button {
                width: 106; height: 30
                contentItem: Text {
                    text: "📺 ВСЕ"
                    color: mainWindow.currentTab === 0 ? "#cfd8e3" : "#9aa5b1"
                    font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: mainWindow.currentTab === 0 ? "#2d323b" : "#181818"
                    border.color: mainWindow.currentTab === 0 ? "#cfd8e3" : "#363636"
                    radius: 7
                }
                onClicked: { mainWindow.currentTab = 0; channelModel.setFilter(0); }
            }

            Button {
                width: 114; height: 30
                contentItem: Text {
                    text: "★ ИЗБРАННОЕ"
                    color: mainWindow.currentTab === 1 ? "#ffd700" : "#9aa5b1"
                    font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: mainWindow.currentTab === 1 ? "#332c14" : "#181818"
                    border.color: mainWindow.currentTab === 1 ? "#ffd700" : "#363636"
                    radius: 7
                }
                onClicked: { mainWindow.currentTab = 1; channelModel.setFilter(1); }
            }

            Button {
                width: 110; height: 30
                contentItem: Text {
                    text: "▶ RUTUBE"
                    color: mainWindow.currentTab === 2 ? "#cfd8e3" : "#9aa5b1"
                    font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: mainWindow.currentTab === 2 ? "#2d323b" : "#181818"
                    border.color: mainWindow.currentTab === 2 ? "#cfd8e3" : "#363636"
                    radius: 7
                }
                onClicked: mainWindow.currentTab = 2
            }
        }

        Row {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 10

            Button {
                width: 165; height: 26
                contentItem: Text {
                    text: mainWindow.isRecording ? "⏹ СТОП ЗАПИСЬ" : "⏺ ЗАПИСЬ ЭФИРА"
                    color: mainWindow.isRecording ? "#ff7b7b" : "#cfd8e3"
                    font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: mainWindow.isRecording ? "#381c1c" : "#181818"
                    border.color: mainWindow.isRecording ? "#ff7b7b" : "#363636"
                    radius: 6
                }
                onClicked: mainWindow.isRecording = backend.toggleRecord(mainWindow.activeChannelName)
            }

            Button {
                width: 165; height: 26
                contentItem: Text {
                    text: "📷 СКРИНШОТ ЭКРАНА"
                    color: "#e6eaee"
                    font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { color: "#181818"; border.color: "#363636"; radius: 6 }
                onClicked: backend.takeScreenshot()
            }
        }
    }

    // 1. Список каналов (для вкладок ВСЕ и ИЗБРАННОЕ)
    ListView {
        id: epgListView
        visible: mainWindow.currentTab !== 2
        width: parent.width
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.margins: 10
        spacing: 7
        clip: true
        model: channelModel

        delegate: Rectangle {
            id: channelCard
            width: epgListView.width
            height: 70
            color: "#212121"
            radius: 8
            border.color: cardMouse.containsMouse ? "#cfd8e3" : "#303030"
            border.width: 1

            property var curProg: mainWindow.getEpgInfo(model.name)

            Rectangle {
                id: logoBox
                width: 48; height: 48; color: "#151515"; radius: 7
                anchors.left: parent.left; anchors.leftMargin: 8; anchors.verticalCenter: parent.verticalCenter
                border.color: "#2e2e2e"

                Image {
                    anchors.fill: parent; anchors.margins: 3
                    source: model.logoPath ? (model.logoPath.startsWith("file://") ? model.logoPath : "file://" + model.logoPath) : ""
                    cache: false; asynchronous: true; fillMode: Image.PreserveAspectFit
                    visible: model.logoPath !== ""
                }
                Text {
                    anchors.centerIn: parent; text: "📺"; font.pixelSize: 20
                    visible: model.logoPath === ""
                }
            }

            Column {
                anchors.left: logoBox.right
                anchors.right: actionRow.left
                anchors.leftMargin: 10
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                spacing: 3

                Text {
                    text: model.name || ""
                    color: "#ffffff"; font.pixelSize: 13; font.bold: true; font.family: "MesloLGS NF"
                    elide: Text.ElideRight; width: parent.width
                }
                Text {
                    text: channelCard.curProg ? (channelCard.curProg.title + " (-" + channelCard.curProg.left + "м)") : (model.epg || "Живой эфир")
                    color: channelCard.curProg ? "#cfd8e3" : "#9aa5b1"
                    font.pixelSize: 10; font.family: "MesloLGS NF"; elide: Text.ElideRight; width: parent.width
                }
                Rectangle {
                    width: parent.width; height: 3; radius: 1.5; color: "#141414"
                    visible: channelCard.curProg !== null
                    Rectangle {
                        width: channelCard.curProg ? (parent.width * channelCard.curProg.frac) : 0
                        height: parent.height; radius: 1.5; color: "#cfd8e3"
                    }
                }
                Text {
                    text: (channelCard.curProg && channelCard.curProg.next) ? ("Далее: " + channelCard.curProg.next) : ""
                    visible: text !== ""
                    color: "#7f8c9a"; font.pixelSize: 9; font.family: "MesloLGS NF"
                    elide: Text.ElideRight; width: parent.width
                }
            }

            Row {
                id: actionRow
                anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                spacing: 5; z: 2

                Button {
                    width: 26; height: 28
                    contentItem: Text { text: "+"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#181818"; border.color: "#383838"; radius: 6 }
                    onClicked: logoFileDialog.openDialogForIndex(index)
                }
                Button {
                    width: 26; height: 28
                    contentItem: Text { text: model.isFavorite ? "★" : "☆"; color: model.isFavorite ? "#ffd700" : "#7f8c9a"; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#181818"; border.color: model.isFavorite ? "#ffd700" : "#383838"; radius: 6 }
                    onClicked: channelModel.toggleFavorite(index)
                }
                Button {
                    width: 44; height: 28
                    contentItem: Text { text: "▶"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#2d323b"; border.color: "#cfd8e3"; radius: 6 }
                    onClicked: {
                        mainWindow.activeChannelName = model.name;
                        if (mainWindow.isRecording) mainWindow.isRecording = backend.toggleRecord("");
                        channelModel.selectChannel(index);
                    }
                }
            }

            MouseArea {
                id: cardMouse
                hoverEnabled: true
                anchors.fill: parent
                anchors.rightMargin: actionRow.width + 12
                onClicked: epgDetailPopup.openForChannel(index, model.name)
            }
        }
    }

    // 2. Вкладка RUTUBE прямо на главном экране
    Item {
        visible: mainWindow.currentTab === 2
        width: parent.width
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.margins: 10

        Row {
            id: rtSearchRow
            width: parent.width
            height: 34
            spacing: 6

            TextField {
                id: rutubeQueryInput
                width: parent.width - 78
                height: 34
                placeholderText: "Поиск видео на RuTube..."
                color: "#ffffff"
                placeholderTextColor: "#7f8c9a"
                font.family: "MesloLGS NF"; font.pixelSize: 11
                background: Rectangle { color: "#141414"; border.color: rutubeQueryInput.activeFocus ? "#cfd8e3" : "#383838"; radius: 7 }
                onAccepted: backend.searchRutube(rutubeQueryInput.text)
            }

            Button {
                width: 72; height: 34
                contentItem: Text { text: "НАЙТИ"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "#2d323b"; border.color: "#cfd8e3"; radius: 7 }
                onClicked: backend.searchRutube(rutubeQueryInput.text)
            }
        }

        ListView {
            id: rutubeListView
            width: parent.width
            anchors.top: rtSearchRow.bottom
            anchors.bottom: rtBtnsRow.top
            anchors.topMargin: 8
            anchors.bottomMargin: 8
            spacing: 6
            clip: true
            model: liveRutubeModel

            delegate: Rectangle {
                width: rutubeListView.width
                height: 44
                color: "#212121"
                border.color: model.isSelected ? "#cfd8e3" : "#303030"
                radius: 7

                Row {
                    anchors.fill: parent; anchors.margins: 6; spacing: 8
                    CheckBox {
                        checked: model.isSelected
                        anchors.verticalCenter: parent.verticalCenter
                        onToggled: {
                            liveRutubeModel.setProperty(index, "isSelected", checked);
                            backend.setVideoSelected(index, checked);
                        }
                    }
                    Text {
                        text: model.videoTitle || ""
                        color: "#e6eaee"; font.pixelSize: 11; font.family: "MesloLGS NF"
                        width: parent.width - 44; elide: Text.ElideRight
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }
        }

        Row {
            id: rtBtnsRow
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Button {
                width: 170; height: 32
                contentItem: Text { text: "▶ СМОТРЕТЬ ВЫБРАННОЕ"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "#2d323b"; border.color: "#cfd8e3"; radius: 7 }
                onClicked: backend.startPlaybackOfSelected()
            }
            Button {
                width: 170; height: 32
                contentItem: Text { text: "📥 СКАЧАТЬ НА ДИСК"; color: "#e6eaee"; font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "#212121"; border.color: "#3c3c3c"; radius: 7 }
                onClicked: backend.downloadSelectedRutube()
            }
        }
    }

    Popup {
        id: epgDetailPopup
        anchors.centerIn: parent
        width: 346; height: 480
        modal: true; focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        property string targetChName: ""
        property int targetChIndex: -1
        property var targetItems: []

        function openForChannel(idx, chName) {
            targetChIndex = idx; targetChName = chName;
            var k1 = mainWindow.normChannel(chName); var k0 = chName ? chName.toLowerCase().replace(/ё/g, "е").replace(/[^a-zа-я0-9]/g, "") : ""; targetItems = mainWindow.epgData[k1] || mainWindow.epgData[k0] || [];
            open();
        }

        background: Rectangle { color: "#181818"; border.color: "#cfd8e3"; border.width: 1; radius: 10 }

        Column {
            anchors.fill: parent; anchors.margins: 12; spacing: 8
            Row {
                width: parent.width; spacing: 6
                Text {
                    text: "📺 " + epgDetailPopup.targetChName
                    color: "#cfd8e3"; font.bold: true; font.pixelSize: 13; font.family: "MesloLGS NF"
                    width: parent.width - 74; elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter
                }
                Button {
                    width: 68; height: 26
                    contentItem: Text { text: "▶ PLAY"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#2d323b"; border.color: "#cfd8e3"; radius: 6 }
                    onClicked: {
                        if (epgDetailPopup.targetChIndex >= 0) {
                            mainWindow.activeChannelName = epgDetailPopup.targetChName;
                            if (mainWindow.isRecording) mainWindow.isRecording = backend.toggleRecord("");
                            channelModel.selectChannel(epgDetailPopup.targetChIndex);
                        }
                        epgDetailPopup.close();
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: "#323232" }
            ListView {
                width: parent.width; height: parent.height - 76; clip: true; spacing: 6
                model: epgDetailPopup.targetItems
                delegate: Rectangle {
                    property bool isNow: mainWindow.nowUnix >= modelData.start && mainWindow.nowUnix < modelData.stop
                    width: parent ? parent.width : 310; height: progCol.height + 12
                    color: isNow ? "#2d323b" : "#212121"; border.color: isNow ? "#cfd8e3" : "#303030"; radius: 7
                    Column {
                        id: progCol
                        anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 8; anchors.verticalCenter: parent.verticalCenter; spacing: 2
                        Text {
                            text: mainWindow.fmtTime(modelData.start) + " – " + mainWindow.fmtTime(modelData.stop) + (isNow ? "  ● В ЭФИРЕ" : "")
                            color: isNow ? "#cfd8e3" : "#7f8c9a"; font.bold: isNow; font.pixelSize: 10; font.family: "MesloLGS NF"
                        }
                        Text {
                            text: modelData.title || ""
                            color: "#e6eaee"; font.pixelSize: 11; font.family: "MesloLGS NF"; wrapMode: Text.WordWrap; width: parent.width
                        }
                    }
                }
            }
            Button {
                width: 110; height: 28; anchors.horizontalCenter: parent.horizontalCenter
                contentItem: Text { text: "ЗАКРЫТЬ"; color: "#e6eaee"; font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "#212121"; border.color: "#3c3c3c"; radius: 6 }
                onClicked: epgDetailPopup.close()
            }
        }
    }

    Popup {
        id: settingsPopup
        anchors.centerIn: parent
        width: 346; height: 440
        modal: true; focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        property string activeMpvSize: "640x360"

        background: Rectangle { color: "#181818"; border.color: "#cfd8e3"; border.width: 1; radius: 10 }

        Column {
            anchors.fill: parent; anchors.margins: 14; spacing: 12
            Text { text: "⚙ НАСТРОЙКИ OBSIDIAN21 TV"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 13; font.family: "MesloLGS NF"; anchors.horizontalCenter: parent.horizontalCenter }

            Text { text: "Размер окна видео (MPV):"; color: "#e6eaee"; font.pixelSize: 11; font.family: "MesloLGS NF" }
            Row {
                spacing: 6; anchors.horizontalCenter: parent.horizontalCenter
                Repeater {
                    model: [ {t: "320x180", w: 320, h: 180}, {t: "480x270", w: 480, h: 270}, {t: "640x360", w: 640, h: 360}, {t: "960x540", w: 960, h: 540} ]
                    Button {
                        width: 74; height: 26
                        contentItem: Text { text: modelData.t; color: settingsPopup.activeMpvSize === modelData.t ? "#cfd8e3" : "#9aa5b1"; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { color: settingsPopup.activeMpvSize === modelData.t ? "#2d323b" : "#212121"; border.color: settingsPopup.activeMpvSize === modelData.t ? "#cfd8e3" : "#363636"; radius: 6 }
                        onClicked: { settingsPopup.activeMpvSize = modelData.t; backend.setMpvWindowSize(modelData.w, modelData.h); }
                    }
                }
            }

            Column {
                width: parent.width; spacing: 3
                Text { text: "Громкость по умолчанию: " + Math.round(volumeSlider.value) + "%"; color: "#e6eaee"; font.pixelSize: 11; font.family: "MesloLGS NF" }
                Slider { id: volumeSlider; width: parent.width; from: 0; to: 100; value: configManager.volume; onMoved: configManager.volume = value }
            }

            Column {
                width: parent.width; spacing: 4
                CheckBox { id: chkTop; text: "Пульт поверх всех окон"; font.family: "MesloLGS NF"; font.pixelSize: 11; onCheckedChanged: mainWindow.flags = checked ? (Qt.Window | Qt.WindowStaysOnTopHint) : Qt.Window }
                CheckBox { id: chkAuto; text: "Автозапуск канала при старте"; font.family: "MesloLGS NF"; font.pixelSize: 11 }
                CheckBox { id: chkSavePos; text: "Запоминать позицию окна"; font.family: "MesloLGS NF"; font.pixelSize: 11; checked: true }
            }

            Row {
                spacing: 8; anchors.horizontalCenter: parent.horizontalCenter
                Button {
                    width: 152; height: 30
                    contentItem: Text { text: "📂 ПЛЕЙЛИСТ (M3U)"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#212121"; border.color: "#3c3c3c"; radius: 6 }
                    onClicked: playlistFileDialog.open()
                }
                Button {
                    width: 152; height: 30
                    contentItem: Text { text: "↻ ОБНОВИТЬ EPG"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 10; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "#212121"; border.color: "#3c3c3c"; radius: 6 }
                    onClicked: { backend.syncEpg(true); settingsPopup.close(); }
                }
            }

            Button {
                width: 110; height: 28; anchors.horizontalCenter: parent.horizontalCenter
                contentItem: Text { text: "ГОТОВО"; color: "#cfd8e3"; font.bold: true; font.pixelSize: 11; font.family: "MesloLGS NF"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "#2d323b"; border.color: "#cfd8e3"; radius: 6 }
                onClicked: settingsPopup.close()
            }
        }
    }

    FileDialog {
        id: logoFileDialog
        title: "Выберите логотип канала"
        nameFilters: [ "Картинки (*.png *.jpg *.jpeg *.svg *.PNG *.JPG)" ]
        property int targetChannelIndex: -1
        function openDialogForIndex(idx) { targetChannelIndex = idx; open(); }
        onAccepted: {
            if (targetChannelIndex !== -1) {
                var rawPath = logoFileDialog.selectedFile || logoFileDialog.fileUrl;
                channelModel.assignLogo(targetChannelIndex, rawPath.toString());
            }
        }
    }

    FileDialog {
        id: playlistFileDialog
        title: "Выберите M3U / M3U8 плейлист"
        nameFilters: [ "Плейлисты (*.m3u *.m3u8)", "Все файлы (*)" ]
        onAccepted: {
            var rawPath = playlistFileDialog.selectedFile || playlistFileDialog.fileUrl;
            channelModel.loadCustomPlaylist(rawPath.toString());
        }
    }

    Connections {
        target: backend
        function onRutubeSearchFinished(results) {
            liveRutubeModel.clear();
            for (var i = 0; i < results.length; i++) liveRutubeModel.append(results[i]);
        }
        function onEpgSyncFinished() { mainWindow.loadFastEpg(); }
    }
}
