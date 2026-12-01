CC = cc
CFLAGS = -std=c99
LDFLAGS = -lm
OBJECTS = sim.o

main: $(OBJECTS)
	$(CC) $(OBJECTS) -o sim $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJECTS) sim