CC = gcc
CFLAGS = -Wall

SRCS = download.c parse_url.c getip.c parse_pasv.c
TARGET = download

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) $(URL)

clean:
	rm -f $(TARGET)

.PHONY: all run clean
