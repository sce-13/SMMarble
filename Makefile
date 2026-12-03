TARGET = program.exe
SRCS = main.c smm_database.c smm_object.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -std=c11 -g -Wall -Wextra

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o: smm_common.h smm_database.h smm_object.h
smm_database.o: smm_common.h
smm_object.o: smm_common.h

clean:
	rm -f $(OBJS) $(TARGET)