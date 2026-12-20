CC ?= gcc
CFLAGS ?= -Wall -Wextra -Werror -std=gnu11
LDFLAGS ?= -lrt -pthread

all: shm_producer shm_consumer

shm_producer: shm_producer.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

shm_consumer: shm_consumer.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

clean:
	rm -f shm_producer shm_consumer

.PHONY: all clean
