// SPDX-License-Identifier: GPL-2.0-or-later
// Apps like Steam draw their own title bar, with a button that shrinks the window. Put such windows back.
// Only windows that were full size before: small ones, like loading windows, are left alone.
const FULL = 3;

function watch(window) {
    if (!window.normalWindow) return;
    let wasFull = window.maximizeMode === FULL;
    let tries = [];
    const keep = () => {
        if (window.maximizeMode === FULL) {
            wasFull = true;
            return;
        }
        if (!wasFull || !window.maximizable || window.fullScreen || window.move || window.resize) return;
        // An app that keeps shrinking itself wins, or the two would go back and forth forever.
        const now = Date.now();
        tries = tries.filter((time) => now - time < 2000);
        if (tries.length >= 4) {
            wasFull = false;
            return;
        }
        tries.push(now);
        window.setMaximize(true, true);
    };
    window.maximizedChanged.connect(keep);
    window.fullScreenChanged.connect(keep);
    window.interactiveMoveResizeFinished.connect(keep);
}

workspace.windowList().forEach(watch);
workspace.windowAdded.connect(watch);
