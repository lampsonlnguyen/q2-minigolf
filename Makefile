CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Werror
all: resource test-game course-dump test-course preview
resource: src/resource.c
	$(CC) $(CFLAGS) $< -o $@
test-game: src/game.c src/course.c tests/test_game.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@
test: all test-q2 q2-host test-camera test-menu test-audio test-session
	./test-game
	./test-course
	./test-q2
	./test-camera
	./test-menu
	./test-audio
	./test-session
clean:
	rm -f resource test-game course-dump test-course preview desktop-preview q2-host test-q2 q2-mini-golf original-preview obstacle-preview test-camera test-menu test-audio test-session
	rm -rf dist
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
Q2_CC ?= mipsel-linux-gnu-gcc
Q2_FLAGS ?= -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008
q2-mini-golf: src/q2_main.c src/q2_ui.c src/course.c src/game.c src/render.c src/original.c src/obstacles.c src/camera.c src/menu.c src/session.c src/audio.c
	$(Q2_CC) $(Q2_FLAGS) $(Q2_CFLAGS) $(CFLAGS) -Isrc $^ $(Q2_LDFLAGS) -lm $(AUDIO_LIBS) -o $@
test-q2: src/q2_ui.c src/game.c src/course.c tests/test_q2.c
	$(CC) $(CFLAGS) -Isrc $^ -lm -o $@

package: q2-mini-golf
	python3 tools/package.py q2-mini-golf dist/q2-mini-golf.zip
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
