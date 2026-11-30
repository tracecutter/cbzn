.DEFAULT_GOAL := help

PROJECT_NAME := cbzn
GITHUB_OWNER ?= tracecutter
GITHUB_REPO := $(GITHUB_OWNER)/$(PROJECT_NAME)

LLVM_BIN := $(shell if command -v brew >/dev/null 2>&1; then brew --prefix llvm 2>/dev/null | sed 's|$$|/bin|'; fi)
UNCRUSTIFY ?= uncrustify
CLANG_TIDY ?= $(or $(wildcard $(LLVM_BIN)/clang-tidy),clang-tidy)
GH ?= gh
REMOTE ?= git@github.com:$(GITHUB_REPO).git
STYLE_FILES := $(sort $(filter %.c %.h %.m,$(shell find src include tests -type f)))
LINT_FILES ?= src/audio/audio.c src/audio/engine.c
INCLUDE_FLAGS = -Iinclude

BINARY_BASE ?= HEAD

.PHONY: help init init-gh check check-binary check-style check-lint reformat preflight dist release pub-docs

help:
	@printf '%s\n' \
	  'init        Check local build prerequisites' \
	  'init-gh     Create or verify the private GitHub repository' \
	  'test        Run render, audio, CLI and generated-doc checks' \
	  'docs        Regenerate README instructions, help and manpage' \
	  'check-style Verify C and Objective-C formatting with Uncrustify' \
	  'check       Compare binaries first, then run style, lint and preflight' \
	  'check-binary Compare clean builds against BINARY_BASE (default HEAD)' \
	  'check-lint  Run Clang static analysis on selected C sources' \
	  'reformat    Apply .uncrustify.cfg in place' \
	  'preflight   Run tests and build the supported local binaries' \
	  'dist        Package host binaries with the inherited license notice' \
	  'release     Preflight, tag and publish the manifest version with binaries' \
	  'pub-docs    Dispatch the GitHub Pages documentation workflow' \
	  'build       Build the host default or select TARGET=<manifest-target>' \
	  'terminal    Build the terminal backend' \
	  'macos       Build the native macOS backend' \
	  'stereo-macos Build the parallel stereo backend' \
	  'anal        Build the red/cyan anaglyph backend' \
	  'audio-demo  Generate the audio listening pattern' \
	  'clean       Remove build artifacts'

init: init-style
	@command -v "$(GCC)" >/dev/null || { echo "Missing C compiler $(GCC)" >&2; exit 1; }
	@command -v python3 >/dev/null || { echo "Missing python3 for generated docs" >&2; exit 1; }
	@if [ "$$(uname -s)" = Darwin ]; then command -v "$(OBJC)" >/dev/null; fi

init-gh:
	@if ! $(GH) repo view "$(GITHUB_REPO)" --json nameWithOwner >/dev/null 2>&1; then \
	  $(GH) repo create "$(GITHUB_REPO)" --private || exit 1; \
	fi
	@$(GH) repo view "$(GITHUB_REPO)" --json visibility,viewerPermission,url \
	  --jq 'if .visibility == "PRIVATE" and (.viewerPermission == "ADMIN" or .viewerPermission == "MAINTAIN" or .viewerPermission == "WRITE") then .url else error("Expected a private repository with write access") end'

.PHONY: init-style
init-style:
	@command -v "$(UNCRUSTIFY)" >/dev/null || { echo "Missing Uncrustify. Install uncrustify or set UNCRUSTIFY." >&2; exit 1; }

check-style: init-style
	"$(UNCRUSTIFY)" -q -c .uncrustify.cfg --check $(STYLE_FILES)

reformat: init-style
	"$(UNCRUSTIFY)" -q -c .uncrustify.cfg --replace --no-backup $(STYLE_FILES)

check-lint:
	$(CLANG_TIDY) $(LINT_FILES) --checks='-*,clang-analyzer-*' --warnings-as-errors='*' -- -std=gnu99 $(INCLUDE_FLAGS)

check: check-binary
	+$(MAKE) check-style check-lint preflight

check-binary:
	+python3 tests/check_binaries.py "$(BINARY_BASE)" "$(MAKE)"

preflight: init test terminal
ifeq ($(shell uname -s),Darwin)
preflight: macos stereo-macos anal
endif

release:
	@test -n "$(VERSION)" || { echo 'Could not resolve project version' >&2; exit 1; }
	@git check-ref-format "refs/tags/$(TAG)"
	@test -z "$$(git status --porcelain)" || { echo 'Release requires a clean tree' >&2; exit 1; }
	@git cat-file -e HEAD:LICENSE
	$(MAKE) preflight dist
	git tag -a "$(TAG)" -m "CBZone $(TAG)"
	git push "$(REMOTE)" "refs/tags/$(TAG)"
	$(GH) release create "$(TAG)" "$(DIST_ARCHIVE)" --repo "$(GITHUB_REPO)" --verify-tag --generate-notes

