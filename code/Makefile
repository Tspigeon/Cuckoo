CC = gcc
CFLAGS ?= -g
LDLIBS += -lm

SIM_OBJS = ssd.o flash.o pagemap.o hash.o initialize.o
MODEL_OBJS = cache_fit.o adjust_c.o cache_model.o

.PHONY: all clean rebuild test

all: ssd cache_model

ssd: $(SIM_OBJS) $(MODEL_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

cache_model: model_cli.o $(MODEL_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(SIM_OBJS): initialize.h hash.h pagemap.h flash.h ssd.h
flash.o adjust_c.o cache_model.o model_cli.o: cache_model.h
cache_model.o cache_fit.o: cache_fit.h

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: test_cache_model
	./test_cache_model

test_cache_model: tests/test_cache_model.c cache_model.h cache_fit.h $(MODEL_OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -I. -o $@ $< $(MODEL_OBJS) $(LDLIBS)

clean:
	rm -f ssd cache_model test_cache_model *.o *~

rebuild: clean
	$(MAKE) all
