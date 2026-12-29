CXXFLAGS ?= -O3 -Wall -Wextra -Wpedantic
CPPFLAGS += -Isrc $(shell pkg-config --cflags sdl2 libpng)
LDLIBS += $(shell pkg-config --libs sdl2 libpng)
PREFIX ?= $(HOME)/.local

build/life-saver: src/main.cpp src/render.hpp src/life.hpp src/scenes.hpp src/omarchy.hpp | build
	$(CXX) -std=c++17 $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)

build:
	mkdir -p $@

build/test-life: tests/life.cpp src/life.hpp src/scenes.hpp src/omarchy.hpp | build
	$(CXX) -std=c++17 $(CPPFLAGS) $(CXXFLAGS) $< -o $@

.PHONY: test install
build/test-viewer: tests/viewer.cpp src/main.cpp src/render.hpp src/life.hpp src/scenes.hpp src/omarchy.hpp | build
	$(CXX) -std=c++17 $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)

test: build/test-life build/test-viewer build/life-saver
	./build/test-life
	SDL_VIDEODRIVER=dummy timeout 8 ./build/test-viewer
	@set -e; for rule in conway immigration highlife brain; do \
		./build/life-saver --rule $$rule --seed 42 --size 800x450 --frames 50 --snapshot build/$$rule.png; \
	done

install: build/life-saver
	install -Dm755 $< $(PREFIX)/bin/life-saver
	sed "s|^Exec=.*|Exec=$(PREFIX)/bin/life-saver|" life-saver.desktop > build/life-saver.desktop
	install -Dm644 build/life-saver.desktop $(PREFIX)/share/applications/life-saver.desktop
	install -Dm644 life-saver.svg $(PREFIX)/share/icons/hicolor/scalable/apps/life-saver.svg
