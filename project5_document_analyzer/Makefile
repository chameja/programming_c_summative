CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -pthread
TARGET  = document_analyzer

$(TARGET): document_analyzer.c
	$(CC) $(CFLAGS) -o $@ $<

run: $(TARGET)
	./$(TARGET) "IoT" samples/document1.txt samples/document2.txt samples/document3.txt

clean:
	rm -f $(TARGET) samples/*_report.txt

.PHONY: run clean
