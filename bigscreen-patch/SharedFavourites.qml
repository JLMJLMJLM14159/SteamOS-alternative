// SPDX-License-Identifier: GPL-2.0-or-later
// One list of favourites: the home screen's row and the side menu's always have the same apps in them.
// Changes made here are passed on one at a time, so an app that only one of the two knows about is never lost.
import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus
import org.kde.private.biglauncher

Item {
    id: root

    property var here: [] // the apps in Bigscreen's row
    property bool ready: false // has the side menu told us its list?
    property bool updating: false

    // What to show in the row: something to press when there's nothing in it yet
    readonly property var model: Plasmoid.favsListModel.count > 0 ? Plasmoid.favsListModel : nothingYet

    ListModel {
        id: nothingYet
        Component.onCompleted: append({
            ApplicationNameRole: "Add favourites",
            ApplicationCommentRole: "",
            ApplicationIconRole: "list-add",
            ApplicationStorageIdRole: ""
        })
    }

    function call(member, args, done) {
        const reply = DBus.SessionBus.asyncCall({
            service: "org.consolesession.Menu",
            path: "/Menu",
            iface: "org.consolesession.Menu",
            member: member,
            arguments: args
        });
        reply.finished.connect(() => {
            if (reply.isError)
                console.warn("Favourites:", member, reply.error.message);
            else if (done)
                done(reply.value);
        });
    }

    function current() {
        const favourites = Plasmoid.favsListModel;
        return Array.from({length: favourites.count}, (_, row) => favourites.itemMap(row).storageId);
    }

    // The menu's list is the one that counts
    function take(list) {
        const wanted = Array.from(list);
        const apps = Plasmoid.applicationListModel;
        updating = true;
        for (let row = Plasmoid.favsListModel.count - 1; row >= 0; --row) {
            const favourite = Plasmoid.favsListModel.itemMap(row);
            if (!wanted.includes(favourite.storageId))
                FavsManager.removeFav(favourite);
        }
        const have = current();
        for (const id of wanted.filter(id => !have.includes(id))) {
            for (let row = 0; row < apps.rowCount(); ++row) {
                const app = apps.itemMap(row);
                if (app.storageId === id) {
                    FavsManager.addFav(app);
                    break;
                }
            }
        }
        here = current();
        updating = false;
    }

    function start() {
        // Favourites chosen before the two were shared go to the menu as well
        call("Favourites", [], list => {
            const known = Array.from(list);
            const extra = current().filter(id => !known.includes(id));
            extra.forEach(id => call("SetFavourite", [new DBus.string(id), new DBus.bool(true)]));
            take(known.concat(extra));
            ready = true;
        });
    }

    DBus.DBusServiceWatcher {
        busType: DBus.BusType.Session
        watchedService: "org.consolesession.Menu"
        onRegisteredChanged: {
            root.ready = false;
            if (registered)
                root.start();
        }
        Component.onCompleted: if (registered && !root.ready) root.start()
    }

    DBus.SignalWatcher {
        busType: DBus.BusType.Session
        service: "org.consolesession.Menu"
        path: "/Menu"
        iface: "org.consolesession.Menu"
        function dbusFavouritesChanged(list) {
            if (root.ready)
                root.take(list);
        }
    }

    Connections {
        target: Plasmoid.favsListModel
        // Someone used "Edit Home Screen"
        function onCountChanged() {
            if (root.updating || !root.ready)
                return;
            const now = root.current();
            const before = root.here;
            root.here = now;
            now.filter(id => !before.includes(id)).forEach(id => root.call("SetFavourite", [new DBus.string(id), new DBus.bool(true)]));
            before.filter(id => !now.includes(id)).forEach(id => root.call("SetFavourite", [new DBus.string(id), new DBus.bool(false)]));
        }
    }
}
