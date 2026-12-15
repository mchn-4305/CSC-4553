#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "libTinyFS.h"
#include "libDisk.h"
#include "tinyFS_errno.h"

typedef struct {
    int inUse;
    int inode;
    int fp;
} OpenFile;

static int mountedDisk = -1;
static int nBlocks = 0;
static int rootBlock = 0;
static unsigned char superBlock[BLOCKSIZE];

static OpenFile *table = NULL;
static int tableCapacity = 0;


//========= Helper Functions ==========
static void initBlock(unsigned char *buf, int type) {
    memset(buf, 0, BLOCKSIZE);
    buf[B_TYPE] = type;
    buf[B_MAGIC] = MAGIC_NUMBER;
}

static int writeSuperBlock(void) {
    return writeBlock(mountedDisk, SUPERBLOCK, superBlock);
}

// Bitmap Functions
static int isUsed(int blockNum) {
    return (superBlock[SB_BITMAP + (blockNum / 8)] >> (blockNum % 8)) & 1;
}

static void setUsed(int blockNum) {
    superBlock[SB_BITMAP + blockNum / 8] |= (1 << (blockNum % 8));
}

static void setFree(int blockNum) {
    superBlock[SB_BITMAP + blockNum / 8] &= ~(1 << (blockNum % 8));
}

static int countFreeBlocks(void) {
    int blockNum, count = 0;
    for (blockNum = 0; blockNum < nBlocks; blockNum++) {
        if (!isUsed(blockNum)) {
            count++;
        }
    }
    return count;
}

static int allocBlock(void) {
    int blockNum, rc;
    for (blockNum = 1; blockNum < nBlocks; blockNum++) {
        if (!isUsed(blockNum)) {
            setUsed(blockNum);
            if ((rc = writeSuperBlock()) < 0) {
                return rc;
            }
            return blockNum;
        }
    }
    return TFS_ENOSPACE;
}

static int freeBlock(int blockNum) {
    unsigned char buf[BLOCKSIZE];
    int rc;

    initBlock(buf, TYPE_FREE);
    if ((rc = writeBlock(mountedDisk, blockNum, buf)) < 0) {
        return rc;
    }
    setFree(blockNum);
    return writeSuperBlock();
}

static int freeChain(int startBlock) {
    unsigned char buf[BLOCKSIZE];
    int blockNum = startBlock, nextBlock, rc;

    while (blockNum != 0) {
        if ((rc = readBlock(mountedDisk, blockNum, buf)) < 0) {
            return rc;
        } 
        nextBlock = buf[B_LINK];
        if ((rc = freeBlock(blockNum)) < 0) {
            return rc;
        }
        blockNum = nextBlock;
    }
    return TFS_SUCCESS;
}

static int getSize(unsigned char *inode) {
    int size;
    memcpy(&size, inode + INODE_SIZE, sizeof(int));
    return size;
}

static void setSize(unsigned char *inode, int size) {
    memcpy(inode + INODE_SIZE, &size, sizeof(int));
}

static int checkName(char *name) {
    int i, len;
    if (name == NULL) {
        return TFS_EBADNAME;
    }
    len = strlen(name);
    if (len == 0) {
        return TFS_EBADNAME;
    }
    if (len > MAX_NAME) {
        return TFS_ENAMETOOLONG;
    }
    for (i = 0; i < len; i++) {
        if (!isalnum((unsigned char)name[i])) {
            return TFS_EBADNAME;
        }
    }
    return TFS_SUCCESS;
}

static int findInode(char *name) {
    unsigned char root[BLOCKSIZE], inode[BLOCKSIZE];
    int i, rc;

    if ((rc = readBlock(mountedDisk, rootBlock, root)) < 0) {
        return rc;
    }
    for (i = B_DATA; i < BLOCKSIZE; i ++) {
        if (root[i] == 0) {
            continue;
        }
        if ((rc = readBlock(mountedDisk, root[i], inode)) < 0) {
            return rc;
        }
        if (strncmp((char *)inode + INODE_NAME, name, MAX_NAME + 1) == 0) {
            return root[i];
        }
    }
    return 0;
}

static int validFileDescriptor(fileDescriptor FD) {
    return mountedDisk >= 0 && FD >= 0 && FD < tableCapacity && table[FD].inUse;
}

// ======================================



// ========= Core Interface =============

