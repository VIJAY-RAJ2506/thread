#! /bin/bash

CC = gcc
HEADER = -I ./thread_ctx/inc
SRC = ./thread_ctx/src
LIBS = -lpthread
OBJS = thpool.o

thpool.o: $(SRC)/thpool_api.c
	$(CC) -c $^ -o $@ $(HEADER)

test: $(OBJS) test.c
	$(CC) $^ -o $@ $(HEADER) $(LIBS)
clean: 
	rm -rf *.o $(SRC)/thpool.o test
