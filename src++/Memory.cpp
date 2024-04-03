/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#include <stdlib.h>
#include <stdio.h>

#include "System.h"
#include "Interpreter.h"
#include "Memory.h"

namespace opencomal {

#define MEMORYBLOCK_MARKER      0x12ab65ed

/*
 * Globals for the memory pool code
 */
int MemoryPool::debug=0;

/*
 * Initialize a new memory pool
 */
MemoryPool::MemoryPool() {
  size=0;
  INIT_LIST_HEAD(&root);
}

/*
 * Allocate a new block of memory in a pool
 */
void *MemoryPool::alloc(size_t allocsize) {
  MemoryBlock *block=(MemoryBlock *)system->alloc(allocsize+sizeof(MemoryBlock));

  if (debug)
    interpreter->debug("Allocating %d (+MemoryBlock) bytes at %p in pool %p",allocsize,block,this);
    
  block->marker = MEMORYBLOCK_MARKER;
  block->pool = this;
  block->size = allocsize;
  size += allocsize;
  list_add(&block->list,&root);

  return ++block;
}

/*
 *
 */
MemoryBlock *MemoryBlock::get(void *block) {
  MemoryBlock *memblock = (MemoryBlock *)block;

  --memblock;

  if (memblock->marker != MEMORYBLOCK_MARKER)
    system->fatal("Invalid marker in MemoryBlock::get()");

  return memblock;
}

/*
 *
 */
void MemoryPool::import(MemoryPool *from) {
  list_head *walk;
  MemoryBlock *block;

  list_for_each(walk,&from->root) {
    block=(MemoryBlock *)walk;
    block->pool=this;
  }

  list_splice_init(&from->root,&root);
  size+=from->size;
  from->size=0;
}

/*
 *
 */
void MemoryPool::import(void *block) {
  MemoryBlock *memblock = MemoryBlock::get(block);
  MemoryPool *from=memblock->pool;

  size+=memblock->size;
  from->size-=memblock->size;
  list_move(&memblock->list,&root);
}

/*
 *
 */
void MemoryPool::free(void *block) {
  MemoryBlock *memblock;
  
  if (!block) {
    system->warning("Trying to release 0 pointer\n");
    return;
  }
  
  memblock=MemoryBlock::get(block);

  if (debug)
    interpreter->debug("Freeing %p (%p) from pool %p",block,memblock,memblock->pool);

  list_del(&memblock->list);
  memblock->pool->size -= memblock->size;
  ::free(memblock);
}

/*
 *
 */
#define MIN(x,y) ((x)<(y)?(x):(y))

/*
 *
 */
void MemoryPool::dump() {
  list_head *walk;
  MemoryBlock *block;
  unsigned char *p;
  size_t n;
  int aantal;
  int i;

  list_for_each(walk,&root) {
    block=(MemoryBlock *)walk;
    p=(unsigned char *)(block+1);
    printf("Memory block at %p of size %ld:\n", p, block->size);

    for (n=0; n<block->size; n+=16, p+=16) {
      printf("%p: ",p+n);
      aantal=MIN(block->size-n,16);

      if (aantal<=0) break;

      for (i=0; i<aantal; i++)
        printf("%02x ",p[i]);

      for (i=0; i<(16-aantal); i++)
        printf("   ");

      printf("   ");

      for (i=0; i<aantal; i++)
        if (p[i]>31 && p[i]<128)
          putchar(p[i]);
        else
          putchar('.');

      putchar('\n');
    }

    putchar('\n');
  }
}

}  // namespace opencomal
