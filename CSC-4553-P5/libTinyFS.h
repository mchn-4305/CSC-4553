#ifndef LIBTINYFS_H
#define LIBTINYFS_H
#include "tinyFS.h"

#define MAGIC_NUMBER 0x44
#define SUPERBLOCK 0
#define MAX_NAME 10
#define ROOT_INODE 1

// Block Types (byte 0)
#define TYPE_SUPER 1
#define TYPE_INODE 2
#define TYPE_DATA 3
#define TYPE_FREE 4

// Byte Offsets
#define B_TYPE 0
#define B_MAGIC 1
#define B_LINK 2
#define B_DATA 4
#define DATA_PER_BLOCK (BLOCKSIZE - B_DATA)
#define MAX_BLOCKS 256

// Superblock
#define SB_ROOT 2
#define SB_NBLOCKS 4
#define SB_BITMAP 8
#define BITMAP_BYTES (MAX_BLOCKS / 8)

// Inode
#define INODE_NAME 4
#define INODE_SIZE 15

int tfs_mkfs(char *filename, int nBytes);
int tfs_mount(char *diskname);
int tfs_unmount(void);

fileDescriptor tfs_openFile(char *name);

int tfs_closeFile(fileDescriptor FD);
int tfs_writeFile(fileDescriptor FD,char *buffer, int size);
int tfs_deleteFile(fileDescriptor FD);
int tfs_readByte(fileDescriptor FD, char *buffer);
int tfs_seek(fileDescriptor FD, int offset);

int tfs_displayFragments(void);
int tfs_defrag(void);
int tfs_rename(fileDescriptor FD, char *newName);
int tfs_readdir(void);

#endif


