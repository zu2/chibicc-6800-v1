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

static int long_ix_count2(const LongOperand *src, const LongOperand *dst)
{
  assert(src->kind != LONG_OTHER);
  assert(dst->kind != LONG_OTHER);

  int count = src->kind == LONG_BP || dst->kind == LONG_BP;

  if (src->kind == LONG_IX) {
    count++;
  }
  if (dst->kind == LONG_IX && dst != src) {
    count++;
  }

  return count;
}

static int long_ix_count3(const LongOperand *lhs, const LongOperand *rhs,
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

static uint8_t long_byte(uint32_t val, int i)
{
  return val >> ((3 - i) * 8);
}

static char *make_long_byte_operand(const MemOperand *mem, int i)
{
  assert(0 <= i && i < 4);

  if (mem->kind != MEM_IMM) {
    return make_byte_operand(mem, i);
  }

  assert(mem->base == NULL);
  return format("#%d", long_byte(mem->off, i));
}

static void gen_long2(const LongOperand *src, const LongOperand *dst,
                      char *op, char *next_op, bool retval_unused)
{
  assert(dst->kind != LONG_IMM);
  assert(long_ix_count2(src, dst) <= 1);

  const MemOperand *smem = long_mem_operand(src);
  const MemOperand *dmem = smem;
  if (dst != src) {
    dmem = long_mem_operand(dst);
  }

  if (dst->kind == LONG_ACC || retval_unused) {
    println("\tldab %s", make_long_byte_operand(smem, 3));
    println("\t%s", op);
    println("\tstab %s", make_long_byte_operand(dmem, 3));
    println("\tldab %s", make_long_byte_operand(smem, 2));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 2));
    println("\tldab %s", make_long_byte_operand(smem, 1));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 1));
    println("\tldab %s", make_long_byte_operand(smem, 0));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 0));
  } else {
    println("\tldab %s", make_long_byte_operand(smem, 3));
    println("\t%s", op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 3));
    println("\tstab %s", make_long_byte_operand(dmem, 3));
    println("\tldab %s", make_long_byte_operand(smem, 2));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 2));
    println("\tstab %s", make_long_byte_operand(dmem, 2));
    println("\tldab %s", make_long_byte_operand(smem, 1));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 1));
    println("\tstab %s", make_long_byte_operand(dmem, 1));
    println("\tldab %s", make_long_byte_operand(smem, 0));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 0));
    println("\tstab %s", make_long_byte_operand(dmem, 0));
  }
  IX_invalidate_mem(dmem);
}

static void gen_long_shr1(const LongOperand *src, const LongOperand *dst,
                          char *op, char *next_op, bool retval_unused)
{
  assert(dst->kind != LONG_IMM);
  assert(long_ix_count2(src, dst) <= 1);

  const MemOperand *smem = long_mem_operand(src);
  const MemOperand *dmem = smem;
  if (dst != src) {
    dmem = long_mem_operand(dst);
  }

  if (dst->kind == LONG_ACC || retval_unused) {
    println("\tldab %s", make_long_byte_operand(smem, 0));
    println("\t%s", op);
    println("\tstab %s", make_long_byte_operand(dmem, 0));
    println("\tldab %s", make_long_byte_operand(smem, 1));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 1));
    println("\tldab %s", make_long_byte_operand(smem, 2));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 2));
    println("\tldab %s", make_long_byte_operand(smem, 3));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(dmem, 3));
  } else {
    println("\tldab %s", make_long_byte_operand(smem, 0));
    println("\t%s", op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 0));
    println("\tstab %s", make_long_byte_operand(dmem, 0));
    println("\tldab %s", make_long_byte_operand(smem, 1));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 1));
    println("\tstab %s", make_long_byte_operand(dmem, 1));
    println("\tldab %s", make_long_byte_operand(smem, 2));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 2));
    println("\tstab %s", make_long_byte_operand(dmem, 2));
    println("\tldab %s", make_long_byte_operand(smem, 3));
    println("\t%s", next_op);
    println("\tstab %s", make_long_byte_operand(&long_mem, 3));
    println("\tstab %s", make_long_byte_operand(dmem, 3));
  }
  IX_invalidate_mem(dmem);
}

