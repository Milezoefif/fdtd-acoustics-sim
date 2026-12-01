SRC_DIR  := src
LIB_DIR  := thirdparty

CC       := clang
CFLAGS   := -Wall -Wextra -Wno-unused-function -std=c99 -O3 -Xclang -fopenmp -I$(LIB_DIR)
LDLIBS   := -L/opt/homebrew/opt/libomp/lib -lm -lomp

TARGET   := sim
SRCS     := $(SRC_DIR)/sim.c
OBJS	 := sim.o

.PHONY: all clean run
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDLIBS) 

run: all
	mkdir images
	./$(TARGET)

clean:
	rm -rf $(TARGET) *.o images

%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@