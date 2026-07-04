C = gcc
EXECUTABLE = HRMSystem.exe

CFLAGS = -O0 -std=c11 -Wall -Werror -Wextra -Wno-sign-compare -Wno-unused-parameter -Wno-unused-variable -Wshadow -fsanitize=address,undefined,leak 
CLIBS = -lm
LDFLAGS = -fsanitize=address,undefined,leak

SRCS = main.c \
       Bplus.c \
       HRM.c \
       Util.c
       
OBJS = $(SRCS:.c=.o)

all: $(EXECUTABLE)

$(EXECUTABLE): $(OBJS)
	$(C) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $(EXECUTABLE) $(CLIBS)
	@echo "Compilation completed successfully!"

%.o: %.c
	$(C) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(EXECUTABLE)
	@echo "Directory cleaned!"
    
run: $(EXECUTABLE)
	@echo "Running the program..."
	@ASAN_OPTIONS=detect_leaks=1 ./$(EXECUTABLE)
