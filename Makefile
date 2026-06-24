CC = gcc

CFLAGS = -Wall -Wextra -pthread -Iinclude
TARGET = simulacija

SRCS = src/main.c src/rate_limiter.c src/connection_pool.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET):$(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