static void gen_long_neg(const LongOperand *src, const LongOperand *dst,
                         bool retval_unused)
{
  assert(src->kind != LONG_IMM && dst->kind != LONG_IMM);
  assert(long_ix_count2(src, dst) <= 1);

  const MemOperand *smem = long_mem_operand(src);
  const MemOperand *dmem = long_mem_operand(dst);

  println("\tclra");
  if (dst->kind == LONG_ACC || retval_unused) {
    println("\ttab");
    println("\tsubb %s", make_byte_operand(smem, 3));
    println("\tstab %s", make_byte_operand(dmem, 3));
    println("\ttab");
    println("\tsbcb %s", make_byte_operand(smem, 2));
    println("\tstab %s", make_byte_operand(dmem, 2));
    println("\ttab");
    println("\tsbcb %s", make_byte_operand(smem, 1));
    println("\tstab %s", make_byte_operand(dmem, 1));
    println("\tsbca %s", make_byte_operand(smem, 0));
    println("\tstaa %s", make_byte_operand(dmem, 0));
  } else {
    println("\ttab");
    println("\tsubb %s", make_byte_operand(smem, 3));
    println("\tstab %s", make_byte_operand(&long_mem, 3));
    println("\tstab %s", make_byte_operand(dmem, 3));
    println("\ttab");
    println("\tsbcb %s", make_byte_operand(smem, 2));
    println("\tstab %s", make_byte_operand(&long_mem, 2));
    println("\tstab %s", make_byte_operand(dmem, 2));
    println("\ttab");
    println("\tsbcb %s", make_byte_operand(smem, 1));
    println("\tstab %s", make_byte_operand(&long_mem, 1));
    println("\tstab %s", make_byte_operand(dmem, 1));
    println("\tsbca %s", make_byte_operand(smem, 0));
    println("\tstaa %s", make_byte_operand(&long_mem, 0));
    println("\tstaa %s", make_byte_operand(dmem, 0));
  }
  IX_invalidate_mem(dmem);
}

static void gen_long3(const LongOperand *lhs, const LongOperand *rhs,
                      const LongOperand *dst, char *opb, char *opa, bool retval_unused)
{
  assert(dst->kind != LONG_IMM);
  assert(long_ix_count3(lhs, rhs, dst) <= 1);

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

  if (dst->kind == LONG_ACC || retval_unused) {
    println("\tldab %s", make_long_byte_operand(lmem, 3));
    println("\t%s %s", opb, make_long_byte_operand(rmem, 3));
    println("\tstab %s", make_long_byte_operand(dmem, 3));
    println("\tldaa %s", make_long_byte_operand(lmem, 2));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 2));
    println("\tstaa %s", make_long_byte_operand(dmem, 2));
    println("\tldaa %s", make_long_byte_operand(lmem, 1));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 1));
    println("\tstaa %s", make_long_byte_operand(dmem, 1));
    println("\tldaa %s", make_long_byte_operand(lmem, 0));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 0));
    println("\tstaa %s", make_long_byte_operand(dmem, 0));
  } else {
    println("\tldab %s", make_long_byte_operand(lmem, 3));
    println("\t%s %s", opb, make_long_byte_operand(rmem, 3));
    println("\tstab %s", make_long_byte_operand(&long_mem, 3));
    println("\tstab %s", make_long_byte_operand(dmem, 3));
    println("\tldaa %s", make_long_byte_operand(lmem, 2));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 2));
    println("\tstaa %s", make_long_byte_operand(&long_mem, 2));
    println("\tstaa %s", make_long_byte_operand(dmem, 2));
    println("\tldaa %s", make_long_byte_operand(lmem, 1));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 1));
    println("\tstaa %s", make_long_byte_operand(&long_mem, 1));
    println("\tstaa %s", make_long_byte_operand(dmem, 1));
    println("\tldaa %s", make_long_byte_operand(lmem, 0));
    println("\t%s %s", opa, make_long_byte_operand(rmem, 0));
    println("\tstaa %s", make_long_byte_operand(&long_mem, 0));
    println("\tstaa %s", make_long_byte_operand(dmem, 0));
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

static void gen_long_binop(NodeKind kind, const LongOperand *lhs,
                           const LongOperand *rhs, const LongOperand *dst,
                           bool retval_unused)
{
  switch (kind) {
  case ND_ADD:
  case ND_ADDEQ:
    gen_long3(lhs, rhs, dst, "addb", "adca", retval_unused);
    break;
  case ND_SUB:
  case ND_SUBEQ:
    gen_long3(lhs, rhs, dst, "subb", "sbca", retval_unused);
    break;
  case ND_BITAND:
  case ND_ANDEQ:
    gen_long3(lhs, rhs, dst, "andb", "anda", retval_unused);
    break;
  case ND_BITOR:
  case ND_OREQ:
    gen_long3(lhs, rhs, dst, "orab", "oraa", retval_unused);
    break;
  case ND_BITXOR:
  case ND_XOREQ:
    gen_long3(lhs, rhs, dst, "eorb", "eora", retval_unused);
    break;
  default: assert(0);
  }
}

