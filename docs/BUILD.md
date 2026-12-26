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
