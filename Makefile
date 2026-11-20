CC ?= gcc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra $(shell sdl2-config --cflags)
LDFLAGS ?= $(shell sdl2-config --libs) -lm

SRCS = pestinha.c display.c render_sdl2.c gfx.c sensors.c events.c behavior.c neuro.c body.c world.c conditioning.c homeostasis.c memory.c ui.c fx.c
OBJS = $(SRCS:.c=.o)
TARGET = certinho

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo "Build concluida com sucesso: $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: all
	./$(TARGET)

.PHONY: all clean run
