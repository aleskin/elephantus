# Thin wrapper over CMake. Override the cmake binary with `make CMAKE=/path/to/cmake`.
CMAKE     ?= cmake
CTEST     ?= $(patsubst %cmake,%ctest,$(CMAKE))
CPACK     ?= $(patsubst %cmake,%cpack,$(CMAKE))
BUILD_DIR ?= build
JOBS      ?= $(shell nproc 2>/dev/null || echo 4)

.PHONY: all deps build test run run-dev shots perf package clean format bump-dry bump-version art art-models art-compare art-all art-pick art-cut music music-video voice voice-list voice-try voice-check

all: build

# Packages for the build (asks for sudo): Ubuntu, Debian, RHEL/Rocky/Alma, Fedora, openSUSE, Arch.
deps:
	./scripts/install-deps.sh

# build/Makefile appears only after a configure that worked, so a failed one is run again.
$(BUILD_DIR)/Makefile:
	$(CMAKE) -S . -B $(BUILD_DIR)

build: $(BUILD_DIR)/Makefile
	$(CMAKE) --build $(BUILD_DIR) -j $(JOBS)

test: build
	$(CTEST) --test-dir $(BUILD_DIR) --output-on-failure

# LEVEL=N starts the mini-game at level N.
run: build
	./$(BUILD_DIR)/circus_elephant $(if $(LEVEL),--level $(LEVEL))

# The dev build (CEL-00066): keys 1..9 start that level, R starts this level again.
run-dev: build
	./$(BUILD_DIR)/circus_elephant_dev $(if $(LEVEL),--level $(LEVEL))

# Scripted runs from tests/scripts/<mini-game>/ -> PNG frames in
# $(BUILD_DIR)/shots/<mini-game>/ (CEL-00023); menu screens -> $(BUILD_DIR)/shots/screens/.
SHOTS_DIR ?= $(BUILD_DIR)/shots
shots: build
	@for dir in tests/scripts/*/; do \
		game=$$(basename $$dir); \
		mkdir -p $(SHOTS_DIR)/$$game; \
		for script in $$dir*.txt; do \
			echo "shots: $$script"; \
			./$(BUILD_DIR)/circus_elephant --minigame $$game --script $$script \
				--shots $(SHOTS_DIR)/$$game || exit 1; \
		done; \
	done
	@echo "shots: menu screens"
	@./$(BUILD_DIR)/circus_elephant --screens $(SHOTS_DIR)/screens
	@ls -R $(SHOTS_DIR)

# Frame times (CEL-00069): plays the scripts drawing every frame of the optimized build; 95 of 100
# frames must take at most PERF_BUDGET milliseconds.
RELEASE_DIR ?= build-release
PERF_SCRIPTS ?= circus/level_3 circus/level_4 circus/level_5 street/level_4 street/level_5 snake/level_3 chase/round
PERF_BUDGET ?= 10
perf:
	$(CMAKE) -S . -B $(RELEASE_DIR) -DCMAKE_BUILD_TYPE=Release
	$(CMAKE) --build $(RELEASE_DIR) -j $(JOBS) --target circus_elephant
	@for script in $(PERF_SCRIPTS); do \
		./$(RELEASE_DIR)/circus_elephant --minigame $$(dirname $$script) \
			--perf tests/scripts/$$script.txt --perf-budget $(PERF_BUDGET) || exit 1; \
	done

# Release archive like the one on GitHub Releases (CEL-00100): optimized build in
# $(RELEASE_DIR)/ -> dist/elephantus-<version>-linux-x86_64.tar.gz; the .deb where dpkg is there and the
# .rpm where rpmbuild is (CEL-00184).
package:
	$(CMAKE) -S . -B $(RELEASE_DIR) -DCMAKE_BUILD_TYPE=Release
	$(CMAKE) --build $(RELEASE_DIR) -j $(JOBS)
	./scripts/package.sh $(RELEASE_DIR) linux-x86_64
	if command -v dpkg-deb >/dev/null; then $(CPACK) --config $(RELEASE_DIR)/CPackConfig.cmake -G DEB; fi
	if command -v rpmbuild >/dev/null; then $(CPACK) --config $(RELEASE_DIR)/CPackConfig.cmake -G RPM; fi

clean:
	rm -rf $(BUILD_DIR) $(RELEASE_DIR) dist

# Version bump: Makefile.version + CHANGELOG.md + TODO.md, one commit. TYPE=patch|minor|major.
bump-dry:
	python3 scripts/bump.py $(or $(TYPE),patch) --dry-run

bump-version:
	python3 scripts/bump.py $(or $(TYPE),patch)

# Art (CEL-00067-03): drawing + brief -> fal.ai -> art/$(OBJ)/candidates/. Key in .env.
#   make art-models                         image models and prices
#   make art OBJ=elephant [MODEL=...] [N=3]   one model (default one in art/models.txt)
#   make art-compare OBJ=elephant [MODELS=a,b]  same drawing through several models + sheet
#   make art-all [ONLY=snake,parrot] [N=2]      every object with a brief, default model
art-models:
	python3 scripts/art.py models

art:
	python3 scripts/art.py gen $(OBJ) $(if $(MODEL),--model $(MODEL)) $(if $(N),--n $(N)) $(if $(SRC),--src $(SRC))

art-compare:
	python3 scripts/art.py compare $(OBJ) $(if $(MODELS),--models $(MODELS)) $(if $(N),--n $(N)) $(if $(SRC),--src $(SRC))

art-all:
	python3 scripts/art.py all $(if $(ONLY),--only $(ONLY)) $(if $(MODEL),--model $(MODEL)) $(if $(N),--n $(N))

art-pick:
	python3 scripts/art.py pick $(OBJ) $(FILE)

art-cut:
	python3 scripts/art.py cut $(OBJ) $(if $(SRC),--src $(SRC)) $(ARGS)

# Music (CEL-00044): art/music/*.txt, the notes -> assets/sounds/music/*.ogg.
#   make music [ONLY=snake,clown] [SOUNDFONT=file.sf2]
music:
	python3 scripts/music.py render $(if $(ONLY),--only $(ONLY)) $(if $(SOUNDFONT),--soundfont $(SOUNDFONT))

# Music for the lesson videos, not for the game (CEL-00167): art/music/video/*.txt -> art/music/candidates/video/.
music-video:
	python3 scripts/music.py render --songs art/music/video --out art/music/candidates/video $(if $(ONLY),--only $(ONLY)) $(if $(SOUNDFONT),--soundfont $(SOUNDFONT))

# Voice (CEL-00128, CEL-00129): art/voice/lines.txt -> Together AI text-to-speech -> assets/sounds/voice/.
#   make voice-list [VLANG=en]               models and voices for a language
#   make voice-try ID=alle_op [VOICES=a,b]   candidates in art/voice/candidates/ID/
#   make voice [ONLY=alle_op,bravo]          lines for the game
#   make voice-check [ONLY=...]              speech recognition: is the line clear?
voice-list:
	python3 scripts/voice.py voices --lang $(or $(VLANG),en)

voice-try:
	python3 scripts/voice.py try $(ID) $(if $(VOICES),--voices "$(VOICES)") $(if $(MODEL),--model $(MODEL))

voice:
	python3 scripts/voice.py say $(if $(ONLY),--only $(ONLY))

voice-check:
	python3 scripts/voice.py check $(if $(ONLY),--only $(ONLY))

# Code style (.clang-format: Allman, 4 spaces). Override the binary with CLANG_FORMAT=...
CLANG_FORMAT ?= clang-format
format:
	$(CLANG_FORMAT) -i $$(git ls-files '*.cpp' '*.hpp')
