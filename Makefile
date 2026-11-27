CC = cc
CFLAGS = -std=c99
LDFLAGS = -lm
OBJECTS = main.o

main: $(OBJECTS)
	$(CC) $(OBJECTS) -o main $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJECTS) main