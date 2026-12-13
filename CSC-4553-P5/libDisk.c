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

static int validDisk(int diskID) {
    return (diskID >= 0 && diskID < MAX_DISKS && disks[diskID].inUse);
}
