#ifndef LIBDISK_H
#define LIBDISK_H

#include "tinyFS.h"

#define MAX_DISKS 16


int openDisk(char *filename, int nBytes);
int closeDisk(int disk);


int readBlock(int disk, int bNum, void *block);

int writeBlock(int disk, int bNum, void *block);

#endif