# Local Windows x64 builds from WSL (Ubuntu/Debian).
# First run: make setup
# Later:     make
# Debug:     make BUILD_TYPE=Debug
# Install:   make deploy XPLANE_DIR="/mnt/c/X-Plane 12"

.DEFAULT_GOAL := build
.RECIPEPREFIX := >
SHELL := /bin/bash

JOBS ?= 4
BUILD_TYPE ?= Release
SDK_RELEASE ?= 420
SDK_URL ?= https://developer.x-plane.com/wp-content/plugins/code-sample-generation/sdk_zip_files/XPSDK$(SDK_RELEASE).zip

SDK_HEADER := SDK/CHeaders/XPLM/XPLMDefs.h
BUILD_DIR := build/win
PLUGIN := $(BUILD_DIR)/win_x64/winctrl.xpl
XPLANE_DIR ?=

.PHONY: help setup deps sdk configure build deploy clean

help:
> @printf '%s\n' \
>   'make setup            - install build tools, download SDK and compile' \
>   'make                  - compile Windows x64 plugin (Release)' \
>   'make BUILD_TYPE=Debug - compile with debug symbols' \
>   'make deploy XPLANE_DIR="/mnt/d/X-Plane 12" - build and install (close X-Plane first)' \
>   'make clean            - remove Windows build output only' \
>   'Options: JOBS=4 BUILD_TYPE=Release SDK_RELEASE=420 (existing SDK is reused)'

setup: deps
> $(MAKE) build

deps:
> sudo apt-get update
> sudo apt-get install -y build-essential cmake mingw-w64 ca-certificates wget unzip file

sdk:
> @set -euo pipefail; \
> if [[ -f "$(SDK_HEADER)" && -d SDK/Libraries/Win ]]; then \
>   echo "Using existing SDK"; \
> elif [[ -e SDK ]]; then \
>   echo "Incomplete SDK folder. Move it aside and rerun make." >&2; exit 1; \
> else \
>   tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
>   wget -O "$$tmp/sdk.zip" "$(SDK_URL)"; \
>   unzip -q "$$tmp/sdk.zip" -d "$$tmp"; \
>   test -f "$$tmp/$(SDK_HEADER)" && test -d "$$tmp/SDK/Libraries/Win" || { echo "Unexpected SDK archive structure" >&2; exit 1; }; \
>   mv "$$tmp/SDK" SDK; \
> fi

configure: sdk
> @set -euo pipefail; \
> command -v cmake >/dev/null && command -v x86_64-w64-mingw32-g++ >/dev/null || { echo "Run make setup first." >&2; exit 1; }; \
> version=$$(awk '$$1 == "#define" && $$2 == "kXPLM_Version" { gsub(/[()]/, "", $$3); print $$3; exit }' "$(SDK_HEADER)"); \
> [[ "$$version" =~ ^[0-9]+$$ && "$$version" -ge 400 ]] || { echo "Expected X-Plane 12 SDK, got '$$version'" >&2; exit 1; }; \
> cmake -S . -B "$(BUILD_DIR)" \
>   -DCMAKE_TOOLCHAIN_FILE=toolchain-win.cmake \
>   -DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
>   -DSDK_VERSION="$$version"

build: configure
> cmake --build "$(BUILD_DIR)" --parallel "$(JOBS)"
> @test -s "$(PLUGIN)"
> @if [[ "$(BUILD_TYPE)" == "Release" ]]; then \
>   echo "Stripping release binary..."; \
>   x86_64-w64-mingw32-strip --strip-unneeded "$(PLUGIN)"; \
> fi
> @file "$(PLUGIN)" | grep -E 'PE32\+.*x86-64'
> @echo "Windows plugin ($(BUILD_TYPE)): $(PLUGIN)"
> @ls -lh "$(PLUGIN)"

deploy: build
> @set -euo pipefail; \
> [[ -n "$(XPLANE_DIR)" && -d "$(XPLANE_DIR)/Resources/plugins" ]] || { echo 'Set XPLANE_DIR to your X-Plane folder (WSL path).' >&2; exit 1; }; \
> dest="$(XPLANE_DIR)/Resources/plugins/winctrl"; \
> mkdir -p "$$dest/win_x64"; \
> if [[ -f "$$dest/win_x64/winctrl.xpl" ]]; then \
>   mkdir -p build/backups; \
>   backup=$$(mktemp build/backups/winctrl.xpl.XXXXXXXX); \
>   cp "$$dest/win_x64/winctrl.xpl" "$$backup"; \
>   echo "Previous plugin saved to $$backup"; \
> fi; \
> if [[ -d fonts ]]; then mkdir -p "$$dest/fonts"; cp -R fonts/. "$$dest/fonts/"; fi; \
> cp "$(PLUGIN)" "$$dest/win_x64/winctrl.xpl"; \
> echo "Installed: $$dest/win_x64/winctrl.xpl"

clean:
> rm -rf build/win