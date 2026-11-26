.DEFAULT_GOAL := help

PROJECT_NAME := cbzn
GITHUB_OWNER ?= tracecutter
GITHUB_REPO := $(GITHUB_OWNER)/$(PROJECT_NAME)

LLVM_BIN := $(shell if command -v brew >/dev/null 2>&1; then brew --prefix llvm 2>/dev/null | sed 's|$$|/bin|'; fi)
CLANG_FORMAT ?= $(or $(wildcard $(LLVM_BIN)/clang-format),clang-format)
CLANG_TIDY ?= $(or $(wildcard $(LLVM_BIN)/clang-tidy),clang-tidy)
GH ?= gh
REMOTE ?= git@github.com:$(GITHUB_REPO).git
TAG ?=
# Supported builds and their tests. Generated vector tables and legacy
# X11/Windows-only sources are outside this formatting pass.
STYLE_FILES ?= $(filter-out c_gpr.c generic.c unix2nt.c unix2nt.h c_hershey_simplex.h,$(wildcard *.c *.h *.m tests/*.c))
LINT_FILES ?= c_audio.c c_audio_engine.c

BINARY_BASE ?= HEAD

.PHONY: help init init-gh check check-binary check-style check-lint reformat preflight release pub-docs

help:
	@printf '%s\n' \
	  'init        Check local build prerequisites' \
	  'init-gh     Create or verify the private GitHub repository' \
	  'test        Run render, audio, CLI and generated-doc checks' \
	  'docs        Regenerate README instructions, help and manpage' \
	  'check-style Check formatting on the selected files' \
	  'check       Compare binaries first, then run style, lint and preflight' \
	  'check-binary Compare clean builds against BINARY_BASE (default HEAD)' \
	  'check-lint  Run Clang static analysis on selected C sources' \
	  'reformat    Format the selected files in place' \
	  'preflight   Run tests and build the supported local binaries' \
	  'release     Preflight, annotate and push TAG=<release-tag>' \
	  'pub-docs    Dispatch the GitHub Pages documentation workflow' \
	  'build       Build PLATFORM=host BACKEND=native VIEW=mono by default' \
	  'terminal    Build the terminal backend' \
	  'macos       Build the native macOS backend' \
	  'stereo-macos Build the parallel stereo backend' \
	  'anal        Build the red/cyan anaglyph backend' \
	  'audio-demo  Generate the audio listening pattern' \
	  'clean       Remove build artifacts'

init:
	@command -v "$(GCC)" >/dev/null || { echo "Missing C compiler $(GCC)" >&2; exit 1; }
	@command -v python3 >/dev/null || { echo "Missing python3 for generated docs" >&2; exit 1; }
	@if [ "$$(uname -s)" = Darwin ]; then command -v "$(OBJC)" >/dev/null; fi

init-gh:
	@if ! $(GH) repo view "$(GITHUB_REPO)" --json nameWithOwner >/dev/null 2>&1; then \
	  $(GH) repo create "$(GITHUB_REPO)" --private || exit 1; \
	fi
	@$(GH) repo view "$(GITHUB_REPO)" --json visibility,viewerPermission,url \
	  --jq 'if .visibility == "PRIVATE" and (.viewerPermission == "ADMIN" or .viewerPermission == "MAINTAIN" or .viewerPermission == "WRITE") then .url else error("Expected a private repository with write access") end'

check-style:
	$(CLANG_FORMAT) --style=file --dry-run --Werror $(STYLE_FILES)

reformat:
	$(CLANG_FORMAT) --style=file -i $(STYLE_FILES)

check-lint:
	$(CLANG_TIDY) $(LINT_FILES) --checks='-*,clang-analyzer-*' --warnings-as-errors='*' -- -std=gnu99 -I.

check: check-binary
	+$(MAKE) check-style check-lint preflight

check-binary:
	+python3 tests/check_binaries.py "$(BINARY_BASE)" "$(MAKE)"

preflight: init test terminal
ifeq ($(shell uname -s),Darwin)
preflight: macos stereo-macos anal
endif

release:
	@test -n "$(TAG)" || { echo 'Usage: make release TAG=vX.Y.Z' >&2; exit 1; }
	@git check-ref-format "refs/tags/$(TAG)"
	@test -z "$$(git status --porcelain)" || { echo 'Release requires a clean tree' >&2; exit 1; }
	$(MAKE) preflight
	git tag -a "$(TAG)" -m "CBZone $(TAG)"
	git push "$(REMOTE)" "refs/tags/$(TAG)"

pub-docs: docs-check
	$(GH) workflow run docs.yml --repo "$(GITHUB_REPO)"

H = c_colors.h c_config.h c_defs.h c_extern.h c_includ.h c_struct.h c_os.h generic.h patchlev.h unix2nt.h
O = c_draw.o c_encounter.o c_explode.o c_gpr.o c_graphics.o c_main.o c_move.o c_parseopts.o c_scores.o c_os_posix.o

CORE_SRC = c_audio.c c_audio_engine.c c_draw.c c_encounter.c c_explode.c c_graphics.c c_main.c c_move.c c_parseopts.c c_scores.c c_os_posix.c
FRAMEBUFFER_SRC = $(CORE_SRC) c_framebuffer.c c_gpr_framebuffer.c
TERMINAL_SRC = $(FRAMEBUFFER_SRC) c_backend_terminal.c
TEST_SRC = $(filter-out c_os_posix.c,$(CORE_SRC)) c_framebuffer.c c_gpr_framebuffer.c c_backend_test.c c_os_test.c
STEREO_TEST_BUILD = build-stereo-test
HOST_PLATFORM := $(if $(filter Darwin,$(shell uname -s)),macos,$(if $(filter Linux,$(shell uname -s)),linux,windows))
PLATFORM ?= $(HOST_PLATFORM)
BACKEND ?= native
VIEW ?= mono
GCC ?= $(if $(filter macos,$(HOST_PLATFORM)),gcc-15,gcc)
OBJC ?= clang
# The original geometry tables intentionally use flat aggregate initializers,
# and the XBM files intentionally store 0x80..0xff in plain char arrays.
WARNINGS = -Wall -Wextra -Wpedantic -Wno-missing-braces -Wno-overflow

cbzone: $O $H
	$(CC) -o $@ $O -lXt -lXext -lX11 -lm

.PHONY: terminal macos stereo-macos anal test render-smoke stereo-render-smoke audio-smoke audio-demo help-smoke docs docs-check clean

docs:
	./docs/generate_docs.py

docs-check:
	./docs/generate_docs.py --check

terminal: cbzone-terminal

cbzone-render-test: $(filter-out c_os_posix.c,$(TEST_SRC)) $(H) c_platform.h
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -o $@ $(filter-out c_os_posix.c,$(TEST_SRC)) -lm

render-smoke: cbzone-render-test
	./tests/render_smoke.sh

$(STEREO_TEST_BUILD):
	mkdir -p $@

$(STEREO_TEST_BUILD)/cbzone-stereo-render-test: $(TEST_SRC) $(H) c_platform.h c_framebuffer.h c_backend.h | $(STEREO_TEST_BUILD)
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -o $@ $(TEST_SRC) -lm

stereo-render-smoke: $(STEREO_TEST_BUILD)/cbzone-stereo-render-test
	./tests/render_smoke.sh ./$< tests/stereo_render_smoke.expected "stereo render smoke test"

audio-smoke: c_audio_engine.c c_audio_engine.h c_audio.h tests/audio_engine_test.c
	$(GCC) -std=gnu99 $(WARNINGS) -I. -o /tmp/cbzone-audio-test c_audio_engine.c tests/audio_engine_test.c -lm
	/tmp/cbzone-audio-test

audio-demo: c_audio_engine.c c_audio_engine.h c_audio.h tests/audio_test_pattern.c
	$(GCC) -std=gnu99 $(WARNINGS) -I. -o /tmp/cbzone-audio-demo c_audio_engine.c tests/audio_test_pattern.c -lm
	/tmp/cbzone-audio-demo cbzone-audio-test-pattern.wav

help-smoke: cbzone-terminal
	./tests/help_smoke.sh ./cbzone-terminal

test: render-smoke stereo-render-smoke audio-smoke help-smoke docs-check

# Each supported configuration owns its objects and compiler-generated deps.
define build_variant
$(1)/%.o: %.c Makefile
	@mkdir -p $$(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(2) -MMD -MP -c $$< -o $$@

$(1)/%.o: %.m Makefile
	@mkdir -p $$(@D)
	$(OBJC) -fobjc-arc -Wall -Wextra $(2) -MMD -MP -c $$< -o $$@

$(1)/cbzone: $(addprefix $(1)/,$(addsuffix .o,$(basename $(3))))
	$(4) -o $$@ $$^ $(5) -lm

-include $(addprefix $(1)/,$(addsuffix .d,$(basename $(3))))
endef

FB_FLAGS = -DCBZONE_FRAMEBUFFER
MAC_FLAGS = $(FB_FLAGS) -DCBZONE_MACOS
MAC_SRC = $(FRAMEBUFFER_SRC) c_backend_macos.m
MAC_LIBS = -framework Cocoa -framework AVFoundation

$(eval $(call build_variant,_build/macos/native/mono,$(MAC_FLAGS),$(MAC_SRC),$(OBJC),$(MAC_LIBS)))
$(eval $(call build_variant,_build/macos/native/stereo,$(MAC_FLAGS) -DCBZONE_STEREO,$(MAC_SRC),$(OBJC),$(MAC_LIBS)))
$(eval $(call build_variant,_build/macos/native/anaglyph,$(MAC_FLAGS) -DCBZONE_STEREO -DCBZONE_ANAGLYPH,$(MAC_SRC),$(OBJC),$(MAC_LIBS)))
$(eval $(call build_variant,_build/macos/terminal/mono,$(FB_FLAGS) -DCBZONE_TERMINAL,$(TERMINAL_SRC),$(GCC)))
$(eval $(call build_variant,_build/linux/terminal/mono,$(FB_FLAGS) -DCBZONE_TERMINAL,$(TERMINAL_SRC),$(GCC)))

SUPPORTED_BUILDS = macos/native/mono macos/native/stereo macos/native/anaglyph macos/terminal/mono linux/terminal/mono
BUILD_CONFIG := $(PLATFORM)/$(BACKEND)/$(VIEW)

.PHONY: build
ifeq ($(filter $(SUPPORTED_BUILDS),$(BUILD_CONFIG)),)
build:
	@echo "Unsupported build: $(BUILD_CONFIG). Supported: $(SUPPORTED_BUILDS)" >&2
	@exit 1
else
build: _build/$(BUILD_CONFIG)/cbzone
	@printf '%s\n' "$<"
endif

macos: cbzone-macos
stereo-macos: cbzone-stereo-macos
anal: cbzone-anal

cbzone-macos: _build/macos/native/mono/cbzone
cbzone-stereo-macos: _build/macos/native/stereo/cbzone
cbzone-anal: _build/macos/native/anaglyph/cbzone
cbzone-terminal: _build/$(HOST_PLATFORM)/terminal/mono/cbzone

cbzone-macos cbzone-stereo-macos cbzone-anal cbzone-terminal:
	cp $< $@

clean:
	rm -f cbzone cbzone-terminal cbzone-macos cbzone-stereo-macos cbzone-anal cbzone-render-test *.o
	rm -rf _build build-macos build-stereo-macos build-anal-macos $(STEREO_TEST_BUILD)
