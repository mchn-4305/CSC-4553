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

/* libTinyFS Error Codes */
#define TFS_ENOSPACE          -9   //ENOSPC: no free blocks on disk
#define TFS_EBADNAME          -10  //EINVAL: bad file name
#define TFS_ENAMETOOLONG       -11  //ENAMETOOLONG: file name too long
#define TFS_EMOUNTED        -12 //EBUSY: a file system is already mounted
#define TFS_EBADMAGIC       -13 //EILSEQ: not a TinyFS disk
#define TFS_ENOTMOUNTED     -14 //ENODEV: no file system mounted
#define TFS_ENOMEM          -15 //ENOMEM: malloc/realloc failed
#define TFS_EBADF           -16 //EBADF: bad file descriptor
#define TFS_EFBIG           -17 //EFBAG: file larger than disk allows
#define TFS_EEOF            -18 //readByte past end of file
#define TFS_EOFFSET         -19 //EINVAL: bad seek offet


#endif