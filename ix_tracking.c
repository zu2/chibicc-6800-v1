//
// ix_tracking.c
//

#include "chibicc.h"

static bool IX_valid = false;
static MemOperand IX_mem;
static unsigned IX_gen;

void IX_invalidate(void)
{
  IX_valid = false;
  IX_gen++;
}

unsigned IX_generation(void)
{
  return IX_gen;
}

void IX_check(const MemOperand *mem)
{
  assert(mem->kind != MEM_IX || mem->gen == IX_gen);
}

void IX_set(const MemOperand *mem)
{
  IX_gen++;
  assert(mem->kind != MEM_IX || mem->base != NULL);
  assert(mem->base == NULL || strpbrk(mem->base, "+-") == NULL);
  IX_valid = true;
  IX_mem = *mem;
}

void IX_add(const MemOperand *mem)
{
  unsigned gen = IX_gen;
  IX_set(mem);
  IX_gen = gen;
}

bool IX_has(const MemOperand *mem)
{
  if (!IX_valid
  ||  IX_mem.kind != mem->kind
  ||  IX_mem.off  != mem->off) {
    return false;
  }
  if (IX_mem.base == NULL || mem->base == NULL) {
    return IX_mem.base == mem->base;
  }
  return strcmp(IX_mem.base, mem->base) == 0;
}

void IX_invalidate_mem(const MemOperand *mem)
{
  if (!IX_valid
  ||  IX_mem.kind != mem->kind) {
    return;
  }
  if (IX_mem.base == NULL || mem->base == NULL) {
    if (IX_mem.base == mem->base) {
      IX_invalidate();
    }
    return;
  }
  if (strcmp(IX_mem.base, mem->base) == 0) {
    IX_invalidate();
  }
}
