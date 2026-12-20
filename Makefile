CFLAGS += -std=c11 -O2 -Wall -Wextra
CPPFLAGS += -Iinclude -MMD -MP
LDLIBS += $(shell pkg-config --libs sdl3 cairo) -lm

CORE_SOURCES := $(wildcard src/entities/*.c src/factories/*.c src/strategies/*.c src/systems/*.c)
APP_SOURCES := src/main.c tests/test_integration.c $(wildcard src/engine/*.c src/scenes/*.c src/graphics/*.c)
CORE := $(CORE_SOURCES:%.c=build/%.o)
APP := $(APP_SOURCES:%.c=build/%.o)
OBJECTS := $(CORE) $(APP) build/tests/test_game.o

all: orbita luna.mid
$(APP): CPPFLAGS += $(shell pkg-config --cflags sdl3 cairo)
build/src/main.o: CPPFLAGS += -Itests

build/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

orbita: $(APP) $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)
luna.mid: orbita
	./orbita --midi
test_game: build/tests/test_game.o $(CORE)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@
test: all test_game
	./test_game
	SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy ./orbita --test
clean:
	rm -f orbita test_game luna.mid prueba.png $(OBJECTS) $(OBJECTS:.o=.d)

-include $(OBJECTS:.o=.d)
.PHONY: all test clean
