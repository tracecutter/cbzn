H = c_colors.h c_config.h c_defs.h c_extern.h c_includ.h c_struct.h c_os.h generic.h patchlev.h unix2nt.h
O = c_draw.o c_encounter.o c_explode.o c_gpr.o c_graphics.o c_main.o c_move.o c_parseopts.o c_scores.o c_os_posix.o

CORE_SRC = c_draw.c c_encounter.c c_explode.c c_graphics.c c_main.c c_move.c c_parseopts.c c_scores.c c_os_posix.c
FRAMEBUFFER_SRC = $(CORE_SRC) c_framebuffer.c c_gpr_framebuffer.c
TERMINAL_SRC = $(FRAMEBUFFER_SRC) c_backend_terminal.c
MAC_BUILD = build-macos
MAC_CORE_OBJ = $(FRAMEBUFFER_SRC:%.c=$(MAC_BUILD)/%.o)
GCC ?= gcc-15
OBJC ?= clang
# The original geometry tables intentionally use flat aggregate initializers,
# and the XBM files intentionally store 0x80..0xff in plain char arrays.
WARNINGS = -Wall -Wextra -Wpedantic -Wno-missing-braces -Wno-overflow

cbzone: $O $H
	$(CC) -o $@ $O -lXt -lXext -lX11 -lm

.PHONY: terminal macos clean

terminal: cbzone-terminal

cbzone-terminal: $(TERMINAL_SRC) $(H) c_platform.h
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -o $@ $(TERMINAL_SRC) -lm

macos: cbzone-macos

$(MAC_BUILD):
	mkdir -p $@

$(MAC_BUILD)/%.o: %.c $(H) c_platform.h c_framebuffer.h c_hershey_simplex.h c_backend.h | $(MAC_BUILD)
	$(GCC) -std=gnu99 $(WARNINGS) -DCBZONE_FRAMEBUFFER -c $< -o $@

$(MAC_BUILD)/c_backend_macos.o: c_backend_macos.m c_framebuffer.h c_backend.h | $(MAC_BUILD)
	$(OBJC) -fobjc-arc -Wall -Wextra -DCBZONE_FRAMEBUFFER -c $< -o $@

cbzone-macos: $(MAC_CORE_OBJ) $(MAC_BUILD)/c_backend_macos.o
	$(OBJC) -o $@ $^ -framework Cocoa -lm

clean:
	rm -f cbzone cbzone-terminal cbzone-macos *.o
	rm -rf $(MAC_BUILD)