bool gen_long_expr(Node *node)
{
  LongOperand lhs = long_operand(node->lhs);
  LongOperand rhs = long_operand(node->rhs);

  if (rhs.kind == LONG_OTHER) {
    return false;
  }
  if (lhs.kind != LONG_OTHER && long_ix_count2(&lhs, &rhs) <= 1) {
    gen_long_binop(node->kind, &lhs, &rhs, &long_acc, false);
    return true;
  }

  gen_expr(node->lhs);
  if (opt('O','s') && rhs.kind != LONG_IMM) {
    MemOperand *mem = gen_addr_ix(skip_empty_cast(node->rhs));
    gen_long_jsr(node->kind, mem->off);
  } else {
    gen_long_binop(node->kind, &long_acc, &rhs, &long_acc, false);
  }
  return true;
}

static bool gen_long_shift(Node *node, const LongOperand *src,
                           const LongOperand *dst, bool retval_unused)
{
  int64_t val;

  if (!is_integer_constant(node->rhs, &val) || val != 1) {
    return false;
  }

  if (src == dst && retval_unused) {
    MemOperand *mem = gen_addr_to_ext_ix(node->lhs);
    if (node->kind == ND_SHL || node->kind == ND_SHLEQ) {
      gen_shl_mem(mem, node->lhs->ty, 1);
    } else {
      gen_shr_mem(mem, node->lhs->ty, 1);
    }
    return true;
  }

  if (!opt('O','2')) {
    return false;
  }
  if (src->kind == LONG_OTHER || src->kind == LONG_IMM || dst->kind == LONG_OTHER) {
    return false;
  }
  if (long_ix_count2(src, dst) > 1) {
    return false;
  }

  switch (node->kind) {
  case ND_SHL:
  case ND_SHLEQ:
    gen_long2(src, dst, "aslb", "rolb", retval_unused);
    return true;
  case ND_SHR:
  case ND_SHREQ:
    if (node->lhs->ty->is_unsigned) {
      gen_long_shr1(src, dst, "lsrb", "rorb", retval_unused);
    } else {
      gen_long_shr1(src, dst, "asrb", "rorb", retval_unused);
    }
    return true;
  }
  return false;
}

