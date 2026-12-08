CC = gcc
CFLAGS = -Wall -Wextra
TARGET = download

SOURCES = src/main.c src/parser.c src/resolver.c src/connection.c src/ftp.c

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET)

.PHONY: all clean