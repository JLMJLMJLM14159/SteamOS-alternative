# SPDX-License-Identifier: GPL-2.0-or-later
# Our pages in Bigscreen's Settings. Each folder is one page.
foreach(page notifications power nightlight startup sidemenu storage wallpaper about more)
    add_subdirectory(${page})
endforeach()
