CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
TARGET  = student_records
OBJS    = main.o student.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c student.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: clean
