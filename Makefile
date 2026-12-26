PREFIX ?= /usr
BUILD_DIR ?= build/cmake
DOLPHIN_SOURCE_DIR ?=
.PHONY: all test install clean
all:
	cmake -S . -B "$(BUILD_DIR)" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$(PREFIX)" -DDOLPHIN_SOURCE_DIR="$(DOLPHIN_SOURCE_DIR)" -DBUILD_TESTING=OFF
	cmake --build "$(BUILD_DIR)" --parallel
test:
	cmake -S . -B "$(BUILD_DIR)" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$(PREFIX)" -DDOLPHIN_SOURCE_DIR="$(DOLPHIN_SOURCE_DIR)" -DBUILD_TESTING=ON
	cmake --build "$(BUILD_DIR)" --parallel
	ctest --test-dir "$(BUILD_DIR)" --output-on-failure
	python3 -m unittest discover -s tests
install: all
	DESTDIR="$(DESTDIR)" cmake --install "$(BUILD_DIR)"
clean:
	cmake -E remove_directory build/cmake

FEDORA ?= 45
.PHONY: rpm packages
rpm:
	bash scripts/build.sh fedora $(FEDORA)
packages:
	bash scripts/build.sh fedora 44
	bash scripts/build.sh fedora 45
	bash scripts/build.sh fedora rawhide

ifeq ($(firstword $(MAKECMDGOALS)),publish-tag)
release_version := $(word 2,$(MAKECMDGOALS))
ifneq ($(words $(MAKECMDGOALS)),2)
$(error Usage: make publish-tag <version>)
endif
ifeq ($(filter 0% 1% 2% 3% 4% 5% 6% 7% 8% 9%,$(release_version)),)
$(error Expected a numeric SemVer version)
endif
export DRIVESYNC_RELEASE_VERSION := $(release_version)
.PHONY: $(release_version)
$(release_version): ;
endif

.PHONY: publish-tag
publish-tag:
	@python3 scripts/publish-tag.py "$$DRIVESYNC_RELEASE_VERSION"
