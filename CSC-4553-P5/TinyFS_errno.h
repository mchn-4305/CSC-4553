#define TFS_SUCCESS        0
#define ERR_DISK_OPEN     -1   /* fopen/open failed */
#define ERR_DISK_SIZE     -2   /* nBytes < BLOCKSIZE */
#define ERR_DISK_NOTOPEN  -3   /* bad disk number */
#define ERR_DISK_IO       -4   /* fseek/fread/fwrite failed */
#define ERR_BLOCK_RANGE   -5   /* bNum out of bounds */
#define ERR_NOT_MOUNTED   -6
#define ERR_BAD_MAGIC     -7   /* wrong FS format on mount */
#define ERR_ALREADY_MOUNTED -8
#define ERR_BAD_NAME      -9   /* >10 chars or non-alnum */
#define ERR_BAD_FD       -10
#define ERR_NO_SPACE     -11   /* not enough free blocks */
#define ERR_EOF          -12   /* readByte past end */
#define ERR_BAD_OFFSET   -13
#define ERR_NAME_EXISTS  -14   /* rename collision */
#define ERR_NO_MEM       -15