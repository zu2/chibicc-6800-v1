#include "chibicc.h"

int gen_direct_shl_long(Node *node, int64_t val)
{
  if (node->kind != ND_SHL) return 0;

  if (val == 0) return 1;

  if (val >= 32) {
    ldx_i(0);
    println("\tstx @long+2");
    println("\tstx @long");
    return 1;
  }

  switch (val) {
  case 8:
    println("\tldx @long+1");
    println("\tstx @long");
    println("\tldab @long+3");
    println("\tstab @long+2");
    println("\tclr long+3");
    IX_invalidate();
    return 1;
  case 16:
    println("\tldx @long+2");
    println("\tstx @long");
    IX_invalidate();
    ldx_i(0);
    println("\tstx @long+2");
    return 1;
  case 24:
    println("\tldab @long+3");
    println("\tstab @long");
    println("\tclra");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    return 1;
  }

  if (!opt('O','2')) return 0;

  switch (val) {
  case 7:
    println("\tldaa @long");
    println("\tlsra");
    println("\tldaa @long+1");
    println("\trora");
    println("\tstaa @long");
    println("\tldaa @long+2");
    println("\trora");
    println("\tstaa @long+1");
    println("\tldaa @long+3");
    println("\trora");
    println("\tstaa @long+2");
    println("\tldaa #0");
    println("\trora");
    println("\tstaa @long+3");
    return 1;
  case 9:
    println("\tldab @long+3");
    println("\taslb");
    println("\tldaa @long+2");
    println("\trola");
    println("\tstab @long+2");
    println("\tldab @long+1");
    println("\trolb");
    println("\tstaa @long+1");
    println("\tstab @long");
    println("\tclr long+3");
    return 1;
  case 15:
    println("\tldaa @long+1");
    println("\tlsra");
    println("\tldaa @long+2");
    println("\trora");
    println("\tstaa @long");
    println("\tldaa @long+3");
    println("\trora");
    println("\tstaa @long+1");
    println("\tldaa #0");
    println("\tstaa @long+3");
    println("\trora");
    println("\tstaa @long+2");
    return 1;
  case 17:
    println("\tldab @long+3");
    println("\taslb");
    println("\tldaa @long+2");
    println("\trola");
    println("\tstaa @long");
    println("\tstab @long+1");
    println("\tclra");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    return 1;
  case 23:
    println("\tldaa @long+2");
    println("\tlsra");
    println("\tldaa @long+3");
    println("\trora");
    println("\tstaa @long");
    println("\tldaa #0");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    println("\trora");
    println("\tstaa @long+1");
    return 1;
  case 25:
    println("\tldab @long+3");
    println("\taslb");
    println("\tstab @long");
    println("\tclra");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    return 1;
  }

  return 0;
}

static int gen_direct_shru_long(int64_t val)
{
  if (val >= 32) {
    println("\tclra");
    println("\tstaa @long");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    return 1;
  }

  switch (val) {
  case 8:
    println("\tclra");
    println("\tldx @long+1");
    println("\tstx @long+2");
    println("\tldab @long");
    println("\tstab @long+1");
    println("\tstaa @long");
    IX_invalidate();
    return 1;
  case 16:
    println("\tldx @long");
    println("\tstx @long+2");
    IX_invalidate();
    ldx_i(0);
    println("\tstx @long");
    return 1;
  case 24:
    println("\tclra");
    println("\tldab @long");
    println("\tstab @long+3");
    println("\tstaa @long");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    return 1;
  }

  if (!opt('O','2')) return 0;

  switch (val) {
  case 7:
    println("\tldaa @long+3");
    println("\tasla");
    println("\tldaa @long+2");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa @long+1");
    println("\trola");
    println("\tstaa @long+2");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+1");
    println("\tldaa #0");
    println("\trola");
    println("\tstaa @long");
    return 1;
  case 9:
    println("\tldaa @long");
    println("\tlsra");
    println("\tldab @long+1");
    println("\trorb");
    println("\tstaa @long+1");
    println("\tldaa @long+2");
    println("\trora");
    println("\tstab @long+2");
    println("\tstaa @long+3");
    println("\tclra");
    println("\tstaa @long");
    return 1;
  case 15:
    println("\tldaa @long+2");
    println("\tasla");
    println("\tldaa @long+1");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+2");
    println("\tldaa #0");
    println("\tstaa @long");
    println("\trola");
    println("\tstaa @long+1");
    return 1;
  case 17:
    println("\tldaa @long");
    println("\tlsra");
    println("\tldab @long+1");
    println("\trorb");
    println("\tstaa @long+2");
    println("\tstab @long+3");
    println("\tclra");
    println("\tstaa @long");
    println("\tstaa @long+1");
    return 1;
  case 23:
    println("\tldaa @long+1");
    println("\tasla");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa #0");
    println("\tstaa @long+1");
    println("\tstaa @long");
    println("\trola");
    println("\tstaa @long+2");
    return 1;
  case 25:
    println("\tldaa @long");
    println("\tlsra");
    println("\tstaa @long+3");
    println("\tclra");
    println("\tstaa @long");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    return 1;
  }

  return 0;
}

