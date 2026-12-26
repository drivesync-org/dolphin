# DriveSync for Dolphin

Two KDE Frameworks 6 plugins integrate [DriveSync](https://github.com/drivesync-org/drivesync)
with Dolphin. The overlay plugin marks synchronized, checking, syncing,
pending and problem states. Online-only files show a blue cloud unless the installed DriveSync MIME icon already includes one. Dropbox Paper and Google Drive web links retain their native link icons without cloud or download overlays. The context menu opens the account or its diagnostics
for a single local item in a managed folder. Nested folders use the closest root.

With **Show Service Logos on Folders** enabled, the optional Dolphin 26.12.0
adapter changes only the in-memory icon of a synchronized root. It preserves
custom icons and never writes a `.directory` file. If you previously used the
file-based plugin, remove only its unchanged `.directory` files marked with
`X-DriveSync-Dolphin=true`. Check any cloud deletion prompt before approving it.

Start DriveSync and enable **Share Synchronization Details** to publish local paths.
This setting makes those paths readable by other applications on the session bus.
With sharing off or DriveSync stopped, the plugins show no actions or emblems.
The plugins use the production [Files1 API](https://github.com/drivesync-org/drivesync/blob/main/docs/DBUS_API.md#files1)
and never start the sync engine. File queries run asynchronously in batches of up
to 256, with subsequent updates delivered by signals.

## Build and install

For Fedora RPMs, run `make rpm` or `bash scripts/build.sh fedora 45`. See [package builds](docs/BUILD.md) for other targets and releases.

Requires CMake 3.22+, a C++17 compiler, extra-cmake-modules, Qt 6 Widgets and
D-Bus, KF6 KIO and CoreAddons development packages.

For centered logos, add `-DDOLPHIN_SOURCE_DIR=/path/to/dolphin-26.12.0`
to the configure command, pointing to the [Dolphin source tree](https://github.com/KDE/dolphin/tree/v26.12.0).
This requires C++20, KF6 I18n headers and the matching Dolphin private library.
Other releases retain the standard KIO status overlays and menu without loading
the private adapter. Recheck the model API before supporting a new release.

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
sudo cmake --install build
```

Restart Dolphin after installation. For a temporary preview without installing,
put the two modules in the following layout and launch a fresh Dolphin process
with the parent directory on the Qt plugin path.

```sh
for status in remote download syncing; do
    install -Dm644 "icons/$status-22.svg" "$HOME/.local/share/icons/hicolor/scalable/emblems/emblem-drivesync-$status.svg"
done
for provider in dropbox google onedrive; do
    install -Dm644 "icons/$provider.svg" "$HOME/.local/share/icons/hicolor/scalable/places/drivesync-folder-$provider.svg"
done
mkdir -p build/preview/kf6/{overlayicon,kfileitemaction}
if test -f build/folders-26.12.0.so; then
    install -Dm755 build/folders-26.12.0.so build/preview/drivesync/folders-26.12.0.so
fi
cp build/drivesyncoverlay.so build/preview/kf6/overlayicon/
cp build/drivesyncactions.so build/preview/kf6/kfileitemaction/
QT_PLUGIN_PATH="$PWD/build/preview${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}" dolphin --new-window
```

## Integration test

Install dbus-run-session, Python 3, dbus-python and PyGObject. The test loads
both modules on an isolated session bus with a simulated Files1 service.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
