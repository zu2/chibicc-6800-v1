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
  assert(mem->base != NULL);
  IX_valid = true;
  IX_mem = *mem;
}

void IX_add(const MemOperand *mem)
{
  IX_set(mem);
}

bool IX_has(const MemOperand *mem)
{
  return IX_valid
  &&  mem->base != NULL
  &&  IX_mem.kind == mem->kind
  &&  strcmp(IX_mem.base, mem->base) == 0
  &&  IX_mem.off == mem->off;
}

void IX_invalidate_mem(const MemOperand *mem)
{
  if (mem->base == NULL) {
    return;
  }
  if (IX_valid
  &&  IX_mem.kind == mem->kind
  &&  strcmp(IX_mem.base, mem->base) == 0) {
    IX_invalidate();
  }
}
