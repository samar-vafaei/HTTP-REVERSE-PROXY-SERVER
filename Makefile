
CC = gcc

CFLAGS = -g -O0

TARGET = proxy-server

SOURCES = main.c \
          handle_epoll.c \
          handle_logs.c \
          handle_workers_pool.c \
          handle_shared_memory.c

LIBS = -pthread

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(LIBS)

run: $(TARGET)
	sudo ./$(TARGET) --inbound 0.0.0.0:80 --outbound upstream.com

clean:
	rm -f $(TARGET)
