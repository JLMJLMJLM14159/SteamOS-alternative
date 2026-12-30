// Runs once for each user: swaps Bigscreen's slideshow of every wallpaper for ours. A wallpaper you picked is kept.
for (const desktop of desktops()) {
    if (desktop.wallpaperPlugin !== "org.kde.slideshow")
        continue;
    desktop.currentConfigGroup = ["Wallpaper", "org.kde.slideshow", "General"];
    if (String(desktop.readConfig("SlidePaths")) !== "/usr/share/wallpapers/")
        continue;
    desktop.wallpaperPlugin = "org.kde.image";
    desktop.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
    desktop.writeConfig("Image", "file:///usr/share/wallpapers/Vivid/");
}
