//
// ix_tracking.c
//

#include "chibicc.h"

static bool IX_valid = false;
static MemOperand IX_mem;

void IX_invalidate(void)
{
  IX_valid = false;
}

void IX_set(const MemOperand *mem)
{
  assert(mem->kind != MEM_IX || mem->base != NULL);
  assert(mem->base == NULL || strpbrk(mem->base, "+-") == NULL);
  IX_valid = true;
  IX_mem = *mem;
}

void IX_add(const MemOperand *mem)
{
  IX_set(mem);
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
