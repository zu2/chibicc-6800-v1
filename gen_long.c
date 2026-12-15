#include "chibicc.h"

typedef struct {
  enum {
    LONG_OTHER,
    LONG_IMM,
    LONG_ACC,
    LONG_EXT,
    LONG_BP,
    LONG_IX,
  } kind;
  Node *node;
} LongOperand;

static const LongOperand long_acc = {.kind = LONG_ACC};
static const MemOperand long_mem = {.kind = MEM_EXT, .base = "@long"};

// Classify without generating an address. Keep the original expression.
static LongOperand long_operand(Node *node)
{
  Node *addr = skip_empty_cast(node);

  if (is_long_constant(node, NULL)) {
    return (LongOperand){LONG_IMM, node};
  }

  if (addr->kind == ND_VAR && addr->var->ty->kind == TY_VLA) {
    return (LongOperand){LONG_OTHER, node};
  }

  if (test_addr_ext(addr)) {
    return (LongOperand){LONG_EXT, node};
  }

  if (test_addr_ix(addr)) {
    if (is_local_var(addr)) {
      return (LongOperand){LONG_BP, node};
    }
    return (LongOperand){LONG_IX, node};
  }

  return (LongOperand){LONG_OTHER, node};
}

static bool is_same_var(Node *lhs, Node *rhs)
{
  return lhs->kind == ND_VAR
      && rhs->kind == ND_VAR
      && lhs->var  == rhs->var;
}



static int long_ix_count(const LongOperand *lhs, const LongOperand *rhs,
                         const LongOperand *dst)
{
  assert(lhs->kind != LONG_OTHER);
  assert(rhs->kind != LONG_OTHER);
  assert(dst->kind != LONG_OTHER);

  int count = lhs->kind == LONG_BP || rhs->kind == LONG_BP || dst->kind == LONG_BP;

  if (lhs->kind == LONG_IX) {
    count++;
  }

  if (rhs->kind == LONG_IX
  &&  rhs != lhs) {
    count++;
  }

  if (dst->kind == LONG_IX
  &&  dst != lhs
  &&  dst != rhs) {
    count++;
  }

  return count;
}

// May change X. Call only after expression evaluation is complete.
static const MemOperand *long_mem_operand(const LongOperand *op)
{
  switch (op->kind) {
  case LONG_IMM: {
    MemOperand *mem = calloc(1, sizeof(MemOperand));
    mem->kind = MEM_IMM;
    is_long_constant(op->node, &mem->off);
    return mem;
  }

  case LONG_ACC:
    return &long_mem;

  case LONG_EXT:
  case LONG_BP:
  case LONG_IX:
    return gen_addr_ext_ix(skip_empty_cast(op->node));
  }

  assert(0);
}

static char *make_long_byte_operand(const MemOperand *mem, int i)
{
  assert(0 <= i && i < 4);

  if (mem->kind != MEM_IMM) {
    return make_byte_operand(mem, i);
  }

  assert(mem->base == NULL);
  uint8_t val = (uint32_t)mem->off >> ((3 - i) * 8);
  return format("#%d", val);
}

static void gen_long3(const LongOperand *lhs, const LongOperand *rhs,
                      const LongOperand *dst, char *opb, char *opa, bool retval_unused)
{
  assert(dst->kind != LONG_IMM);
  assert(long_ix_count(lhs, rhs, dst) <= 1);

  const MemOperand *lmem = long_mem_operand(lhs);
  const MemOperand *rmem;
  const MemOperand *dmem;

  if (rhs == lhs) {
    rmem = lmem;
  } else {
    rmem = long_mem_operand(rhs);
  }

  if (dst == lhs) {
    dmem = lmem;
  } else if (dst == rhs) {
    dmem = rmem;
  } else {
    dmem = long_mem_operand(dst);
  }

  char *ld = "ldab";
  char *op = opb;
  char *st = "stab";

  for (int i = 3; i >= 0; i--) {
    println("\t%s %s", ld, make_long_byte_operand(lmem, i));
    println("\t%s %s", op, make_long_byte_operand(rmem, i));
    if (dst->kind != LONG_ACC && !retval_unused) {
      println("\t%s %s", st, make_long_byte_operand(&long_mem, i));
    }
    println("\t%s %s", st, make_long_byte_operand(dmem, i));

    ld = "ldaa";
    op = opa;
    st = "staa";
  }
  IX_invalidate_mem(dmem);
}

