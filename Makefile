CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Werror
all: resource test-game course-dump test-course preview
resource: src/resource.c
	$(CC) $(CFLAGS) $< -o $@
test-game: src/game.c src/course.c tests/test_game.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@
test: all test-q2 q2-host test-camera test-menu test-audio test-session test-animation test-curve
	./test-curve
	./test-game
	./test-course
	./test-q2
	./test-camera
	./test-menu
	./test-audio
	./test-session
	./test-animation
clean:
	rm -f resource test-game course-dump test-course preview desktop-preview q2-host test-q2 q2-mini-golf original-preview obstacle-preview test-camera test-menu test-audio test-session test-animation test-curve
	rm -rf dist build
.PHONY: all test clean

course-dump: src/course.c tools/course_dump.c src/course.h
	$(CC) $(CFLAGS) -Isrc src/course.c tools/course_dump.c -lm -o $@

test-course: src/course.c tests/test_course.c src/course.h
	$(CC) $(CFLAGS) -Isrc src/course.c tests/test_course.c -lm -o $@

preview: src/course.c src/game.c src/render.c src/q2_ui.c tools/preview.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@
desktop-preview: src/course.c src/game.c src/render.c src/q2_ui.c tools/preview.c
	$(CC) $(CFLAGS) -DDESKTOP -Isrc $^ -lm -lX11 -o $@

AUDIO_LIBS ?= -pthread -l:libasound.so.2
q2-host: src/q2_main.c src/q2_ui.c src/course.c src/game.c src/render.c src/original.c src/obstacles.c src/camera.c src/menu.c src/session.c src/audio.c
	$(CC) $(CFLAGS) -Isrc $^ -lm $(AUDIO_LIBS) -o $@
Q2_CC ?= clang
Q2_LD ?= ld.lld
SYSROOT ?= $(HOME)/.cache/q2/sysroot
Q2_FLAGS ?= --target=mipsel-linux-gnu --sysroot=$(SYSROOT) -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -G0 -fno-strict-aliasing -fno-stack-protector
Q2_LDFLAGS ?= -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack --hash-style=sysv --build-id=none --export-dynamic-symbol=_IO_stdin_used
Q2_SRC = src/q2_main.c src/q2_ui.c src/course.c src/game.c src/render.c src/original.c src/obstacles.c src/camera.c src/menu.c src/session.c src/audio.c src/crt-q2.c
Q2_OBJ = $(patsubst src/%.c,build/q2/%.o,$(Q2_SRC))
Q2_RUNTIME = libc.so.6 libpthread.so.0 libasound.so.2 libm.so.6 libgcc_s.so.1 ld-linux-mipsn8.so.1
.PHONY: check-sysroot
check-sysroot:
	@test -f "$(SYSROOT)/usr/include/stdio.h" || (echo "Missing Q2 headers; run sh tools/sysroot.sh" >&2; exit 1)
	@$(foreach lib,$(Q2_RUNTIME),test -f "$(SYSROOT)/lib/$(lib)" || { echo "Missing Q2 runtime $(lib)" >&2; exit 1; };)
build/q2/%.o: src/%.c $(wildcard src/*.h) Makefile | check-sysroot
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) $(Q2_CFLAGS) $(CFLAGS) -Isrc -c $< -o $@
q2-mini-golf: $(Q2_OBJ)
	$(Q2_LD) $(Q2_LDFLAGS) -o $@ $^ $(addprefix $(SYSROOT)/lib/,$(Q2_RUNTIME))
test-q2: src/q2_ui.c src/game.c src/course.c tests/test_q2.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

package: q2-mini-golf
	python3 tools/package.py q2-mini-golf dist/q2-mini-golf.zip
	python3 tools/check_package.py dist/q2-mini-golf.zip
.PHONY: package

original-preview: src/original.c src/course.c src/game.c src/q2_ui.c tools/original_preview.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

obstacle-preview: src/obstacles.c src/original.c src/course.c src/game.c src/q2_ui.c tools/obstacle_preview.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

test-camera: src/camera.c src/obstacles.c src/original.c src/course.c src/game.c src/q2_ui.c tests/test_camera.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

test-menu: src/menu.c src/session.c src/original.c src/course.c src/game.c src/q2_ui.c tests/test_menu.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

test-audio: src/audio.c tests/test_audio.c
	$(CC) $(CFLAGS) -Isrc $^ $(AUDIO_LIBS) -o $@

test-session: src/session.c tests/test_session.c
	$(CC) $(CFLAGS) -Isrc $^ -o $@

# Original resources are never required by public CI. Run this with a local IPG.
ASSETS ?= assets
.PHONY: test-original
test-original: test original-preview obstacle-preview
	./q2-host --self-test --assets "$(ASSETS)"
	./test-game "$(ASSETS)"
	./test-camera "$(ASSETS)"
	./test-animation "$(ASSETS)"
	./test-menu "$(ASSETS)"
	./test-audio "$(ASSETS)"
	./original-preview "$(ASSETS)"
	./obstacle-preview "$(ASSETS)"

test-animation: src/obstacles.c src/camera.c src/original.c src/course.c src/game.c src/q2_ui.c tests/test_animation.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

test-curve: tests/test_curve.c src/curve.h
	$(CC) $(CFLAGS) -Isrc tests/test_curve.c -lm -o $@
