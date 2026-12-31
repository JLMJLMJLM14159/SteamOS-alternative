// SPDX-License-Identifier: GPL-2.0-or-later
// kwinrulesrc keeps every app full size, but dragging a browser tab moves its window without asking the rules.
// The window still counts as full size, just in the wrong place, so put it back once it's let go.
// Pop-ups and small videos aren't full size, so they stay where you drag them.
const FULL = 3;

function watch(window) {
    window.interactiveMoveResizeFinished.connect(() => {
        if (window.maximizeMode !== FULL || window.fullScreen) return;
        const area = workspace.clientArea(KWin.MaximizeArea, window);
        const now = window.frameGeometry;
        if (now.x !== area.x || now.y !== area.y || now.width !== area.width || now.height !== area.height) {
            window.frameGeometry = area;
        }
    });
}

workspace.windowList().forEach(watch);
workspace.windowAdded.connect(watch);
