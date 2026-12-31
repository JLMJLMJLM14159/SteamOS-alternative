// SPDX-License-Identifier: GPL-2.0-or-later
// What the home screen gets from the side menu: the apps that are open, and the favourites.
// There's one list of favourites, so the home screen's row and the side menu's always have the same apps in them.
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
    property var order: [] // the side menu's list, which decides who comes first

    signal firstAdded // the row was empty until now

    // What to show on the home screen
    readonly property alias favourites: favourites
    readonly property alias openApps: openApps

    ListModel { id: favourites }
    ListModel { id: openApps }

    // Changes a row in place, so the selection doesn't jump. Every entry has the same roles.
    function fill(model, entries) {
        const at = (key, from) => {
            for (let i = from; i < model.count; ++i) {
                if (model.get(i).key === key)
                    return i;
            }
            return -1;
        };
        entries.forEach((entry, i) => {
            const old = at(entry.key, i);
            if (old < 0)
                model.insert(i, entry);
            else {
                if (old !== i)
                    model.move(old, i, 1);
                model.set(i, entry);
            }
        });
        if (model.count > entries.length)
            model.remove(entries.length, model.count - entries.length);
    }

    function showFavourites() {
        const tile = (key, name, comment, icon, app, action) => ({key: key, ApplicationNameRole: name, ApplicationCommentRole: comment,
                                                                 ApplicationIconRole: icon, ApplicationStorageIdRole: app, action: action});
        const list = Plasmoid.favsListModel;
        const place = app => { const at = order.indexOf(app.storageId); return at < 0 ? order.length : at; };
        const tiles = Array.from({length: list.count}, (_, row) => list.itemMap(row)).sort((a, b) => place(a) - place(b)).map(
            app => tile(app.storageId, app.name, app.comment ?? "", app.icon, app.storageId, ""));
        if (!tiles.length)
            tiles.push(tile(":add", "Add favourites", "", "list-add", "", "add"));
        tiles.push(tile(":all", "All apps", "", "view-app-grid-symbolic", "", "all"));
        const wasEmpty = favourites.count > 0 && favourites.get(0).action === "add";
        fill(favourites, tiles);
        if (wasEmpty && list.count)
            firstAdded();
    }

    function showOpen(json) {
        fill(openApps, JSON.parse(json).map(app => ({key: app.key, name: app.name, iconName: app.icon, attention: app.attention})));
    }

    function openAllApps() {
        call("Open", [new DBus.string("apps")]);
    }
    function search(typed) {
        call("Search", [new DBus.string(typed)]);
    }
    function options(key) {
        call("Options", [new DBus.string(key)]);
    }
    function switchTo(key) {
        call("SwitchTo", [new DBus.string(key)]);
    }

    Component.onCompleted: showFavourites()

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
                console.warn("Side menu:", member, reply.error.message);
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
        order = wanted;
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
        showFavourites();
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
        call("OpenApps", [], showOpen);
    }

    DBus.DBusServiceWatcher {
        busType: DBus.BusType.Session
        watchedService: "org.consolesession.Menu"
        onRegisteredChanged: {
            root.ready = false;
            if (registered)
                root.start();
            else
                openApps.clear();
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
        function dbusOpenAppsChanged(json) {
            root.showOpen(json);
        }
    }

    Connections {
        target: Plasmoid.favsListModel
        function onCountChanged() {
            root.showFavourites();
            // The rest is for changes made in "Edit Home Screen"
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
