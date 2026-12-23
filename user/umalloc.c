#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"
#include "kernel/riscv.h" // KALCHEMY[F15] PGSIZE and PGROUNDUP.

// Memory allocator by Kernighan and Ritchie,
// The C programming Language, 2nd ed.  Section 8.7.

typedef long Align;

union header {
  struct {
    union header *ptr;
    uint size;
  } s;
  Align x;
};

typedef union header Header;

static Header base;
static Header *freep;

// KALCHEMY[F15] Merge a block with its free neighbours.
static Header *
insert(Header *bp)
{
  Header *p;

  for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr)
    if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
      break;
  if (bp + bp->s.size == p->s.ptr) {
    bp->s.size += p->s.ptr->s.size;
    bp->s.ptr = p->s.ptr->s.ptr;
  } else
    bp->s.ptr = p->s.ptr;
  if (p + p->s.size == bp) {
    p->s.size += bp->s.size;
    p->s.ptr = bp->s.ptr;
    bp = p; // KALCHEMY[F15] Start of the merged block.
  } else
    p->s.ptr = bp;
  freep = p;
  return bp;
}

// KALCHEMY[F15] Only whole pages at the heap end can go back to xv6.
void
free(void *ap)
{
  if (!ap)
    return;
  Header *block = insert((Header *)ap - 1);
  uint bytes = PGROUNDDOWN(block->s.size * sizeof(Header));
  if (!bytes || (char *)(block + block->s.size) != sbrk(0))
    return;

  uint keep = block->s.size - bytes / sizeof(Header);
  if (keep) {
    if (sbrk(-(int)bytes) != SBRK_ERROR)
      block->s.size = keep;
    return;
  }

  // Save both links before shrinking removes the header itself.
  Header *prev = freep;
  while (prev->s.ptr != block)
    prev = prev->s.ptr;
  Header *next = block->s.ptr;
  if (sbrk(-(int)bytes) != SBRK_ERROR) {
    prev->s.ptr = next;
    freep = prev;
  }
}

static Header *
morecore(uint nu)
{
  char *p;
  Header *hp;

  // KALCHEMY[F15] Round bytes to pages. sbrk takes a signed int.
  uint64 bytes = PGROUNDUP(nu * sizeof(Header));
  if (bytes > 0x7fffffff)
    return 0;
  p = sbrk(bytes);
  if (p == SBRK_ERROR)
    return 0;
  hp = (Header *)p;
  hp->s.size = bytes / sizeof(Header);
  insert(hp); // KALCHEMY[F15] Keep new pages for this allocation.
  return freep;
}

void *
malloc(uint nbytes)
{
  Header *p, *prevp;
  uint nunits;

  nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;
  if ((prevp = freep) == 0) {
    base.s.ptr = freep = prevp = &base;
    base.s.size = 0;
  }
  for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
    if (p->s.size >= nunits) {
      if (p->s.size == nunits)
        prevp->s.ptr = p->s.ptr;
      else {
        // KALCHEMY[F15] Leave space at the high end to join future pages.
        Header *rest = p + nunits;
        rest->s.size = p->s.size - nunits;
        rest->s.ptr = p->s.ptr;
        prevp->s.ptr = rest;
        p->s.size = nunits;
      }
      freep = prevp;
      return (void *)(p + 1);
    }
    if (p == freep)
      if ((p = morecore(nunits)) == 0)
        return 0;
  }
}
