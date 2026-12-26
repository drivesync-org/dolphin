ARG FEDORA=45
FROM registry.fedoraproject.org/fedora:${FEDORA}
RUN dnf install -y --setopt=install_weak_deps=False python3 python3-dbus python3-gobject-base dbus-daemon rpm-build gcc-c++ make cmake extra-cmake-modules qt6-qtbase-devel kf6-kio-devel kf6-kcoreaddons-devel kf6-ki18n-devel dolphin tar gzip findutils && dnf clean all
WORKDIR /src
