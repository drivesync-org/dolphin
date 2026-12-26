# Fedora packages

Use Podman from the repository root. Make is optional. The image contains the
compiler, KDE development packages, CMake and RPM tools.

```sh
make rpm                    # Fedora 45
make rpm FEDORA=44
make rpm FEDORA=rawhide
make packages               # all three
bash scripts/build.sh fedora 45  # equivalent to make rpm
SRPM_ONLY=1 make rpm        # source package only
```

VS Code runs the default RPM task with Ctrl+Shift+B or F5. These shortcuts
call Bash directly and require Podman. Each target writes its RPMs to `dist/fedora-<target>/`.
Build inputs come from the working tree, including uncommitted source changes.
The project is mounted read-only. No host packages are installed.

Each build checks the version, downloads and verifies the KDE Dolphin 26.12.0
source archive for the SRPM, builds the plugins and runs CTest on a private
D-Bus plus the release tests. RPM rebuilds from the SRPM need no source downloads.
Only a matching libdolphinprivate enables centered service logos. Other Dolphin
versions still get status overlays and the context menu.

To install the unsigned main RPM you built locally on Fedora 45, adjust the version and architecture
in the example, then reopen Dolphin.

```sh
sudo dnf install ./dist/fedora-45/drivesync-dolphin-0.1.0-1.fc45.x86_64.rpm
```

Do not mix a preview plugin path with a system installation. Use
`rpm -qpl <package.rpm>` to inspect the files before installing.

## Releases

Branch and pull request jobs test the three Fedora targets and upload RPMs as
workflow artifacts. For a release, configure COPR_LOGIN and COPR_TOKEN in the
GitHub environment `copr` for the project `rafatosta/drivesync`.

From a clean main branch, `make publish-tag 0.1.0` checks or advances VERSION,
the RPM spec and AppStream metadata, runs a Fedora 45 package build, then
commits version changes and pushes main and the annotated tag atomically.
This command publishes externally. A matching v-prefixed tag starts the release
workflow. It waits for the three package builds and COPR before publishing the
RPMs and SHA256SUMS to GitHub Releases. SemVer prereleases are marked as such.

The packaging and release automation is adapted from
[DriveSync for Nautilus](https://github.com/drivesync-org/nautilus) under GPL-3.0-or-later.

## COPR SCM builds

Use Git with `https://github.com/drivesync-org/dolphin.git`, spec path
`packaging/rpm/drivesync-dolphin.spec` and SRPM builder `rpkg`.
Keep the repository root as the checkout. The rpkg preprocessor locates
`scripts/prepare-sources.sh` relative to the spec, builds the project archive
and verifies the KDE source download. The binary build uses only SRPM contents.

To check the same path locally in a Git checkout with rpkg, Python 3, tar,
gzip, curl and coreutils installed, run:

```sh
mkdir -p dist/scm
rpkg srpm --spec packaging/rpm/drivesync-dolphin.spec --outdir "$PWD/dist/scm"
```

SCM builds read the remote Git revision. The GitHub release job also submits
a tested SRPM to COPR. Avoid an additional automatic tag webhook if you only
want one submission per release.

## How it works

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

## Build from source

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
