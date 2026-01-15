CC=gcc
CFLAGS=-Wall -O2
LFLAGS=-lgpiod
TARGET=tft_demo

SRCS=main.c tft.c
OBJS=$(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
		$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
		$(CC) $(CFLAGS) -c $< -o $@

clean:
		rm -f $(TARGET) *.o

