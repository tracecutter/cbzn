H = c_colors.h c_config.h c_defs.h c_extern.h c_includ.h c_struct.h c_os.h generic.h patchlev.h unix2nt.h
O = c_draw.o c_encounter.o c_explode.o c_gpr.o c_graphics.o c_main.o c_move.o c_parseopts.o c_scores.o c_os_posix.o

CORE_SRC = c_audio.c c_audio_engine.c c_draw.c c_encounter.c c_explode.c c_graphics.c c_main.c c_move.c c_parseopts.c c_scores.c c_os_posix.c
FRAMEBUFFER_SRC = $(CORE_SRC) c_framebuffer.c c_gpr_framebuffer.c
TERMINAL_SRC = $(FRAMEBUFFER_SRC) c_backend_terminal.c
TEST_SRC = $(filter-out c_os_posix.c,$(CORE_SRC)) c_framebuffer.c c_gpr_framebuffer.c c_backend_test.c c_os_test.c
STEREO_TEST_BUILD = build-stereo-test
MAC_BUILD = build-macos
MAC_CORE_OBJ = $(FRAMEBUFFER_SRC:%.c=$(MAC_BUILD)/%.o)
STEREO_BUILD = build-stereo-macos
STEREO_CORE_OBJ = $(FRAMEBUFFER_SRC:%.c=$(STEREO_BUILD)/%.o)
ANAL_BUILD = build-anal-macos
ANAL_CORE_OBJ = $(FRAMEBUFFER_SRC:%.c=$(ANAL_BUILD)/%.o)
GCC ?= gcc-15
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

cbzone-terminal: $(TERMINAL_SRC) $(H) c_platform.h
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -DCBZONE_TERMINAL -o $@ $(TERMINAL_SRC) -lm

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

macos: cbzone-macos

$(MAC_BUILD):
	mkdir -p $@

$(MAC_BUILD)/%.o: %.c $(H) c_platform.h c_framebuffer.h c_hershey_simplex.h c_backend.h | $(MAC_BUILD)
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -DCBZONE_MACOS -c $< -o $@

$(MAC_BUILD)/c_backend_macos.o: c_backend_macos.m c_framebuffer.h c_backend.h | $(MAC_BUILD)
	$(OBJC) -fobjc-arc -Wall -Wextra -DCBZONE_FRAMEBUFFER -c $< -o $@

cbzone-macos: $(MAC_CORE_OBJ) $(MAC_BUILD)/c_backend_macos.o
	$(OBJC) -o $@ $^ -framework Cocoa -framework AVFoundation -lm

stereo-macos: cbzone-stereo-macos

$(STEREO_BUILD):
	mkdir -p $@

$(STEREO_BUILD)/%.o: %.c $(H) c_platform.h c_framebuffer.h c_hershey_simplex.h c_backend.h | $(STEREO_BUILD)
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -DCBZONE_MACOS -c $< -o $@

$(STEREO_BUILD)/c_backend_macos.o: c_backend_macos.m c_framebuffer.h c_backend.h | $(STEREO_BUILD)
	$(OBJC) -fobjc-arc -Wall -Wextra -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -c $< -o $@

cbzone-stereo-macos: $(STEREO_CORE_OBJ) $(STEREO_BUILD)/c_backend_macos.o
	$(OBJC) -o $@ $^ -framework Cocoa -framework AVFoundation -lm

anal: cbzone-anal

$(ANAL_BUILD):
	mkdir -p $@

$(ANAL_BUILD)/%.o: %.c $(H) c_platform.h c_framebuffer.h c_hershey_simplex.h c_backend.h | $(ANAL_BUILD)
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -DCBZONE_ANAGLYPH -DCBZONE_MACOS -c $< -o $@

$(ANAL_BUILD)/c_backend_macos.o: c_backend_macos.m c_framebuffer.h c_backend.h | $(ANAL_BUILD)
	$(OBJC) -fobjc-arc -Wall -Wextra -DCBZONE_FRAMEBUFFER -DCBZONE_STEREO -DCBZONE_ANAGLYPH -c $< -o $@

cbzone-anal: $(ANAL_CORE_OBJ) $(ANAL_BUILD)/c_backend_macos.o
	$(OBJC) -o $@ $^ -framework Cocoa -framework AVFoundation -lm

clean:
	rm -f cbzone cbzone-terminal cbzone-macos cbzone-stereo-macos cbzone-anal cbzone-render-test *.o
	rm -rf $(MAC_BUILD) $(STEREO_BUILD) $(ANAL_BUILD) $(STEREO_TEST_BUILD)
