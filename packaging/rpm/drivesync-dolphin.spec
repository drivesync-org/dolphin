# rpkg builds its SRPM from a Git checkout. Plain rpmbuild already has these sources.
# {{{ if [[ -n "${OUTDIR:-}" ]]; then bash "$(dirname "$INPUT_PATH")/../../scripts/prepare-sources.sh" "$OUTDIR"; fi }}}
Name: drivesync-dolphin
Version: 0.1.0
Release: 1%{?dist}
Summary: DriveSync integration for KDE Dolphin
License: GPL-3.0-or-later
URL: https://github.com/drivesync-org/dolphin
Source0: %{name}-%{version}.tar.gz
Source1: https://github.com/KDE/dolphin/archive/refs/tags/v26.12.0.tar.gz#/dolphin-26.12.0.tar.gz
BuildRequires: gcc-c++, cmake, make, extra-cmake-modules
BuildRequires: qt6-qtbase-devel, kf6-kio-devel, kf6-kcoreaddons-devel, kf6-ki18n-devel, dolphin
BuildRequires: python3, python3-dbus, python3-gobject-base, dbus-daemon
Requires: dolphin
Requires: hicolor-icon-theme

%description
Show sync status, service logos and DriveSync account actions in Dolphin.

%prep
%setup -q -a 1

%build
options=()
if test -f %{_libdir}/libdolphinprivate.so.26.12.0; then
    options+=("-DDOLPHIN_SOURCE_DIR=$PWD/dolphin-26.12.0")
fi
%cmake -DBUILD_TESTING=ON -DKDE_INSTALL_PLUGINDIR=%{_libdir}/qt6/plugins "${options[@]}"
%cmake_build

%install
%cmake_install
touch folders.list
if test -f %{buildroot}%{_libdir}/qt6/plugins/drivesync/folders-26.12.0.so; then
    echo '%{_libdir}/qt6/plugins/drivesync' > folders.list
fi

%check
%ctest
python3 -m unittest discover -s tests

%files -f folders.list
%license LICENSE
%doc README.md docs/BUILD.md
%{_libdir}/qt6/plugins/kf6/overlayicon/drivesyncoverlay.so
%{_libdir}/qt6/plugins/kf6/kfileitemaction/drivesyncactions.so
%{_datadir}/icons/hicolor/*/emblems/emblem-drivesync-remote.svg
%{_datadir}/icons/hicolor/scalable/places/drivesync-folder-*.svg
%{_datadir}/metainfo/com.rtosta.DriveSync.Dolphin.metainfo.xml
%{_datadir}/icons/hicolor/scalable/apps/com.rtosta.DriveSync.Dolphin.svg

%changelog
* Sat Dec 26 2026 DriveSync Project <drivesync-org@users.noreply.github.com> - 0.1.0-1
- Package the Dolphin plugins and optional in-memory folder icon adapter.
