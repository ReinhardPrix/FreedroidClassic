## Process this file with automake to produce Makefile.in

AM_CFLAGS = -Wall -W $(WERROR_CFLAGS) -Wunused -Wmissing-prototypes -Wstrict-prototypes -Wshadow -Wpointer-arith -Wcast-qual -Wcast-align -Wwrite-strings -fno-common -Wnested-externs -Wno-format-zero-length -fno-strict-aliasing -Wno-unused-result -Wno-unknown-pragmas -Wno-misleading-indentation

bin_PROGRAMS = freedroid

EXTRA_PROGRAMS = freedroidDebug

if WIN32
win32_res = freedroid.rc
freedroid_LDADD = freedroid.coff
else
win32_res =
endif

freedroid_SOURCES = \
		BFont.c \
		BFont.h \
		bullet.c \
		config.h \
		defs.h \
		enemy.c \
		fd_memory.c \
		global.h \
		graphics.c \
		highscore.c \
		influ.c \
		init.c \
		input.c \
		level_editor.c \
		main.c \
		map.c \
		map.h \
		maped.h \
		menu.c \
		misc.c \
		proto.h \
		sdl_compat.c \
		sdl_compat.h \
		ship.c \
		sound.c \
		struct.h \
		system.h \
		takeover.c \
		takeover.h \
		text.c \
		text.h \
		touch_controls.c \
		touch_controls.h \
		vars.h \
		view.c \
		$(win32_res)

## clang santizer flags: turn on clang's memory-leak sanitizer, see https://clang.llvm.org/docs/AddressSanitizer.html
freedroidDebug_CFLAGS = $(AM_CFLAGS) -g3 -Og -fsanitize=address,undefined -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-common
freedroidDebug_SOURCES = $(freedroid_SOURCES)
freedroidDebug_LDFLAGS = $(DEBUG_SDL_LDFLAGS)
freedroidDebug_DEPENDENCIES = $(DEBUG_SDL_LIBRARY)

freedroid_CPPFLAGS = -DLOCAL_DATADIR=\"$(abs_top_srcdir)\"
freedroidDebug_CPPFLAGS = $(freedroid_CPPFLAGS)

WINDRES = i586-mingw32msvc-windres
freedroid.coff: freedroid.rc ../graphics/paraicon.ico
	$(WINDRES) -i freedroid.rc -o freedroid.coff -O COFF

.PHONY: strict

strict:
	$(MAKE) WERROR_CFLAGS=-Werror all
