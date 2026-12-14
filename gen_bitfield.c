#include "chibicc.h"

static void extract_bitfield(Member *m)
{
  gen_shr(ty_uint, m->bit_offset);
  unsigned int mask = (unsigned int)(1L << m->bit_width) - 1;
  and_i(mask & 0xffff);
  if (!m->ty->is_unsigned && m->bit_width != 16) {
    char *label = new_jump_label();
    if (m->bit_width <= 8) {
      println("\tbitb #<$%04x", (int)(1L << (m->bit_width - 1)));
    } else {
      println("\tbita #<$%04x", (int)(1L << (m->bit_width - 9)));
    }
    println("\tbeq %s", label);
    if (m->bit_width <= 8) {
      if (m->bit_width != 8) {
        println("\torab #<$%04x", (~mask) & 0xffff);
      }
      println("\toraa #$ff");
    } else {
      println("\toraa #>$%04x", (~mask) & 0xffff);
    }
    println("%s:", label);
  }
  assert(m->ty->size != 4);
}

void load_bitfield(Node *node)
{
  Member *m = node->member;

  if (!m->is_bitfield) {
    assert(0);
  }
  gen_addr(node);
  load(ty_uint);
  println("; bitfield m->bit_width=%d, m->bit_offset=%d, %s, %s %d",
          m->bit_width, m->bit_offset, (m->ty->is_unsigned ? "u" : "i"),
          __FILE__, __LINE__);
  extract_bitfield(m);
  return;
}

// X points to the word. AB holds the new field value.
static void store_bitfield(Member *m)
{
  assert(m->ty->size != 4);
  and_i(((unsigned int)(1L << m->bit_width) - 1) & 0xffff);
  gen_shl(ty_uint, m->bit_offset);

  uint16_t mask = ((1L << m->bit_width) - 1) << m->bit_offset;

  println("\teorb 1,x");
  println("\teora 0,x");
  and_i(mask);
  println("\teorb 1,x");
  println("\teora 0,x");

  store_x(ty_uint, 0);
}

void assign_to_bitfield(Node *node)
{
  if (node->lhs->kind != ND_MEMBER || !node->lhs->member->is_bitfield) {
    assert(0);
  }
  gen_addr(node->lhs);
  push();
  gen_expr(node->rhs);
  popx();

  Member *m = node->lhs->member;
  println("; bitfieled m->ty->size=%d, m->bit_width=%d, "
          "m->bit_offset=%d, %s, %s %d",
          m->ty->size, m->bit_width, m->bit_offset,
          (m->ty ? (m->ty->is_unsigned ? "u" : "i") : "null"), __FILE__,
          __LINE__);
  store_bitfield(m);

  if (!node->retval_unused) {
    extract_bitfield(m);
  }
  return;
}

void post_inc_dec_bitfield(Node *node)
{
  Member *m = node->lhs->member;
  int val = node->rhs->val;
  assert(val == 1 || val == -1);

  gen_addr_to_x(node->lhs);
  load_x(ty_uint, 0);
  extract_bitfield(m);
  if (!node->retval_unused) {
    push();
  }

  if (m->ty->kind == TY_BOOL) {
    if (val == 1) {
      ldab_i(1);
    } else {
      eorb_i(1);
    }
  } else if (val == 1) {
    add_i(1);
  } else {
    sub_i(1);
  }
  store_bitfield(m);

  if (!node->retval_unused) {
    pop();
  }
}

void pre_inc_dec_bitfield(Node *node)
{
  Member *m = node->lhs->member;
  int val = node->rhs->val;
  assert(val == 1 || val == -1);

  gen_addr_to_x(node->lhs);
  load_x(ty_uint, 0);
  extract_bitfield(m);

  if (m->ty->kind == TY_BOOL) {
    if (val == 1) {
      ldab_i(1);
    } else {
      eorb_i(1);
    }
  } else if (val == 1) {
    add_i(1);
  } else {
    sub_i(1);
  }
  store_bitfield(m);

  if (!node->retval_unused) {
    extract_bitfield(m);
  }
}
