import os

app = os.environ["APP_NAME"] + ".app"
files = [(os.environ["APP_PATH"], app)]
symlinks = {"Applications": "/Applications"}
background = "buildscripts/packaging/macOS/musescore-dmg-background.tiff"
filesystem = "HFS+"
format = "UDRO"
default_view = "icon-view"
show_toolbar = False
show_status_bar = False
window_rect = ((0, 0), (589, 435))
arrange_by = None
icon_size = 120
icon_locations = {app: (150, 200), "Applications": (439, 200)}