static bool gen_long_move(Node *node)
{
  LongOperand src = long_operand(node->rhs);
  LongOperand dst = long_operand(node->lhs);

  assert(src.kind != LONG_IMM);
  assert(src.kind != LONG_ACC);

  if (src.kind == LONG_OTHER || dst.kind == LONG_OTHER) {
    return false;
  }

  int ix_count = long_ix_count2(&src, &dst);
  if (ix_count > 0 && !opt('O','2')) {
    return false;
  }

  const MemOperand *smem = long_mem_operand(&src);
  const MemOperand *dmem;

  switch (ix_count) {
  case 0:
    dmem = long_mem_operand(&dst);
    if (node->retval_unused) {
      println("\tldx %s", make_byte_operand(smem, 2));
      println("\tstx %s", make_byte_operand(dmem, 2));
      println("\tldx %s", make_byte_operand(smem, 0));
      println("\tstx %s", make_byte_operand(dmem, 0));
    } else {
      println("\tldx %s", make_byte_operand(smem, 2));
      println("\tstx %s", make_byte_operand(&long_mem, 2));
      println("\tstx %s", make_byte_operand(dmem, 2));
      println("\tldx %s", make_byte_operand(smem, 0));
      println("\tstx %s", make_byte_operand(&long_mem, 0));
      println("\tstx %s", make_byte_operand(dmem, 0));
    }
    IX_invalidate();
    return true;
  case 1:
    dmem = long_mem_operand(&dst);
    if (node->retval_unused) {
      println("\tldab %s", make_byte_operand(smem, 3));
      println("\tstab %s", make_byte_operand(dmem, 3));
      println("\tldab %s", make_byte_operand(smem, 2));
      println("\tstab %s", make_byte_operand(dmem, 2));
      println("\tldab %s", make_byte_operand(smem, 1));
      println("\tstab %s", make_byte_operand(dmem, 1));
      println("\tldab %s", make_byte_operand(smem, 0));
      println("\tstab %s", make_byte_operand(dmem, 0));
    } else {
      println("\tldab %s", make_byte_operand(smem, 3));
      println("\tstab %s", make_byte_operand(&long_mem, 3));
      println("\tstab %s", make_byte_operand(dmem, 3));
      println("\tldab %s", make_byte_operand(smem, 2));
      println("\tstab %s", make_byte_operand(&long_mem, 2));
      println("\tstab %s", make_byte_operand(dmem, 2));
      println("\tldab %s", make_byte_operand(smem, 1));
      println("\tstab %s", make_byte_operand(&long_mem, 1));
      println("\tstab %s", make_byte_operand(dmem, 1));
      println("\tldab %s", make_byte_operand(smem, 0));
      println("\tstab %s", make_byte_operand(&long_mem, 0));
      println("\tstab %s", make_byte_operand(dmem, 0));
    }
    IX_invalidate_mem(dmem);
    return true;
  case 2:
    if (node->retval_unused) {
      println("\tldab %s", make_byte_operand(smem, 3));
      println("\tldaa %s", make_byte_operand(smem, 2));
      push();
      println("\tldab %s", make_byte_operand(smem, 1));
      println("\tldaa %s", make_byte_operand(smem, 0));

      dmem = long_mem_operand(&dst);
      println("\tstab %s", make_byte_operand(dmem, 1));
      println("\tstaa %s", make_byte_operand(dmem, 0));
      pop();
      println("\tstab %s", make_byte_operand(dmem, 3));
      println("\tstaa %s", make_byte_operand(dmem, 2));
    } else {
      println("\tldab %s", make_byte_operand(smem, 3));
      println("\tldaa %s", make_byte_operand(smem, 2));
      println("\tstab %s", make_byte_operand(&long_mem, 3));
      println("\tstaa %s", make_byte_operand(&long_mem, 2));
      println("\tldab %s", make_byte_operand(smem, 1));
      println("\tldaa %s", make_byte_operand(smem, 0));
      println("\tstab %s", make_byte_operand(&long_mem, 1));
      println("\tstaa %s", make_byte_operand(&long_mem, 0));

      dmem = long_mem_operand(&dst);
      println("\tstab %s", make_byte_operand(dmem, 1));
      println("\tstaa %s", make_byte_operand(dmem, 0));
      println("\tldab %s", make_byte_operand(&long_mem, 3));
      println("\tldaa %s", make_byte_operand(&long_mem, 2));
      println("\tstab %s", make_byte_operand(dmem, 3));
      println("\tstaa %s", make_byte_operand(dmem, 2));
    }
    IX_invalidate_mem(dmem);
    return true;
  }
  assert(0);
}

static bool gen_long_move_imm(Node *node, uint32_t val)
{
  if (test_addr_ext(node->lhs)) {
    const MemOperand *dmem = gen_addr_ext(node->lhs);
    uint16_t hi = val >> 16;
    uint16_t lo = val;
    println("\tldx #%u", lo);
    if (!node->retval_unused) {
      println("\tstx %s", make_byte_operand(&long_mem, 2));
    }
    println("\tstx %s", make_byte_operand(dmem, 2));
    if (lo+1 == hi) {
      println("\tinx");
    } else if (lo-1 == hi) {
      println("\tdex");
    } else if (hi != lo) {
      println("\tldx #%u", hi);
    }
    if (!node->retval_unused) {
      println("\tstx %s", make_byte_operand(&long_mem, 0));
    }
    println("\tstx %s", make_byte_operand(dmem, 0));
    IX_invalidate();
    return true;
  }

  if (!node->retval_unused && !opt('O','2')) {
    return false;
  }
  if (!test_addr_ix(node->lhs)) {
    return false;
  }

  const MemOperand *dmem = gen_addr_ix(node->lhs);
  int b_val = -1;
  for (int i = 3; i >= 0; i--) {
    uint8_t imm = long_byte(val, i);

    if (node->retval_unused && imm == 0) {
      println("\tclr %s", make_byte_operand(dmem, i));
      continue;
    }

    if (imm != b_val) {
      ldab_i(imm);
      b_val = imm;
    }
    if (!node->retval_unused) {
      println("\tstab %s", make_byte_operand(&long_mem, i));
    }
    println("\tstab %s", make_byte_operand(dmem, i));
  }
  IX_invalidate_mem(dmem);
  return true;
}

