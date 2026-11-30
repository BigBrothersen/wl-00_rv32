#ifndef __BUF_H__
#define __BUF_H__

// Adapted from xv6: one cached disk block.

#include <stdint.h>
#include "ext2.h"   // BSIZE

struct buf {
    int valid;          // has data been read from disk?
    int disk;           // does disk "own" buf? set by virtio_disk_rw, cleared by virtio_disk_intr
    uint32_t dev;
    uint32_t blockno;   // ext2 block number (BSIZE bytes)
    // TODO step 4: struct sleeplock lock; (add #include "sleeplock.h")
    uint32_t refcnt;
    struct buf *prev;   // LRU cache list
    struct buf *next;
    uint8_t data[BSIZE];
};

#endif
