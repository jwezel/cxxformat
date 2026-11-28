BUILD_TYPE ?= Release
BUILD_TYPE_LOWER := $(shell echo $(BUILD_TYPE) | tr '[:upper:]' '[:lower:]')
CONAN_DIR := build/build-$(BUILD_TYPE_LOWER)
NATIVE_FILE := $(CONAN_DIR)/conan/conan_meson_native.ini
MESON_DIR := build/meson

.PHONY: all configure build test install clean dump format

all: build

configure:
	conan profile detect --force
	conan install . --output-folder=build -s build_type=$(BUILD_TYPE) \
		-s compiler.cppstd=23 --build=missing
	meson setup $(MESON_DIR) --native-file $(NATIVE_FILE)

build:
	meson compile -C $(MESON_DIR)

test:
	meson test -C $(MESON_DIR) --print-errorlogs

install:
	meson install -C $(MESON_DIR)

dump:
	$(MESON_DIR)/src/c++format --dump-config

format:
	$(MESON_DIR)/src/c++format -i src
	$(MESON_DIR)/src/c++format --check src

clean:
	rm -rf build
