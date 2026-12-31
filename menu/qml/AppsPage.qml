// SPDX-License-Identifier: GPL-2.0-or-later
// Every app in one full-screen grid, with tabs and search. Searching also finds settings, files and the answers to sums.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

FocusScope {
    id: root

    readonly property bool typing: field.activeFocus

    function start() {
        toGrid()
        grid.positionViewAtBeginning()
    }
    function toGrid() {
        grid.currentIndex = 0
        grid.forceActiveFocus()
    }
    function leave() {
        if (catalog.search.length)
            catalog.search = ""
        else if (menu.firstPage === "apps")
            menu.close()
        else
            menu.page = "menu"
    }
    function startSearch() {
        if (field.activeFocus)
            menu.askForKeyboard()
        field.forceActiveFocus()
    }
    function options(item) {
        if (item)
            menu.Options(item.key)
    }
    // Enter opens the best match, wherever you were before you typed.
    Connections {
        target: catalog
        function onSearchChanged() { if (root.visible) grid.currentIndex = 0 }
    }
    function changeTab(step) {
        const typing = field.activeFocus
        catalog.stepTab(step)
        if (typing || grid.activeFocus)
            toGrid()
    }

    Keys.onPressed: event => {
        switch (event.key) {
        case Qt.Key_Escape:
        case Qt.Key_Back:
        case Qt.Key_Cancel:
            leave()
            break
        case Qt.Key_PageUp:
            changeTab(-1)
            break
        case Qt.Key_PageDown:
            changeTab(1)
            break
        case Qt.Key_Search:
            startSearch()
            break
        case Qt.Key_Menu:
            if (grid.activeFocus)
                options(grid.currentItem)
            break
        case Qt.Key_Backspace:
            catalog.search = catalog.search.slice(0, -1)
            break
        default:
            // Typing searches, wherever you are.
            if (event.text.length !== 1 || event.text < " " || event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
                return
            catalog.search += event.text
            field.cursorPosition = field.length
        }
        event.accepted = true
    }

    Shortcut { sequences: [StandardKey.Find]; enabled: root.visible; onActivated: root.startSearch() }
    Rectangle { anchors.fill: parent; color: Style.solid; MouseArea { anchors.fill: parent; hoverEnabled: true } }
    Label { x: Style.px(48); y: Style.px(22); text: "Apps"; size: 30; font.bold: true }

    Rectangle {
        id: searchBox
        anchors { right: parent.right; rightMargin: Style.px(48); top: parent.top; topMargin: Style.px(22) }
        width: Math.min(Style.px(330), root.width / 2); height: Style.px(42); radius: height / 2
        color: Style.card
        border.width: field.activeFocus ? 2 : 0
        border.color: Style.focus
        MouseArea { anchors.fill: parent; cursorShape: Qt.IBeamCursor; onClicked: field.forceActiveFocus() }
        Kirigami.Icon { id: glass; x: Style.px(14); anchors.verticalCenter: parent.verticalCenter; width: Style.px(20); height: width; source: "search-symbolic"; isMask: true; color: Style.soft }
        TextInput {
            id: field
            anchors { left: glass.right; leftMargin: Style.px(10); right: parent.right; rightMargin: Style.px(16); verticalCenter: parent.verticalCenter }
            color: Style.text
            selectionColor: Style.focus
            font.pixelSize: Style.px(17)
            clip: true
            maximumLength: 60
            text: catalog.search
            onTextEdited: catalog.search = text
            Keys.onDownPressed: root.toGrid()
            Keys.onReturnPressed: root.toGrid()
            Keys.onEnterPressed: root.toGrid()
            Accessible.name: "Search"
            Label { visible: !field.text.length; text: "Type to search"; size: 17; color: Style.soft; anchors.verticalCenter: parent.verticalCenter }
        }
    }

    ListView {
        id: tabs
        anchors { left: parent.left; right: parent.right; leftMargin: Style.px(48); rightMargin: Style.px(48); top: searchBox.bottom; topMargin: Style.px(12) }
        height: Style.px(40)
        orientation: ListView.Horizontal
        spacing: Style.px(8)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: catalog.tabs
        currentIndex: catalog.tabs.indexOf(catalog.tab)
        onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
        keyNavigationEnabled: false
        Keys.onLeftPressed: catalog.stepTab(-1)
        Keys.onRightPressed: catalog.stepTab(1)
        Keys.onUpPressed: field.forceActiveFocus()
        Keys.onDownPressed: root.toGrid()
        Keys.onReturnPressed: root.toGrid()
        delegate: Rectangle {
            id: tab
            required property int index
            required property string modelData
            readonly property bool chosen: !catalog.search.length && catalog.tab === modelData
            width: tabName.implicitWidth + Style.px(36); height: tabs.height; radius: height / 2
            color: chosen ? "#2a86b8" : Style.card
            border.width: chosen && tabs.activeFocus ? 3 : 0
            border.color: Style.text
            Accessible.role: Accessible.PageTab
            Accessible.name: modelData
            Label { id: tabName; anchors.centerIn: parent; text: tab.modelData; size: 16 }
            MouseArea { anchors.fill: parent; onClicked: { catalog.tab = tab.modelData; root.toGrid() } }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: grid.count === 0
        text: catalog.search.length ? "Nothing matches “" + catalog.search + "”." : "Nothing here yet."
        color: Style.soft
    }
    GridView {
        id: grid
        anchors { left: parent.left; right: parent.right; leftMargin: Style.px(40); rightMargin: Style.px(40); top: tabs.bottom; topMargin: Style.px(8); bottom: footer.top }
        readonly property int columns: Math.max(1, Math.floor(width / Style.px(190)))
        cellWidth: Math.floor(width / columns)
        cellHeight: Style.px(212)
        clip: true
        focus: true
        model: catalog.apps
        onCountChanged: if (currentIndex < 0 && count) currentIndex = 0
        keyNavigationEnabled: true
        boundsBehavior: Flickable.StopAtBounds
        function open() { if (currentItem) menu.startApp(currentItem.key) }
        Keys.onUpPressed: event => { if (currentIndex < columns) tabs.forceActiveFocus(); else event.accepted = false }
        // Holding Enter shows the options, so opening waits until it's let go.
        property bool held: false
        Timer { id: hold; interval: 500; onTriggered: { grid.held = false; root.options(grid.currentItem) } }
        onActiveFocusChanged: { held = false; hold.stop() }
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) { held = true; hold.restart() } }
        Keys.onReleased: event => {
            if (event.key !== Qt.Key_Return || event.isAutoRepeat)
                return
            hold.stop()
            if (held)
                open()
            held = false
        }
        Keys.onEnterPressed: open()
        Keys.onSpacePressed: event => { if (catalog.search.length) event.accepted = false; else open() }

        delegate: Item {
            id: tile
            required property int index
            required property string key
            required property string name
            required property var appIcon
            required property string note
            readonly property bool picture: typeof appIcon === "string" && appIcon.startsWith("/")
            readonly property bool selected: GridView.isCurrentItem && (grid.activeFocus || catalog.search.length > 0)
            width: grid.cellWidth
            height: grid.cellHeight
            Accessible.role: Accessible.Button
            Accessible.name: name
            Rectangle {
                anchors { fill: parent; margins: Style.px(8) }
                radius: Style.px(10)
                color: tile.selected ? Style.focusFill : Style.card
                border.width: tile.selected ? 3 : 0
                border.color: Style.focus
                Image {
                    visible: tile.picture
                    anchors { fill: parent; margins: Style.px(8); bottomMargin: Style.px(42) }
                    source: tile.picture ? "file://" + tile.appIcon.split("/").map(encodeURIComponent).join("/") : ""
                    sourceSize.height: Style.px(400)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
                Kirigami.Icon {
                    visible: !tile.picture
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: Style.px(36) }
                    width: Style.px(92); height: width
                    source: tile.picture ? "" : tile.appIcon
                    fallback: "application-x-executable"
                }
                Label {
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Style.px(10) }
                    horizontalAlignment: Text.AlignHCenter
                    text: tile.name
                    size: 16
                }
                Label {
                    anchors { right: parent.right; top: parent.top; margins: Style.px(8) }
                    readonly property bool favourite: catalog.favourites.some(app => app.key === tile.key)
                    visible: favourite || tile.note.length > 0
                    width: Math.min(implicitWidth, tile.width - Style.px(32))
                    text: favourite ? "Favourite" : tile.note
                    size: 12
                    color: "#7cc4f0"
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onPositionChanged: { grid.currentIndex = tile.index; if (!field.activeFocus) grid.forceActiveFocus() }
                    onClicked: mouse => mouse.button === Qt.RightButton ? root.options(tile) : menu.startApp(tile.key)
                    onPressAndHold: mouse => { if (mouse.button === Qt.LeftButton) root.options(tile) }
                }
            }
        }
    }

    Rectangle {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: Style.px(44)
        color: Style.footer
        Row {
            anchors { left: parent.left; leftMargin: Style.px(20); verticalCenter: parent.verticalCenter }
            spacing: Style.px(20)
            Hint { button: "A"; text: "Open" }
            Hint { button: "X"; text: "Options"; visible: !!grid.currentItem && !grid.currentItem.key.startsWith(":") }
            Hint { button: "Y"; text: field.activeFocus ? "Keyboard" : "Search" }
            Row { spacing: Style.px(5); Hint { button: "LB" } Hint { button: "RB"; text: "Change tab" } }
            Hint { button: "B"; text: catalog.search.length ? "Clear search" : "Back" }
        }
    }
}
