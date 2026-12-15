CC = gcc
CFLAGS = -Wall -g
PROG = tinyFSDemo
OBJS = tinyFSDemo.o libTinyFS.o libDisk.o

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) -o $(PROG) $(OBJS)

tinyFSDemo.o: tinyFSDemo.c libTinyFS.h tinyFS.h tinyFS_errno.h
	$(CC) $(CFLAGS) -c -o $@ $<

libTinyFS.o: libTinyFS.c libTinyFS.h tinyFS.h libDisk.h libDisk.o tinyFS_errno.h
	$(CC) $(CFLAGS) -c -o $@ $<

libDisk.o: libDisk.c libDisk.h tinyFS.h tinyFS_errno.h
	$(CC) $(CFLAGS) -c -o $@ $<

diskTest: diskTest.o libDisk.o
	$(CC) $(CFLAGS) -o $@ diskTest.o libDisk.o

diskTest.o: diskTest.c libDisk.h tinyFS.h
	$(CC) $(CFLAGS) -c -o $@ $<

tfsTest: tfsTest.o libTinyFS.o libDisk.o
	$(CC) $(CFLAGS) -o $@ tfsTest.o libTinyFS.o libDisk.o

tfsTest.o: tfsTest.c libTinyFS.h tinyFS.h 
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f *.o $(PROG) diskTest tfsTest

cleandisks:
	rm -f *.dsk tinyFSDisk

.PHONY: all clean