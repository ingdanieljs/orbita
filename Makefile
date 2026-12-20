# `make` compila el juego, `make debug` compila con sanitizers en build/debug,
# `make compdb` genera compile_commands.json para clangd y `make screenshots`
# regenera las imágenes del README en docs/ (necesita ffmpeg).
BUILD ?= build
OUT ?= .
OPT ?= -O2
SANITIZE ?=

CFLAGS += -std=c11 $(OPT) -Wall -Wextra $(SANITIZE)
CPPFLAGS += -Iinclude -MMD -MP
SDL_CFLAGS := $(shell pkg-config --cflags sdl3 cairo)
SDL_LIBS := $(shell pkg-config --libs sdl3 cairo) -lm

CORE_SOURCES := $(wildcard src/entities/*.c src/factories/*.c src/strategies/*.c src/systems/*.c)
APP_SOURCES := $(wildcard src/engine/*.c src/scenes/*.c src/graphics/*.c)
CORE := $(CORE_SOURCES:%.c=$(BUILD)/%.o)
APP := $(APP_SOURCES:%.c=$(BUILD)/%.o)
MAIN := $(BUILD)/src/main.o
TEST_GAME := $(BUILD)/tests/test_game.o
TEST_INTEGRATION := $(BUILD)/tests/test_integration.o
SCREENSHOTS := $(BUILD)/tools/screenshots.o
OBJECTS := $(CORE) $(APP) $(MAIN) $(TEST_GAME) $(TEST_INTEGRATION) $(SCREENSHOTS)
PROGRAMS := $(OUT)/orbita $(OUT)/test_game $(OUT)/test_integration

# Las fugas internas de fontconfig no son del juego.
TEST_ENV := SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy \
	XDG_DATA_HOME=$(CURDIR)/build/test-data \
	LSAN_OPTIONS=suppressions=$(CURDIR)/tests/lsan.supp,print_suppressions=0
DEBUG_VARS := BUILD=build/debug OUT=build/debug OPT="-g -O0" \
	SANITIZE="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"

all: $(OUT)/orbita luna.mid

$(APP) $(MAIN) $(TEST_INTEGRATION) $(SCREENSHOTS): CPPFLAGS += $(SDL_CFLAGS)
$(SCREENSHOTS): CPPFLAGS += -Isrc/graphics

$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OUT)/orbita: $(MAIN) $(APP) $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(SDL_LIBS)
$(OUT)/test_game: $(TEST_GAME) $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ -lm
$(OUT)/test_integration: $(TEST_INTEGRATION) $(APP) $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(SDL_LIBS)

$(BUILD)/screenshots: $(SCREENSHOTS) $(APP) $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(SDL_LIBS)

luna.mid: $(OUT)/orbita
	$(OUT)/orbita --midi

test: $(OUT)/test_game $(OUT)/test_integration
	$(OUT)/test_game
	$(TEST_ENV) $(OUT)/test_integration

debug:
	$(MAKE) $(DEBUG_VARS) build/debug/orbita build/debug/test_game build/debug/test_integration
test-debug:
	$(MAKE) $(DEBUG_VARS) test

screenshots: $(BUILD)/screenshots
	rm -rf $(BUILD)/frames && mkdir -p $(BUILD)/frames docs
	$(BUILD)/screenshots docs $(BUILD)/frames
	ffmpeg -loglevel error -y -framerate 20 -i $(BUILD)/frames/%04d.png \
		-vf "scale=440:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=128:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle" \
		-loop 0 docs/demo.gif

compdb:
	bear -- $(MAKE) -B $(PROGRAMS) $(BUILD)/screenshots

clean:
	rm -rf build orbita test_game test_integration luna.mid prueba.png

-include $(OBJECTS:.o=.d)
.PHONY: all test debug test-debug screenshots compdb clean