static void gen_long_jsr(NodeKind kind, int off)
{
  switch (kind) {
  case ND_ADD:    op32x_jsr(off, "__add32x", "__add32bx", "__add32dx"); break;
  case ND_SUB:    op32x_jsr(off, "__sub32x", "__sub32bx", "__sub32dx"); break;
  case ND_BITAND: op32x_jsr(off, "__and32x", "__and32bx", "__and32dx"); break;
  case ND_BITOR:  op32x_jsr(off, "__or32x", "__or32bx", "__or32dx"); break;
  case ND_BITXOR: op32x_jsr(off, "__xor32x", "__xor32bx", "__xor32dx"); break;
  default: assert(0);
  }
}

static bool gen_long_binop(Node *node, char *opb, char *opa)
{
  LongOperand lhs = long_operand(node->lhs);
  LongOperand rhs = long_operand(node->rhs);

  if (rhs.kind == LONG_OTHER) {
    return false;
  }
  if (lhs.kind != LONG_OTHER && long_ix_count(&lhs, &rhs, &long_acc) <= 1) {
    gen_long3(&lhs, &rhs, &long_acc, opb, opa, false);
    return true;
  }

  gen_expr(node->lhs);
  if (opt('O','s') && rhs.kind != LONG_IMM) {
    MemOperand *mem = gen_addr_ix(skip_empty_cast(node->rhs));
    gen_long_jsr(node->kind, mem->off);
  } else {
    gen_long3(&long_acc, &rhs, &long_acc, opb, opa, false);
  }
  return true;
}

bool gen_long_expr(Node *node)
{
  switch (node->kind) {
  case ND_ADD:    return gen_long_binop(node, "addb", "adca");
  case ND_SUB:    return gen_long_binop(node, "subb", "sbca");
  case ND_BITAND: return gen_long_binop(node, "andb", "anda");
  case ND_BITOR:  return gen_long_binop(node, "orab", "oraa");
  case ND_BITXOR: return gen_long_binop(node, "eorb", "eora");
  default: return false;
  }
}

bool gen_long_assign(Node *node)
{
  Node *expr = skip_empty_cast(node->rhs);

  if (node->lhs->kind != ND_VAR || expr->ty->kind != TY_LONG) {
    return false;
  }

  char *opb;
  char *opa;

  switch (expr->kind) {
  case ND_ADD:    opb="addb"; opa="adca"; break;
  case ND_SUB:    opb="subb"; opa="sbca"; break;
  case ND_BITAND: opb="andb"; opa="anda"; break;
  case ND_BITOR:  opb="orab"; opa="oraa"; break;
  case ND_BITXOR: opb="eorb"; opa="eora"; break;
  default: return false;
  }

  Node *left = skip_empty_cast(expr->lhs);
  Node *right = skip_empty_cast(expr->rhs);
  if (left->kind != ND_VAR || right->kind != ND_VAR) {
    return false;
  }

  LongOperand lhs = long_operand(left);
  LongOperand rhs = long_operand(right);
  LongOperand dst = long_operand(node->lhs);

  if (lhs.kind == LONG_OTHER || rhs.kind == LONG_OTHER || dst.kind == LONG_OTHER) {
    return false;
  }
  if (long_ix_count(&lhs, &rhs, &dst) > 1) {
    return false;
  }

  gen_long3(&lhs, &rhs, &dst, opb, opa, node->retval_unused);
  return true;
}

bool gen_long_rsub(Node *lhs)
{
  LongOperand left = long_operand(lhs);

  if (left.kind == LONG_OTHER) {
    return false;
  }

  gen_long3(&left, &long_acc, &long_acc, "subb", "sbca", false);
  return true;
}
