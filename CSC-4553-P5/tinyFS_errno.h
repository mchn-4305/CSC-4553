#ifndef TINYFS_ERRNO_H
#define TINYFS_ERRNO_H


#define TFS_SUCCESS            0

/* libDisk Error Codes */
#define TFS_EDISK_NOTFOUND    -1   //ENOENT: disk file does not exist
#define TFS_EDISK_OPEN        -2   //EACCES etc: fopen failed
#define TFS_EDISK_SIZE        -3   //EINVAL: nBytes < BLOCKSIZE
#define TFS_EDISK_NOTOPEN     -4   //EBADF: disk number not open
#define TFS_EDISK_IO          -5   //EIO: fseek/fread/fwrite failed
#define TFS_EBLOCK_RANGE      -6   //ERANGE: bNum outside the disk
#define TFS_EDISK_TOOMANY     -7   //EMFILE: disk table is full
#define TFS_EINVAL            -8   //EINVAL: NULL pointer / bad argument


#endif