int tfs_mkfs(char *filename, int nBytes) {
    unsigned char buf[BLOCKSIZE];
    int disk, n, blockNum, rc;

    n = nBytes / BLOCKSIZE;
    if (n < 2 || n > MAX_BLOCKS) {
        return TFS_EDISK_SIZE;
    }
    if ((disk = openDisk(filename, nBytes)) < 0) {
        return disk;
    }

    // Free Blocks
    initBlock(buf, TYPE_FREE);
    for (blockNum = 2; blockNum < n; blockNum++) {
        if ((rc = writeBlock(disk, blockNum, buf)) < 0) {
            closeDisk(disk);
            return rc;
        }
    }

    // Root Inode
    initBlock(buf, TYPE_INODE);
    if ((rc = writeBlock(disk, ROOT_INODE, buf)) < 0) {
        closeDisk(disk);
        return rc;
    }

    // Superblock
    initBlock(buf, TYPE_SUPER);
    buf[SB_ROOT] = ROOT_INODE;
    buf[SB_NBLOCKS] = n & 0xFF;
    buf[SB_NBLOCKS + 1] = (n >> 8) & 0xFF;
    buf[SB_BITMAP] = 0x03;
    if ((rc = writeBlock(disk, SUPERBLOCK, buf)) < 0) {
        closeDisk(disk);
        return rc;
    }

    return closeDisk(disk);
}

int tfs_mount(char *diskname) {
    unsigned char buf[BLOCKSIZE];
    int disk, n, blockNum;

    if (mountedDisk >= 0) {
        return TFS_EMOUNTED;
    }
    if ((disk = openDisk(diskname, 0)) < 0) {
        return disk;
    }

    // Check Superblock
    if (readBlock(disk, SUPERBLOCK, superBlock) < 0 || superBlock[B_TYPE] != TYPE_SUPER || superBlock[B_MAGIC] != MAGIC_NUMBER) {
        closeDisk(disk);
        return TFS_EBADMAGIC;
    }
    
    n = superBlock[SB_NBLOCKS] | (superBlock[SB_NBLOCKS + 1] << 8);
    if (n < 2 || n > MAX_BLOCKS || superBlock[SB_ROOT] == 0 || superBlock[SB_ROOT] >= n) {
        closeDisk(disk);
        return TFS_EBADMAGIC;
    }

    // Check block type and magic number
    for (blockNum = 0; blockNum < n; blockNum++) {
        if (readBlock(disk, blockNum, buf) < 0 || buf[B_MAGIC] != MAGIC_NUMBER || buf[B_TYPE] < TYPE_SUPER || buf[B_TYPE] > TYPE_FREE) {
            closeDisk(disk);
            return TFS_EBADMAGIC;
        }
    }

    mountedDisk = disk;
    nBlocks = n;
    rootBlock = superBlock[SB_ROOT];
    return TFS_SUCCESS;

}

int tfs_unmount(void) {
    int rc;

    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }

    free(table);
    table = NULL;
    tableCapacity = 0;

    rc = closeDisk(mountedDisk);
    mountedDisk = -1;
    nBlocks = 0;
    rootBlock = 0;
    if (rc < 0) {
        return rc;
    } else {
        return TFS_SUCCESS;
    }
}

fileDescriptor tfs_openFile(char *name) {
        unsigned char root[BLOCKSIZE], buf[BLOCKSIZE];
        int inode, slot, FD, i, rc;
        OpenFile *bigger;

        if (mountedDisk < 0) {
            return TFS_ENOTMOUNTED;
        }
        if ((rc = checkName(name)) < 0) {
            return rc;
        }
        if ((inode = findInode(name)) < 0) {
            return inode;
        }

        if (inode == 0) {
            // New file
            if ((rc = readBlock(mountedDisk, rootBlock, root)) < 0) {
                return rc;
            }

            for (slot = B_DATA; slot < BLOCKSIZE && root[slot] != 0; slot++);
            if (slot == BLOCKSIZE) {
                return TFS_ENOSPACE;
            }
            if ((inode = allocBlock()) < 0) {
                return inode;
            }

            initBlock(buf, TYPE_INODE);
            strcpy((char *)buf + INODE_NAME, name);
            setSize(buf, 0);

            if ((rc = writeBlock(mountedDisk, inode, buf)) < 0) {
                return rc;
            }

            root[slot] = inode;
            if ((rc = writeBlock(mountedDisk, rootBlock, root)) < 0) {
                return rc;
            }
        }

        for (FD= 0; FD < tableCapacity && table[FD].inUse; FD++);
        if (FD == tableCapacity) {
            bigger = realloc(table, (tableCapacity + 8) * sizeof(OpenFile));
            if (bigger == NULL) {
                return TFS_ENOMEM;
            }
            table = bigger;
            for (i = tableCapacity; i < tableCapacity + 8; i++) {
                table[i].inUse = 0;
            }
            tableCapacity += 8;
        }

        table[FD].inUse = 1;
        table[FD].inode = inode;
        table[FD].fp = 0;
        return FD;
}

int tfs_closeFile(fileDescriptor FD) {
    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }
    if (!validFileDescriptor(FD)) {
        return TFS_EBADF;
    }
    table[FD].inUse = 0;
    return TFS_SUCCESS;
}

