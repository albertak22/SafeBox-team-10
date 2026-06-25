CC = gcc
CFLAGS = -Wall -Wextra -g
TARGET = safebox
SRCS = main.c init.c auth.c file_ops.c metadata.c util.c trash.c crypto.c
OBJS = $(SRCS:.c=.o)
LDLIBS = -lcrypto

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)

%.o: %.c safebox.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) $(TARGET)

reset:
	rm -rf vault
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
