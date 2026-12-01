# cbzn application recipes for the shared C project Makefile.
.PHONY: help-project clean-build test-project dist-project \
        render-smoke stereo-render-smoke audio-smoke audio-demo help-smoke \
        terminal macos stereo-macos anal check-sdl

LINT_FILES             ?= src/audio/audio.c src/audio/engine.c
H                      := $(shell find include -type f) $(wildcard src/render/bitmaps/*.bit)

CORE_SRC               := src/audio/audio.c src/audio/engine.c src/render/draw.c src/game/encounter.c src/game/explode.c src/render/graphics.c src/app/main.c src/game/move.c src/app/options.c src/game/scores.c src/port/posix/services.c
FRAMEBUFFER_SRC        := $(CORE_SRC) src/render/framebuffer.c src/render/gpr_framebuffer.c
TERMINAL_SRC           := $(FRAMEBUFFER_SRC) src/port/terminal/terminal.c
SDL_SRC                := $(FRAMEBUFFER_SRC) src/port/sdl/sdl.c
PKG_CONFIG             ?= pkg-config
SDL_CFLAGS              = $(shell $(PKG_CONFIG) --cflags sdl3 2>/dev/null)
SDL_LIBS                = $(shell $(PKG_CONFIG) --libs sdl3 2>/dev/null)
TEST_SRC               := $(filter-out src/port/posix/services.c,$(CORE_SRC)) src/render/framebuffer.c src/render/gpr_framebuffer.c tests/support/backend.c tests/support/services.c
TEST_BUILD             := _build/tests
RENDER_TEST            := $(TEST_BUILD)/$(PROJECT_NAME)-render-test
STEREO_TEST            := $(TEST_BUILD)/$(PROJECT_NAME)-stereo-render-test
AUDIO_TEST             := $(TEST_BUILD)/$(PROJECT_NAME)-audio-test
AUDIO_DEMO             := _build/tools/$(PROJECT_NAME)-audio-demo
AUDIO_WAV              := _build/$(PROJECT_NAME)-audio-test-pattern.wav
HOST_PLATFORM          := $(if $(filter Darwin,$(shell uname -s)),macos,$(if $(filter Linux,$(shell uname -s)),linux,windows))
# Linux build and play do not require the development toolchain.
BUILD_STYLE_CHECK      := $(if $(filter linux,$(HOST_PLATFORM)),,check-style)
PREFLIGHT_DEV_CHECKS   := $(if $(filter linux,$(HOST_PLATFORM)),,check-style check-lint)
PLATFORM               ?= $(HOST_PLATFORM)
BACKEND                ?= $(if $(filter linux,$(PLATFORM)),terminal,native)
VIEW                   ?= mono
GCC                    ?= $(if $(filter macos,$(HOST_PLATFORM)),gcc-15,gcc)
OBJC                   ?= clang
# The original geometry tables intentionally use flat aggregate initializers,
# and the XBM files intentionally store 0x80..0xff in plain char arrays.
WARNINGS               := -Wall -Wextra -Wpedantic -Wno-missing-braces -Wno-overflow

help-project:
	@echo 'build       Build the host default or select TARGET=<manifest-target>'
	@echo 'terminal    Build the terminal backend'
	@echo 'build TARGET=linux-sdl  Build the optional Ubuntu SDL mono window'
	@echo 'build TARGET=linux-sdl-stereo or linux-sdl-anaglyph  Select an SDL stereo view'
	@echo 'macos       Build the native macOS backend'
	@echo 'stereo-macos Build the parallel stereo backend'
	@echo 'anal        Build the red/cyan anaglyph backend'
	@echo 'audio-demo  Generate the audio listening pattern'

clean-build:
	rm -f $(PROJECT_NAME) $(PROJECT_NAME)-terminal $(PROJECT_NAME)-macos $(PROJECT_NAME)-stereo-macos $(PROJECT_NAME)-anal $(PROJECT_NAME)-render-test *.o
	@for link in bin/$(PROJECT_NAME) bin/$(PROJECT_NAME)-mono bin/$(PROJECT_NAME)-stereo bin/$(PROJECT_NAME)-anaglyph bin/$(PROJECT_NAME)-terminal bin/$(PROJECT_NAME)-sdl bin/$(PROJECT_NAME)-sdl-stereo bin/$(PROJECT_NAME)-sdl-anaglyph; do \
		if [ -L "$$link" ]; then unlink "$$link" || exit; fi; \
	done
	rm -rf _build docs/_build build-macos build-stereo-macos build-anal-macos build-stereo-test

$(RENDER_TEST): $(TEST_SRC) $(H) Makefile cbzn.mk | $(BUILD_STYLE_CHECK)
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -DCBZONE_FRAMEBUFFER -o $@ $(TEST_SRC) -lm

render-smoke: $(RENDER_TEST)
	./tests/render_smoke.sh ./$<

$(STEREO_TEST): $(TEST_SRC) $(H) Makefile cbzn.mk | $(BUILD_STYLE_CHECK)
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -o $@ $(TEST_SRC) -lm

stereo-render-smoke: $(STEREO_TEST)
	./tests/render_smoke.sh ./$< tests/stereo_render_smoke.expected "stereo render smoke test"

$(AUDIO_TEST): src/audio/engine.c include/private/audio/engine.h include/private/audio/audio.h include/cpkg.h tests/audio_engine_test.c Makefile cbzn.mk | $(BUILD_STYLE_CHECK)
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -o $@ src/audio/engine.c tests/audio_engine_test.c -lm

audio-smoke: $(AUDIO_TEST)
	./$<

$(AUDIO_DEMO): src/audio/engine.c include/private/audio/engine.h include/private/audio/audio.h include/cpkg.h tests/audio_test_pattern.c Makefile cbzn.mk | $(BUILD_STYLE_CHECK)
	@mkdir -p $(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) -o $@ src/audio/engine.c tests/audio_test_pattern.c -lm

audio-demo: $(AUDIO_DEMO)
	./$< $(AUDIO_WAV)

help-smoke: _build/$(HOST_PLATFORM)/terminal/mono/$(PROJECT_NAME)
	./tests/help_smoke.sh ./$<

test-project: render-smoke stereo-render-smoke audio-smoke help-smoke

terminal: bin/$(PROJECT_NAME)-terminal

# Each supported configuration owns its objects and compiler-generated deps.
define build_variant
$(1)/obj/%.o: src/%.c Makefile cbzn.mk | $$(BUILD_STYLE_CHECK)
	@mkdir -p $$(@D)
	$(GCC) -std=gnu99 $(WARNINGS) $(INCLUDE_FLAGS) $(2) -MMD -MP -c $$< -o $$@

$(1)/obj/%.o: src/%.m Makefile cbzn.mk | $$(BUILD_STYLE_CHECK)
	@mkdir -p $$(@D)
	$(OBJC) -fobjc-arc -Wall -Wextra $(INCLUDE_FLAGS) $(2) -MMD -MP -c $$< -o $$@

$(1)/$(PROJECT_NAME): $(patsubst src/%,$(1)/obj/%.o,$(basename $(3)))
	$(4) -o $$@ $$^ $(5) -lm

-include $(patsubst src/%,$(1)/obj/%.d,$(basename $(3)))
endef

FB_FLAGS               := -DCBZONE_FRAMEBUFFER
MAC_FLAGS              := $(FB_FLAGS) -DCBZONE_MACOS
MAC_SRC                := $(FRAMEBUFFER_SRC) src/port/macos/cocoa.m
MAC_LIBS               := -framework Cocoa -framework AVFoundation

# These targets do not resolve a build or release configuration.
ifneq ($(filter-out $(GIT_INIT_TARGETS) help help-project clean clean-build clean-docs docs docs-% manpath pub-docs init-gh check-style check-lint reformat init-style,$(or $(MAKECMDGOALS),refresh)),)
TARGET_ENTRIES         := $(shell $(MANIFEST_READ) targets)
ifeq ($(strip $(TARGET_ENTRIES)),)
$(error No build targets resolved from cproject.toml)
endif
target_config = $(word 2,$(subst =, ,$(1)))
TARGET_CONFIGS         := $(foreach entry,$(TARGET_ENTRIES),$(call target_config,$(entry)))

TERMINAL_TARGETS       := $(filter macos/terminal/mono linux/terminal/mono,$(TARGET_CONFIGS))
COCOA_VIEWS            := mono stereo anaglyph
COCOA_CONFIGS          := $(filter $(addprefix macos/cocoa/,$(COCOA_VIEWS)),$(TARGET_CONFIGS))
SDL_CONFIGS            := $(filter $(addprefix linux/sdl/,mono stereo anaglyph),$(TARGET_CONFIGS))
UNHANDLED_TARGETS      := $(filter-out $(COCOA_CONFIGS) $(TERMINAL_TARGETS) $(SDL_CONFIGS),$(TARGET_CONFIGS))
ifneq ($(strip $(UNHANDLED_TARGETS)),)
$(error No Make recipe for manifest configuration(s): $(UNHANDLED_TARGETS))
endif

VIEW_FLAGS_stereo = -DCBZONE_STEREO
VIEW_FLAGS_anaglyph = -DCBZONE_STEREO -DCBZONE_ANAGLYPH
SUPPORTED_BUILDS       := $(subst /cocoa/,/native/,$(TARGET_CONFIGS))
ifneq ($(HOST_PLATFORM),linux)
SUPPORTED_BUILDS       := $(filter-out $(SDL_CONFIGS),$(SUPPORTED_BUILDS))
endif
HOST_BUILDS            := $(filter $(HOST_PLATFORM)/%,$(SUPPORTED_BUILDS))
DEFAULT_HOST_BUILD     := $(firstword $(HOST_BUILDS))
variant_name = $(if $(findstring /terminal/,$(1)),terminal,$(if $(findstring /sdl/,$(1)),sdl$(if $(filter-out mono,$(notdir $(1))),-$(notdir $(1))),$(notdir $(1))))

# Local launch names expose only host builds. The first declared host
# target controls the default, irrespective of which variants build later.
define host_link
bin/$(PROJECT_NAME)-$(call variant_name,$(1)): _build/$(1)/$(PROJECT_NAME) FORCE
	@mkdir -p bin
	@test ! -e "$$@" || test -L "$$@"
	@ln -sfn "../$$<" "$$@"
	@if [ "$(1)" = "$(DEFAULT_HOST_BUILD)" ]; then \
		{ test ! -e bin/$(PROJECT_NAME) || test -L bin/$(PROJECT_NAME); } && ln -sfn "$$(notdir $$@)" bin/$(PROJECT_NAME); \
	fi
endef
$(foreach config,$(HOST_BUILDS),$(eval $(call host_link,$(config))))

$(foreach target,$(COCOA_CONFIGS),$(eval $(call build_variant,_build/$(subst /cocoa/,/native/,$(target)),$(MAC_FLAGS) $(VIEW_FLAGS_$(notdir $(target))),$(MAC_SRC),$(OBJC),$(MAC_LIBS))))
$(foreach target,$(TERMINAL_TARGETS),$(eval $(call build_variant,_build/$(target),$(FB_FLAGS) -DCBZONE_TERMINAL,$(TERMINAL_SRC),$(GCC))))

ifeq ($(HOST_PLATFORM),linux)
check-sdl:
	@$(PKG_CONFIG) --exists sdl3 || { echo 'Install libsdl3-dev and pkg-config to build linux-sdl.' >&2; exit 1; }

$(foreach target,$(SDL_CONFIGS),$(eval $(call build_variant,_build/$(target),$(FB_FLAGS) -DCBZONE_SDL $(VIEW_FLAGS_$(notdir $(target))) $$(SDL_CFLAGS),$(SDL_SRC),$(GCC),$$(SDL_LIBS))))
$(addprefix _build/,$(addsuffix /obj/port/sdl/sdl.o,$(SDL_CONFIGS))): | check-sdl
endif

BUILD_CONFIG           := $(PLATFORM)/$(BACKEND)/$(VIEW)
ifneq ($(strip $(TARGET)),)
TARGET_ENTRY           := $(filter $(TARGET)=%,$(TARGET_ENTRIES))
ifeq ($(words $(TARGET_ENTRY)),1)
BUILD_CONFIG           := $(subst /cocoa/,/native/,$(call target_config,$(TARGET_ENTRY)))
else
$(error Unknown TARGET=$(TARGET). Available: $(foreach entry,$(TARGET_ENTRIES),$(word 1,$(subst =, ,$(entry)))))
endif
endif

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

ifeq ($(filter $(SUPPORTED_BUILDS),$(BUILD_CONFIG)),)
host-build:
	@echo "Unsupported build: $(BUILD_CONFIG). Supported: $(SUPPORTED_BUILDS)" >&2
	@exit 1
else
host-build: $(if $(filter $(BUILD_CONFIG),$(HOST_BUILDS)),bin/$(PROJECT_NAME)-$(call variant_name,$(BUILD_CONFIG)),_build/$(BUILD_CONFIG)/$(PROJECT_NAME))
	@echo "_build/$(BUILD_CONFIG)/$(PROJECT_NAME)"
endif

macos: $(if $(filter macos,$(HOST_PLATFORM)),bin/$(PROJECT_NAME)-mono,_build/macos/native/mono/$(PROJECT_NAME))
stereo-macos: $(if $(filter macos,$(HOST_PLATFORM)),bin/$(PROJECT_NAME)-stereo,_build/macos/native/stereo/$(PROJECT_NAME))
anal: $(if $(filter macos,$(HOST_PLATFORM)),bin/$(PROJECT_NAME)-anaglyph,_build/macos/native/anaglyph/$(PROJECT_NAME))

DIST_ARCHIVE           := _build/dist/$(PROJECT_NAME)-$(VERSION)-$(HOST_PLATFORM)-$(shell uname -m).tar.gz
DIST_WITH_SDL          ?= 0
DIST_CONFIGS           := $(filter-out $(SDL_CONFIGS),$(HOST_BUILDS))
ifeq ($(HOST_PLATFORM)/$(DIST_WITH_SDL),linux/1)
DIST_CONFIGS           := $(HOST_BUILDS)
DIST_TAR_FLAGS         := --transform='s,^sdl/,native/,'
endif
DIST_BINARIES          := $(addsuffix /$(PROJECT_NAME),$(patsubst $(HOST_PLATFORM)/%,%,$(DIST_CONFIGS)))
DIST_MACOS_GUIDE       := $(if $(filter macos,$(HOST_PLATFORM)),docs/release/macos/GETTING-STARTED.md)

dist-project: LICENSE CHANGELOG.md $(DIST_MACOS_GUIDE) $(addprefix _build/$(HOST_PLATFORM)/,$(DIST_BINARIES))
	@test -n "$(DIST_BINARIES)" || { echo 'No binary distributions for this host' >&2; exit 1; }
	@echo "📦 Packaging $(PROJECT_NAME) $(VERSION)…"
	@mkdir -p _build/dist
	tar $(DIST_TAR_FLAGS) -czf "$(DIST_ARCHIVE)" LICENSE CHANGELOG.md \
		$(if $(DIST_MACOS_GUIDE),-C "$(CURDIR)/$(dir $(DIST_MACOS_GUIDE))" $(notdir $(DIST_MACOS_GUIDE))) \
		-C "$(CURDIR)/_build/$(HOST_PLATFORM)" $(DIST_BINARIES)
	@echo "✅ Bundle ready: $(DIST_ARCHIVE)"

endif