int tfs_writeFile(fileDescriptor FD,char *buffer, int size) {
    unsigned char inode[BLOCKSIZE], buf[BLOCKSIZE];
    int blocks[MAX_BLOCKS];
    int needed, held, blockNum, i, chunk, rc;

    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }
    if (!validFileDescriptor(FD)) {
        return TFS_EBADF;
    }
    if (size < 0 || (buffer == NULL && size > 0)) {
        return TFS_EINVAL;
    }

    needed = (size + DATA_PER_BLOCK - 1) / DATA_PER_BLOCK;
    if (needed > nBlocks) {
        return TFS_EFBIG;
    }
    if ((rc = readBlock(mountedDisk, table[FD].inode, inode)) < 0) {
        return rc;
    }

    held = 0;
    for (blockNum = inode[B_LINK]; blockNum != 0; blockNum = buf[B_LINK]) {
        if ((rc = readBlock(mountedDisk, blockNum, buf)) < 0) {
            return rc;
        }
        held++;
    }

    if (needed > countFreeBlocks() + held) {
        return TFS_ENOSPACE;
    }

    if ((rc = freeChain(inode[B_LINK])) < 0) {
        return rc;
    }

    for (i = 0; i < needed; i++) {
        if ((blocks[i] = allocBlock()) < 0) {
            return blocks[i];
        }
    }

    for (i = 0; i < needed; i++) {
        initBlock(buf, TYPE_DATA);
        if (i + 1 < needed) {
            buf[B_LINK] = blocks[i + 1];
        } else {
            buf[B_LINK] = 0;
        }
        chunk = size - i * DATA_PER_BLOCK;
        if (chunk > DATA_PER_BLOCK) {
            chunk = DATA_PER_BLOCK;
        }
        memcpy(buf + B_DATA, buffer + i * DATA_PER_BLOCK, chunk);
        if ((rc = writeBlock(mountedDisk, blocks[i], buf)) < 0) {
            return rc;
        }
    }

    if (needed > 0) {
        inode[B_LINK] = blocks[0];
    } else {
        inode[B_LINK] = 0;
    }
    setSize(inode, size);

    if ((rc = writeBlock(mountedDisk, table[FD].inode, inode)) < 0) {
        return rc;
    }
    table[FD].fp = 0;
    return TFS_SUCCESS;
}

int tfs_deleteFile(fileDescriptor FD) {
    unsigned char inode[BLOCKSIZE], root[BLOCKSIZE];
    int ino, i, rc;

    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }
    if (!validFileDescriptor(FD)) {
        return TFS_EBADF;
    }
    ino = table[FD].inode;

    if ((rc = readBlock(mountedDisk, ino, inode)) < 0) {
        return rc;
    }
    if ((rc = freeChain(inode[B_LINK])) < 0) {
        return rc;
    }
    if ((rc = readBlock(mountedDisk, rootBlock, root)) < 0) {
        return rc;
    }

    for (i = B_DATA; i < BLOCKSIZE; i++) {
        if (root[i] == ino) {
            root[i] = 0;
        }
    }
    if ((rc = writeBlock(mountedDisk, rootBlock, root)) < 0) {
        return rc;
    }
    if ((rc = freeBlock(ino)) < 0) {
        return rc;
    }

    for (i = 0; i < tableCapacity; i++) {
        if (table[i].inUse && table[i].inode == ino) {
            table[i].inUse = 0;
        }
    }
    return TFS_SUCCESS;
}

int tfs_readByte(fileDescriptor FD, char *buffer) {
    unsigned char inode[BLOCKSIZE], buf[BLOCKSIZE];
    int fp, blockNum, i, rc;

    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }
    if (!validFileDescriptor(FD)) {
        return TFS_EBADF;
    }
    if (buffer == NULL) {
        return TFS_EINVAL;
    }

    if ((rc = readBlock(mountedDisk, table[FD].inode, inode)) < 0) {
        return rc;
    }
    fp = table[FD].fp;
    if (fp >= getSize(inode)) {
        return TFS_EEOF;
    }

    blockNum = inode[B_LINK];
    for (i = 0; i <= fp / DATA_PER_BLOCK; i++) {
        if (blockNum == 0) {
            return TFS_EBADMAGIC;
        }
        if ((rc = readBlock(mountedDisk, blockNum, buf)) < 0) {
            return rc;
        }
        if (i < fp / DATA_PER_BLOCK) {
            blockNum = buf[B_LINK];
        }
    }

    *buffer = buf[B_DATA + fp % DATA_PER_BLOCK];
    table[FD].fp++;
    return TFS_SUCCESS;
}

int tfs_seek(fileDescriptor FD, int offset) {
    unsigned char inode[BLOCKSIZE];
    int rc;

    if (mountedDisk < 0) {
        return TFS_ENOTMOUNTED;
    }
    if(!validFileDescriptor(FD)) {
        return TFS_EBADF;
    }
    if ((rc = readBlock(mountedDisk, table[FD].inode, inode)) < 0) {
        return rc;
    }
    if (offset < 0 || offset > getSize(inode)) {
        return TFS_EOFFSET;
    }

    table[FD].fp = offset;
    return TFS_SUCCESS;
}