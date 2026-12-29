CC = gcc
CFLAGS ?= -g
LDLIBS += -lm

SIM_OBJS = ssd.o flash.o pagemap.o hash.o initialize.o

.PHONY: all clean rebuild

all: ssd

ssd: $(SIM_OBJS) | result
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

result:
	mkdir -p $@

$(SIM_OBJS): initialize.h hash.h pagemap.h flash.h ssd.h

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -f ssd *.o *~

rebuild: clean
	$(MAKE) all
