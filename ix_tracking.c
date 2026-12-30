//
// ix_tracking.c
//

#include "chibicc.h"

IXState IX_state;
static unsigned IX_gen;

// X has changed.
void IX_changed(void)
{
  IX_gen++;
}

void IX_invalidate(void)
{
  IX_state.kind = IX_UNKNOWN;
  IX_changed();
}

unsigned IX_generation(void)
{
  return IX_gen;
}

void IX_check(const MemOperand *mem)
{
  assert(mem->kind != MEM_IX || mem->gen == IX_gen);
}

// Memory changed, X did not.
void IX_invalidate_mem(const MemOperand *mem)
{
  if (IX_state.kind == IX_PTR
  &&  mem->kind == MEM_IX
  &&  mem->base != NULL
  &&  strcmp(mem->base, "@bp") == 0) {
    IX_state.kind = IX_UNKNOWN;
  }
  if (IX_state.kind == IX_EXT && mem->kind == MEM_EXT) {
    if (IX_state.base == mem->base
    ||  (IX_state.base != NULL && mem->base != NULL
      && strcmp(IX_state.base, mem->base) == 0)) {
      IX_state.kind = IX_UNKNOWN;
    }
  }
}
