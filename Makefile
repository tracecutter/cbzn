.DEFAULT_GOAL := help

PROJECT_NAME := cbzn
GITHUB_OWNER ?= tracecutter
GITHUB_REPO := $(GITHUB_OWNER)/$(PROJECT_NAME)

LLVM_BIN := $(shell if command -v brew >/dev/null 2>&1; then brew --prefix llvm 2>/dev/null | sed 's|$$|/bin|'; fi)
UNCRUSTIFY ?= uncrustify
CLANG_TIDY ?= $(or $(wildcard $(LLVM_BIN)/clang-tidy),clang-tidy)
GH ?= gh
CFIG ?= cfig
DOCS_TOOLS := $(notdir $(patsubst %/Makefile,%,$(wildcard docs/*/Makefile)))
REMOTE ?= origin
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
	  'docs        Compile csym docs and render the Sphinx User Guide' \
	  'docs-sync   Copy the generated README to the repository root' \
	  'docs-csym   Compile the README and manpage' \
	  'docs-sphinx Compile the guide source and render HTML' \
	  'check-style Verify C and Objective-C formatting with Uncrustify' \
	  'check       Compare binaries first, then run preflight' \
	  'check-binary Compare clean builds against BINARY_BASE (default HEAD)' \
	  'check-lint  Run Clang static analysis on selected C sources' \
	  'reformat    Apply .uncrustify.cfg in place' \
	  'preflight   Validate metadata, check style and lint, test and package' \
	  'dist        Package host binaries with the inherited license notice' \
	  'release     Preflight, push main and its version tag, and publish the bundle' \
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
	+$(MAKE) preflight

check-binary:
	+python3 tests/check_binaries.py "$(BINARY_BASE)" "$(MAKE)"

preflight: init check-style check-lint test dist

release:
	@test "$$(git branch --show-current)" = main || { echo 'Release from main' >&2; exit 1; }
	@test -z "$$(git status --porcelain)" || { echo 'Release requires a clean tree' >&2; exit 1; }
	@git cat-file -e HEAD:LICENSE
	@command -v "$(GH)" >/dev/null || { echo 'Release requires gh' >&2; exit 1; }
	@url=$$(git remote get-url --push "$(REMOTE)") && case "$$url" in \
	  git@github.com:$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO)) ;; \
	  *) echo "Release remote must point to $(GITHUB_REPO)" >&2; exit 1 ;; \
	esac
	@if git show-ref --verify --quiet "refs/tags/$(TAG)"; then \
	  test "$$(git rev-parse "$(TAG)^{}")" = "$$(git rev-parse HEAD)" || \
	    { echo "$(TAG) already points to another commit. Bump project.version." >&2; exit 1; }; \
	fi
	$(MAKE) preflight
	@test -z "$$(git status --porcelain)" || { echo 'Preflight changed the working tree' >&2; exit 1; }
	@git show-ref --verify --quiet "refs/tags/$(TAG)" || git tag -a "$(TAG)" -m "CBZone $(TAG)"
	git push --atomic "$(REMOTE)" refs/heads/main "refs/tags/$(TAG)"
	$(GH) release create "$(TAG)" "$(DIST_ARCHIVE)" --repo "$(GITHUB_REPO)" --verify-tag --generate-notes

pub-docs: docs-check
	$(GH) workflow run docs.yml --repo "$(GITHUB_REPO)"

H = $(shell find include -type f) $(wildcard src/render/bitmaps/*.bit)

CORE_SRC = src/audio/audio.c src/audio/engine.c src/render/draw.c src/game/encounter.c src/game/explode.c src/render/graphics.c src/app/main.c src/game/move.c src/app/options.c src/game/scores.c src/port/posix/services.c
FRAMEBUFFER_SRC = $(CORE_SRC) src/render/framebuffer.c src/render/gpr_framebuffer.c
TERMINAL_SRC = $(FRAMEBUFFER_SRC) src/port/terminal/terminal.c
TEST_SRC = $(filter-out src/port/posix/services.c,$(CORE_SRC)) src/render/framebuffer.c src/render/gpr_framebuffer.c tests/support/backend.c tests/support/services.c
TEST_BUILD := _build/tests
RENDER_TEST := $(TEST_BUILD)/cbzn-render-test
STEREO_TEST := $(TEST_BUILD)/cbzn-stereo-render-test
AUDIO_TEST := $(TEST_BUILD)/cbzn-audio-test
AUDIO_DEMO := _build/tools/cbzn-audio-demo
AUDIO_WAV := _build/cbzn-audio-test-pattern.wav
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

.PHONY: docs-sync docs-legacy docs-clean $(addprefix docs-,$(DOCS_TOOLS))
.PHONY: docs-csym-readme docs-csym-manpage docs-csym-sphinx

docs: $(addprefix docs-,$(DOCS_TOOLS))

$(addprefix docs-,$(DOCS_TOOLS)):
	+$(MAKE) -C docs/$(patsubst docs-%,%,$@)

docs-sphinx: docs-csym-sphinx

docs-csym-readme docs-csym-manpage docs-csym-sphinx:
	+$(MAKE) -C docs/psym $(patsubst docs-csym-%,%,$@)

docs-sync: docs-csym-readme
	+$(MAKE) -C docs/psym sync

docs-clean:
	+@set -e; for tool in $(DOCS_TOOLS); do $(MAKE) -C "docs/$$tool" clean; done

docs-check:
	./docs/legacy/generate_docs.py --check

docs-legacy:
	./docs/legacy/generate_docs.py

terminal: bin/cbzn-terminal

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

help-smoke: _build/$(HOST_PLATFORM)/terminal/mono/cbzn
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

$(1)/cbzn: $(patsubst src/%,$(1)/obj/%.o,$(basename $(3)))
	$(4) -o $$@ $$^ $(5) -lm

-include $(patsubst src/%,$(1)/obj/%.d,$(basename $(3)))
endef

FB_FLAGS = -DCBZONE_FRAMEBUFFER
MAC_FLAGS = $(FB_FLAGS) -DCBZONE_MACOS
MAC_SRC = $(FRAMEBUFFER_SRC) src/port/macos/cocoa.m
MAC_LIBS = -framework Cocoa -framework AVFoundation

# These targets do not resolve a build or release configuration.
ifneq ($(filter-out help clean docs docs-% pub-docs init-gh check-style check-lint reformat init-style,$(or $(MAKECMDGOALS),help)),)
ifeq ($(shell command -v "$(CFIG)" 2>/dev/null),)
$(error cfig not found; install the npkg cfig command or set CFIG=/path/to/cfig)
endif

override VERSION := $(shell "$(CFIG)" get project.version)
ifeq ($(strip $(VERSION)),)
$(error Could not resolve project version from cproject.toml)
endif
override TAG := v$(VERSION)

TARGET_ENTRIES := $(shell "$(CFIG)" targets)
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
HOST_BUILDS := $(filter $(HOST_PLATFORM)/%,$(SUPPORTED_BUILDS))
DEFAULT_HOST_BUILD := $(firstword $(HOST_BUILDS))
variant_name = $(if $(findstring /terminal/,$(1)),terminal,$(notdir $(1)))

# Local launch names expose only host builds. The first declared host
# target controls the default, irrespective of which variants build later.
define host_link
.PHONY: bin/cbzn-$(call variant_name,$(1))
bin/cbzn-$(call variant_name,$(1)): _build/$(1)/cbzn
	@mkdir -p bin
	@test ! -e "$$@" || test -L "$$@"
	@ln -sfn "../$$<" "$$@"
	@if [ "$(1)" = "$(DEFAULT_HOST_BUILD)" ]; then \
		{ test ! -e bin/cbzn || test -L bin/cbzn; } && ln -sfn "$$(notdir $$@)" bin/cbzn; \
	fi
endef
$(foreach config,$(HOST_BUILDS),$(eval $(call host_link,$(config))))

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
host-build: $(if $(filter $(BUILD_CONFIG),$(HOST_BUILDS)),bin/cbzn-$(call variant_name,$(BUILD_CONFIG)),_build/$(BUILD_CONFIG)/cbzn)
	@printf '%s\n' "_build/$(BUILD_CONFIG)/cbzn"
endif

macos: $(if $(filter macos,$(HOST_PLATFORM)),bin/cbzn-mono,_build/macos/native/mono/cbzn)
stereo-macos: $(if $(filter macos,$(HOST_PLATFORM)),bin/cbzn-stereo,_build/macos/native/stereo/cbzn)
anal: $(if $(filter macos,$(HOST_PLATFORM)),bin/cbzn-anaglyph,_build/macos/native/anaglyph/cbzn)

DIST_ARCHIVE = _build/dist/$(PROJECT_NAME)-$(VERSION)-$(HOST_PLATFORM)-$(shell uname -m).tar.gz
DIST_BINARIES := $(addsuffix /cbzn,$(patsubst $(HOST_PLATFORM)/%,%,$(filter $(HOST_PLATFORM)/%,$(SUPPORTED_BUILDS))))

dist: LICENSE $(addprefix _build/$(HOST_PLATFORM)/,$(DIST_BINARIES))
	@test -n "$(DIST_BINARIES)" || { echo 'No binary distributions for this host' >&2; exit 1; }
	@mkdir -p _build/dist
	tar -czf "$(DIST_ARCHIVE)" LICENSE -C "_build/$(HOST_PLATFORM)" $(DIST_BINARIES)

endif

clean: docs-clean
	rm -f cbzn cbzn-terminal cbzn-macos cbzn-stereo-macos cbzn-anal cbzn-render-test *.o
	@for link in bin/cbzn bin/cbzn-mono bin/cbzn-stereo bin/cbzn-anaglyph bin/cbzn-terminal; do \
		if [ -L "$$link" ]; then unlink "$$link" || exit; fi; \
	done
	rm -rf _build docs/_build build-macos build-stereo-macos build-anal-macos build-stereo-test