static int gen_direct_shrs_long(int64_t val)
{
  if (val >= 32) {
    println("\tclra");
    println("\tasl long");
    println("\tsbca #0");
    println("\tstaa @long");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    println("\tstaa @long+3");
    return 1;
  }

  switch (val) {
  case 8:
    println("\tldx @long+1");
    println("\tstx @long+2");
    println("\tldab @long");
    println("\tstab @long+1");
    println("\taslb");
    println("\tldab #0");
    println("\tsbcb #0");
    println("\tstab @long");
    IX_invalidate();
    return 1;
  case 16:
    println("\tldaa @long");
    println("\tasla");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tldx @long");
    println("\tstx @long+2");
    println("\tstaa @long");
    println("\tstaa @long+1");
    IX_invalidate();
    return 1;
  case 24:
    println("\tldab @long");
    println("\tstab @long+3");
    println("\taslb");
    println("\tldab #0");
    println("\tsbcb #0");
    println("\tstab @long");
    println("\tstab @long+1");
    println("\tstab @long+2");
    return 1;
  }

  if (!opt('O','2')) return 0;

  switch (val) {
  case 7:
    println("\tldaa @long+3");
    println("\tasla");
    println("\tldaa @long+2");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa @long+1");
    println("\trola");
    println("\tstaa @long+2");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+1");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long");
    return 1;
  case 9:
    println("\tldaa @long");
    println("\tasra");
    println("\tldab @long+1");
    println("\trorb");
    println("\tstaa @long+1");
    println("\tldaa @long+2");
    println("\trora");
    println("\tstab @long+2");
    println("\tstaa @long+3");
    println("\tldaa @long");
    println("\tasla");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long");
    return 1;
  case 15:
    println("\tldaa @long+2");
    println("\tasla");
    println("\tldaa @long+1");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+2");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long+1");
    println("\tstaa @long");
    return 1;
  case 17:
    println("\tldaa @long");
    println("\tasra");
    println("\tldab @long+1");
    println("\trorb");
    println("\tstaa @long+2");
    println("\tstab @long+3");
    println("\tasla");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long");
    println("\tstaa @long+1");
    return 1;
  case 23:
    println("\tldaa @long+1");
    println("\tasla");
    println("\tldaa @long");
    println("\trola");
    println("\tstaa @long+3");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long+2");
    println("\tstaa @long+1");
    println("\tstaa @long");
    return 1;
  case 25:
    println("\tldaa @long");
    println("\tasra");
    println("\tstaa @long+3");
    println("\tasla");
    println("\tldaa #0");
    println("\tsbca #0");
    println("\tstaa @long");
    println("\tstaa @long+1");
    println("\tstaa @long+2");
    return 1;
  }

  return 0;
}

int gen_direct_shr_long(Node *node, int64_t val)
{
  if (node->kind != ND_SHR) return 0;

  if (node->lhs->ty->is_unsigned) {
    return gen_direct_shru_long(val);
  }

  return gen_direct_shrs_long(val);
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
    // IX_invalidate();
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
    // IX_invalidate();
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