pub-docs: docs-check
	$(GH) workflow run docs.yml --repo "$(GITHUB_REPO)"

H = $(shell find include -type f) $(wildcard src/render/bitmaps/*.bit)

CORE_SRC = src/audio/audio.c src/audio/engine.c src/render/draw.c src/game/encounter.c src/game/explode.c src/render/graphics.c src/app/main.c src/game/move.c src/app/options.c src/game/scores.c src/port/posix/services.c
FRAMEBUFFER_SRC = $(CORE_SRC) src/render/framebuffer.c src/render/gpr_framebuffer.c
TERMINAL_SRC = $(FRAMEBUFFER_SRC) src/port/terminal/terminal.c
TEST_SRC = $(filter-out src/port/posix/services.c,$(CORE_SRC)) src/render/framebuffer.c src/render/gpr_framebuffer.c tests/support/backend.c tests/support/services.c
TEST_BUILD := _build/tests
RENDER_TEST := $(TEST_BUILD)/cbzone-render-test
STEREO_TEST := $(TEST_BUILD)/cbzone-stereo-render-test
AUDIO_TEST := $(TEST_BUILD)/cbzone-audio-test
AUDIO_DEMO := _build/tools/cbzone-audio-demo
AUDIO_WAV := _build/cbzone-audio-test-pattern.wav
HOST_PLATFORM := $(if $(filter Darwin,$(shell uname -s)),macos,$(if $(filter Linux,$(shell uname -s)),linux,windows))
PLATFORM ?= $(HOST_PLATFORM)
BACKEND ?= $(if $(filter linux,$(PLATFORM)),terminal,native)
VIEW ?= mono
GCC ?= $(if $(filter macos,$(HOST_PLATFORM)),gcc-15,gcc)
OBJC ?= clang
# The original geometry tables intentionally use flat aggregate initializers,
# and the XBM files intentionally store 0x80..0xff in plain char arrays.
WARNINGS = -Wall -Wextra -Wpedantic -Wno-missing-braces -Wno-overflow

.PHONY: terminal macos stereo-macos anal test render-smoke stereo-render-smoke audio-smoke audio-demo help-smoke docs docs-check clean

docs:
	./docs/generate_docs.py

docs-check:
	./docs/generate_docs.py --check

terminal: _build/$(HOST_PLATFORM)/terminal/mono/cbzone

$(RENDER_TEST): $(TEST_SRC) $(H) Makefile | check-style
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -DCBZONE_FRAMEBUFFER -o $@ $(TEST_SRC) -lm

render-smoke: $(RENDER_TEST)
	./tests/render_smoke.sh ./$<

$(STEREO_TEST): $(TEST_SRC) $(H) Makefile | check-style
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -o $@ $(TEST_SRC) -lm

stereo-render-smoke: $(STEREO_TEST)
	./tests/render_smoke.sh ./$< tests/stereo_render_smoke.expected "stereo render smoke test"

$(AUDIO_TEST): src/audio/engine.c include/private/audio/engine.h include/private/audio/audio.h include/cpkg.h tests/audio_engine_test.c Makefile | check-style
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -o $@ src/audio/engine.c tests/audio_engine_test.c -lm

audio-smoke: $(AUDIO_TEST)
	./$<

$(AUDIO_DEMO): src/audio/engine.c include/private/audio/engine.h include/private/audio/audio.h include/cpkg.h tests/audio_test_pattern.c Makefile | check-style
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -o $@ src/audio/engine.c tests/audio_test_pattern.c -lm

audio-demo: $(AUDIO_DEMO)
	./$< $(AUDIO_WAV)

help-smoke: _build/$(HOST_PLATFORM)/terminal/mono/cbzone
	./tests/help_smoke.sh ./$<

test: render-smoke stereo-render-smoke audio-smoke help-smoke docs-check

# Each supported configuration owns its objects and compiler-generated deps.
define build_variant
$(1)/obj/%.o: src/%.c Makefile | check-style
	@mkdir -p $$(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) $(2) -MMD -MP -c $$< -o $$@

$(1)/obj/%.o: src/%.m Makefile | check-style
	@mkdir -p $$(@D)
	$(OBJC) -fobjc-arc -Wall -Wextra $(INCLUDE_FLAGS) $(2) -MMD -MP -c $$< -o $$@

$(1)/cbzone: $(patsubst src/%,$(1)/obj/%.o,$(basename $(3)))
	$(4) -o $$@ $$^ $(5) -lm

-include $(patsubst src/%,$(1)/obj/%.d,$(basename $(3)))
endef

FB_FLAGS = -DCBZONE_FRAMEBUFFER
MAC_FLAGS = $(FB_FLAGS) -DCBZONE_MACOS
MAC_SRC = $(FRAMEBUFFER_SRC) src/port/macos/cocoa.m
MAC_LIBS = -framework Cocoa -framework AVFoundation

CFIG_PYTHON ?= $(shell for python in python3 python3.14 python3.13 python3.12 python3.11; do \
	$$python -c 'import tomllib' >/dev/null 2>&1 && { printf '%s' "$$python"; break; }; done)
ifeq ($(strip $(CFIG_PYTHON)),)
$(error cfig requires Python 3.11 or later; set CFIG_PYTHON)
endif

VERSION := $(shell $(CFIG_PYTHON) tools/cfig.py --version cproject.toml)
override TAG := v$(VERSION)

TARGET_ENTRIES := $(shell $(CFIG_PYTHON) tools/cfig.py cproject.toml)
ifeq ($(strip $(TARGET_ENTRIES)),)
$(error No build targets resolved from cproject.toml)
endif
target_config = $(word 2,$(subst =, ,$(1)))
TARGET_CONFIGS := $(foreach entry,$(TARGET_ENTRIES),$(call target_config,$(entry)))

TERMINAL_TARGETS := $(filter macos/terminal/mono linux/terminal/mono,$(TARGET_CONFIGS))
COCOA_VIEWS := mono stereo anaglyph
COCOA_CONFIGS := $(filter $(addprefix macos/cocoa/,$(COCOA_VIEWS)),$(TARGET_CONFIGS))
UNHANDLED_TARGETS := $(filter-out $(COCOA_CONFIGS) $(TERMINAL_TARGETS),$(TARGET_CONFIGS))
ifneq ($(strip $(UNHANDLED_TARGETS)),)
$(error No Make recipe for manifest configuration(s): $(UNHANDLED_TARGETS))
endif

VIEW_FLAGS_stereo = -DCBZONE_STEREO
VIEW_FLAGS_anaglyph = -DCBZONE_STEREO -DCBZONE_ANAGLYPH
SUPPORTED_BUILDS := $(subst /cocoa/,/native/,$(TARGET_CONFIGS))

$(foreach target,$(COCOA_CONFIGS),$(eval $(call build_variant,_build/$(subst /cocoa/,/native/,$(target)),$(MAC_FLAGS) $(VIEW_FLAGS_$(notdir $(target))),$(MAC_SRC),$(OBJC),$(MAC_LIBS))))
$(foreach target,$(TERMINAL_TARGETS),$(eval $(call build_variant,_build/$(target),$(FB_FLAGS) -DCBZONE_TERMINAL,$(TERMINAL_SRC),$(GCC))))

BUILD_CONFIG := $(PLATFORM)/$(BACKEND)/$(VIEW)
ifneq ($(strip $(TARGET)),)
TARGET_ENTRY := $(filter $(TARGET)=%,$(TARGET_ENTRIES))
ifeq ($(words $(TARGET_ENTRY)),1)
BUILD_CONFIG := $(subst /cocoa/,/native/,$(call target_config,$(TARGET_ENTRY)))
else
$(error Unknown TARGET=$(TARGET). Available: $(foreach entry,$(TARGET_ENTRIES),$(word 1,$(subst =, ,$(entry)))))
endif
endif

.PHONY: build
ifeq ($(RUN_ON_HOST),1)
ifeq ($(filter $(HOST_PLATFORM)/%,$(BUILD_CONFIG)),)
build:
	@echo "Can't run $(BUILD_CONFIG) on $(HOST_PLATFORM)" >&2
	@exit 1
else
build: host-build
endif
else
build: host-build
endif

.PHONY: host-build
ifeq ($(filter $(SUPPORTED_BUILDS),$(BUILD_CONFIG)),)
host-build:
	@echo "Unsupported build: $(BUILD_CONFIG). Supported: $(SUPPORTED_BUILDS)" >&2
	@exit 1
else
host-build: _build/$(BUILD_CONFIG)/cbzone
	@printf '%s\n' "$<"
endif

macos: _build/macos/native/mono/cbzone
stereo-macos: _build/macos/native/stereo/cbzone
anal: _build/macos/native/anaglyph/cbzone

DIST_ARCHIVE = _build/dist/cbzn-$(HOST_PLATFORM)-$(shell uname -m).tar.gz
DIST_BINARIES := $(addsuffix /cbzone,$(patsubst $(HOST_PLATFORM)/%,%,$(filter $(HOST_PLATFORM)/%,$(SUPPORTED_BUILDS))))

dist: LICENSE $(addprefix _build/$(HOST_PLATFORM)/,$(DIST_BINARIES))
	@test -n "$(DIST_BINARIES)" || { echo 'No binary distributions for this host' >&2; exit 1; }
	@mkdir -p _build/dist
	tar -czf "$(DIST_ARCHIVE)" LICENSE -C "_build/$(HOST_PLATFORM)" $(DIST_BINARIES)

clean:
	rm -f cbzone cbzone-terminal cbzone-macos cbzone-stereo-macos cbzone-anal cbzone-render-test *.o
	rm -rf _build docs/_build build-macos build-stereo-macos build-anal-macos build-stereo-test
