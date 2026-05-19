CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -D_GNU_SOURCE
TARGET  = txn_parser

SRCS = main.c parser.c storage.c display.c
OBJS = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

main.o:    main.c    parser.h storage.h display.h
parser.o:  parser.c  parser.h
storage.o: storage.c storage.h parser.h
display.o: display.c display.h parser.h

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET) transactions.csv

.PHONY: clean
