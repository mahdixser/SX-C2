CC      = gcc
CFLAGS  = -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude -D_POSIX_C_SOURCE=200809L
LDFLAGS = -pthread

TARGET  = SXIoTBrute
SRCS    = src/main.c src/netutil.c src/telnet.c src/http.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean release strip

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

release: CFLAGS += -DNDEBUG -march=native
release: $(TARGET)

strip: $(TARGET)
	strip --strip-all $(TARGET)
	@echo "  [✓] Stripped → $(TARGET)"

clean:
	rm -f $(OBJS) $(TARGET)

static: LDFLAGS += -static
static: clean $(TARGET) strip
	@echo "  [✓] Static binary built"

size: $(TARGET)
	size $(TARGET)