bool gen_long_assign(Node *node)
{
  Node *expr = skip_empty_cast(node->rhs);

  if (expr->ty->kind != TY_LONG) {
    return false;
  }

  int64_t val;
  if (is_long_constant(node->rhs, &val)) {
    return gen_long_move_imm(node, val);
  }

  switch (expr->kind) {
  case ND_VAR:
  case ND_MEMBER:
  case ND_DEREF:
    return gen_long_move(node);
  case ND_NEG: {
    if (node->retval_unused && is_same_var(node->lhs, expr->lhs)) {
      gen_addr_to_x(node->lhs);
      println("\tjsr __neg32x");
      IX_invalidate();
      return true;
    }

    if (!opt('O','2')) {
      return false;
    }

    LongOperand src = long_operand(expr->lhs);
    LongOperand dst = long_operand(node->lhs);
    if (src.kind == LONG_OTHER || src.kind == LONG_IMM || dst.kind == LONG_OTHER) {
      return false;
    }
    if (long_ix_count2(&src, &dst) > 1) {
      return false;
    }

    gen_long_neg(&src, &dst, node->retval_unused);
    return true;
  }
  case ND_BITNOT: {
    if (node->retval_unused && is_same_var(node->lhs, expr->lhs)) {
      MemOperand *mem = gen_addr_to_ext_ix(node->lhs);
      println("\tcom %s", make_byte_operand(mem, 3));
      println("\tcom %s", make_byte_operand(mem, 2));
      println("\tcom %s", make_byte_operand(mem, 1));
      println("\tcom %s", make_byte_operand(mem, 0));
      IX_invalidate_mem(mem);
      return true;
    }

    if (!opt('O','2')) {
      return false;
    }

    LongOperand src = long_operand(expr->lhs);
    LongOperand dst = long_operand(node->lhs);
    if (src.kind == LONG_OTHER || src.kind == LONG_IMM || dst.kind == LONG_OTHER) {
      return false;
    }
    if (long_ix_count2(&src, &dst) > 1) {
      return false;
    }

    gen_long2(&src, &dst, "comb", "comb", node->retval_unused);
    return true;
  }
  case ND_SHL:
  case ND_SHR: {
    LongOperand src = long_operand(expr->lhs);
    if (is_same_var(node->lhs, expr->lhs)) {
      return gen_long_shift(expr, &src, &src, node->retval_unused);
    }
    LongOperand dst = long_operand(node->lhs);
    return gen_long_shift(expr, &src, &dst, node->retval_unused);
  }
  case ND_ADD:
  case ND_SUB:
  case ND_BITAND:
  case ND_BITOR:
  case ND_BITXOR:
    break;
  default:
    return false;
  }

  LongOperand lhs = long_operand(expr->lhs);
  LongOperand rhs = long_operand(expr->rhs);
  LongOperand dst = long_operand(node->lhs);

  if (lhs.kind == LONG_IMM || rhs.kind == LONG_IMM) {
    return false;
  }
  if (lhs.kind == LONG_OTHER || rhs.kind == LONG_OTHER || dst.kind == LONG_OTHER) {
    return false;
  }
  if (long_ix_count3(&lhs, &rhs, &dst) > 1) {
    return false;
  }

  gen_long_binop(expr->kind, &lhs, &rhs, &dst, node->retval_unused);
  return true;
}

bool gen_long_opeq(Node *node)
{
  switch (node->kind) {
  case ND_SHLEQ:
  case ND_SHREQ: {
    LongOperand lhs = long_operand(node->lhs);
    return gen_long_shift(node, &lhs, &lhs, node->retval_unused);
  }
  case ND_ADDEQ:
  case ND_SUBEQ:
  case ND_ANDEQ:
  case ND_OREQ:
  case ND_XOREQ:
    break;
  default:
    return false;
  }

  if (!opt('O','2') || node->rhs->ty->kind != TY_LONG) {
    return false;
  }

  LongOperand lhs = long_operand(node->lhs);
  LongOperand rhs = long_operand(node->rhs);

  if (rhs.kind == LONG_IMM) {
    return false;
  }
  if (lhs.kind == LONG_OTHER || rhs.kind == LONG_OTHER) {
    return false;
  }
  if (long_ix_count2(&lhs, &rhs) > 1) {
    return false;
  }

  gen_long_binop(node->kind, &lhs, &rhs, &lhs, node->retval_unused);
  return true;
}

bool gen_long_rsub(Node *lhs)
{
  LongOperand src = long_operand(lhs);

  if (src.kind == LONG_OTHER) {
    return false;
  }

  gen_long_binop(ND_SUB, &src, &long_acc, &long_acc, false);
  return true;
}
