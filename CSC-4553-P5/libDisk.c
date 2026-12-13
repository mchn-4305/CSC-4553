#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "libDisk.h"
#include "tinyFS_errno.h"

typedef struct {
    FILE *fp;
    int nBlocks;
    int inUse;
} disk_t;

static disk_t disks[MAX_DISKS];

int openDisk(char *filename, int nBytes) {
    int disk, i;
    long size;
    FILE *fp;
    char zeroBlock[BLOCKSIZE];

    if (filename == NULL || nBytes < 0) {
        return TFS_EINVAL;
    }
    if (nBytes > 0 && nBytes < BLOCKSIZE) {
        return TFS_EDISK_SIZE;
    }

    for (disk = 0; disk < MAX_DISKS; disk++) {
        if (!disks[disk].inUse) {
            break;
        }
    }
    if (disk == MAX_DISKS) {
        return TFS_EDISK_TOOMANY;
    }

    if (nBytes == 0) {
        fp = fopen(filename, "r+b");
        if (fp == NULL) {
            return TFS_EDISK_NOTFOUND;
        }

        if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0) {
            fclose(fp);
            return TFS_EDISK_IO;
        }
        if (size < BLOCKSIZE) {
            fclose(fp);
            return TFS_EDISK_SIZE;
        }

        disks[disk].nBlocks = size / BLOCKSIZE;
    } else {
        fp = fopen(filename, "w+b");
        if (fp == NULL) {
            return TFS_EDISK_OPEN;
        }
        disks[disk].nBlocks = nBytes / BLOCKSIZE;
        memset(zeroBlock, 0, BLOCKSIZE);
        for (i = 0; i < disks[disk].nBlocks; i++) {
            if (fwrite(zeroBlock, 1, BLOCKSIZE, fp) != BLOCKSIZE) {
                fclose(fp);
                return TFS_EDISK_IO;
            }
        }
        fflush(fp);
    }

    disks[disk].fp = fp;
    disks[disk].inUse = 1;
    return disk;
}

int closeDisk(int disk) {
    if (disk < 0 || disk >= MAX_DISKS || !disks[disk].inUse) {
        return TFS_EDISK_NOTOPEN;
    }
    
    if (fclose(disks[disk].fp) != 0) {
        disks[disk].inUse = 0;
        return TFS_EDISK_IO;
    }
    disks[disk].inUse = 0;
    disks[disk].fp = NULL;
    disks[disk].nBlocks = 0;
    return TFS_SUCCESS;
}

int readBlock(int disk, int bNum, void *block) {
    if (disk < 0 || disk >= MAX_DISKS || !disks[disk].inUse) {
        return TFS_EDISK_NOTOPEN;
    }
    if (bNum < 0 || bNum >= disks[disk].nBlocks) {
        return TFS_EBLOCK_RANGE;
    }
    if (block == NULL) {
        return TFS_EINVAL;
    }

    if (fseek(disks[disk].fp, (long)bNum * BLOCKSIZE, SEEK_SET) != 0) {
        return TFS_EDISK_IO;
    }
    if (fread(block, 1, BLOCKSIZE, disks[disk].fp) != BLOCKSIZE) {
        return TFS_EDISK_IO;
    }
    return TFS_SUCCESS;
}

int writeBlock(int disk, int bNum, void *block) {
    if (disk < 0 || disk >= MAX_DISKS || !disks[disk].inUse) {
        return TFS_EDISK_NOTOPEN;
    }
    if (bNum < 0 || bNum >= disks[disk].nBlocks) {
        return TFS_EBLOCK_RANGE;
    }
    if (block == NULL) {
        return TFS_EINVAL;
    }

    if (fseek(disks[disk].fp, (long)bNum * BLOCKSIZE, SEEK_SET) != 0) {
        return TFS_EDISK_IO;
    }
    if (fwrite(block, 1, BLOCKSIZE, disks[disk].fp) != BLOCKSIZE) {
        return TFS_EDISK_IO;
    }
    if (fflush(disks[disk].fp) != 0) {
        return TFS_EDISK_IO;
    }
    return TFS_SUCCESS;
}
