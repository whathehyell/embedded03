CC = gcc
CFLAGS = -Wall -g

TARGET = myls
OBJS = myls.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

myls.o: myls.c
	$(CC) $(CFLAGS) -c myls.c

clean:
	rm -f $(TARGET) $(OBJS)
