SRC_DIR  := src
LIB_DIR  := thirdparty

CC       := clang
CFLAGS   := -Wall -Wextra -Wno-unused-function -std=c99 -O3 -I$(LIB_DIR)
LDLIBS   := -lm

TARGET   := sim
SRCS     := $(SRC_DIR)/sim.c
HDRS     := $(SRC_DIR)/sim.h $(LIB_DIR)/turbo.h
OBJS	 := sim.o

.PHONY: all clean run
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDLIBS) 

run: all
	mkdir images
	./$(TARGET)

clean:
	rm -rf $(TARGET) *.o images

%.o: $(SRCS)
	$(CC) $(CFLAGS) -c $< -o $@