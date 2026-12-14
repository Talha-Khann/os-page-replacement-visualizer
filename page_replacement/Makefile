CC     = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = pagevis

all: $(TARGET)

$(TARGET): pagevis.c
	$(CC) $(CFLAGS) -o $(TARGET) pagevis.c

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)
