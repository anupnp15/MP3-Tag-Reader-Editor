VPATH = source_code

SRCS = $(notdir $(wildcard source_code/*.c))
OBJ = $(SRCS:.c=.o)

mp3.exe: $(OBJ)
	gcc -o $@ $^

%.o: %.c
	gcc -c "$<" -o "$@"

.PHONY: clean

clean:
	rm -f *.o *.exe