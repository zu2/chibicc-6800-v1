#include "chibicc.h"

int gen_direct_shl_long(Node *node,int64_t val)
{
  if (node->kind != ND_SHL) {
    return 0;
  }

  if ( val == 0) {
    return 1;
  }
  if ( val >= 32 ) {
    ldx_i(0);
    println("\tstx @long+2");
    println("\tstx @long");
    IX_invalidate();
    return 1;
  }
  switch (val) {
  case 24:
    println("\tclra");
    println("\tldab @long+3");
    println("\tstab @long");
    println("\tstaa @long+3");
    println("\tstaa @long+2");
    println("\tstaa @long+1");
    return 1;
  case 16:
    println("\tldx @long+2");
    println("\tstx @long");
    ldx_i(0);
    println("\tstx @long+2");
    IX_invalidate();
    return 1;
  case 8:
    println("\tldx @long+1");
    println("\tstx @long");
    println("\tldab @long+3");
    println("\tstab @long+2");
    println("\tclr long+3");
    IX_invalidate();
    return 1;
  }
  return 0;
}

int gen_direct_shr_long(Node *node,int64_t val)
{
  Node *lhs = node->lhs;

  if (node->kind != ND_SHR)
    return 0;

  if ( val >= 32 ) {
    println("\tclra");
    if (!lhs->ty->is_unsigned) {
      println("\tasl long");
      println("\tsbca #0");
    }
    println("\tstaa @long+3");
    println("\tstaa @long+2");
    println("\tstaa @long+1");
    println("\tstaa @long");
    return 1;
  }
  switch (val) {
  case 24:
  case 16:
  case 8:
    println("\tclra");
    if (!lhs->ty->is_unsigned) {
      char *skip = new_jump_label();
      println("\ttst long");
      println("\tbpl %s",skip);
      println("\tdeca");
      println("%s:",skip);
    }
  }
  switch (val) {
  case 24:
    println("\tldab @long");
    println("\tstab @long+3");
    println("\tstaa @long+2");
    println("\tstaa @long+1");
    println("\tstaa @long");
    return 1;
  case 16:
    println("\tldx @long");
    println("\tstx @long+2");
    println("\tstaa @long+1");
    println("\tstaa @long");
    IX_invalidate();
    return 1;
  case 8:
    println("\tldx @long+1");
    println("\tstx @long+2");
    println("\tldab @long");
    println("\tstab @long+1");
    println("\tstaa @long");
    IX_invalidate();
    return 1;
  }
  return 0;
}

void gen_direct_long_addsub_imm(Node *node, int64_t val)
{
  char *opb, *opa;
  bool emitted = false;

  if (val==1 || val==-1) {
    switch (node->kind) {
    case ND_ADD: println(val==1 ? "\tjsr __inc32" : "\tjsr __dec32"); break;
    case ND_SUB: println(val==1 ? "\tjsr __dec32" : "\tjsr __inc32"); break;
    default: assert(0);
    }
    return;
  }

  if (!opt('O','2')) {
    ldx_label(long_literal_label(val));
    switch (node->kind) {
    case ND_ADD: println("\tjsr __add32x"); break;
    case ND_SUB: println("\tjsr __sub32x"); break;
    default: assert(0);
    }
    IX_invalidate();
    return;
  }

  switch (node->kind) {
  case ND_ADD: opb="addb"; opa="adca"; break;
  case ND_SUB: opb="subb"; opa="sbca"; break;
  default: assert(0);
  }

  for (int nth = 3; nth >= 0; nth--) {
    uint8_t imm = (val >> ((3-nth)*8)) & 0xFF;

    if (!emitted && imm == 0) {
      continue;
    }
    if (!emitted) {
      println("\tldab @long+%d", nth);
      println("\t%s #%u", opb, imm);
      println("\tstab @long+%d", nth);
      emitted = true;
    } else {
      println("\tldaa @long+%d", nth);
      println("\t%s #%u", opa, imm);
      println("\tstaa @long+%d", nth);
    }
  }
}

void gen_direct_long_bitop_imm(Node *node, int64_t val)
{
  char *opb;
  char *fmt;
  uint8_t keep;
  uint8_t whole;

  if (!opt('O','2')) {
    ldx_label(long_literal_label(val));
    switch (node->kind) {
    case ND_BITAND: println("\tjsr __and32x"); break;
    case ND_BITOR:  println("\tjsr __or32x");  break;
    case ND_BITXOR: println("\tjsr __xor32x"); break;
    default: assert(0);
    }
    IX_invalidate();
    return;
  }

  switch (node->kind) {
  case ND_BITAND: opb="andb"; keep=0xFF; whole=0x00; fmt="\tclr long+%d"; break;
  case ND_BITOR:  opb="orab"; keep=0x00; whole=0xFF; fmt="\tldab #$FF\n\tstab @long+%d"; break;
  case ND_BITXOR: opb="eorb"; keep=0x00; whole=0xFF; fmt="\tcom long+%d"; break;
  default: assert(0);
  }

  for (int nth = 3; nth >= 0; nth--) {
    uint8_t imm = (val >> ((3-nth)*8)) & 0xFF;

    if (imm == keep) {
      continue;
    }
    if (imm == whole) {
      println(fmt, nth);
      continue;
    }
    println("\tldab @long+%d", nth);
    println("\t%s #%u", opb, imm);
    println("\tstab @long+%d", nth);
  }
}
