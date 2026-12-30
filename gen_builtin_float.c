#include "chibicc.h"
#include <math.h>

//
// signbit(x):
//
bool builtin_signbit(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "signbit")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    double  fval;

    if (!is_flonum(node->args->ty)) {
      error_tok(node->args->tok, "a non-floating point value as an argument");
    }
    if (is_flonum_constant(node->args, &fval)) {
      println("\tclra");
      ldab_i(signbit(fval) != 0);
      return true;
    }
    if (test_addr_ext_ix(node->args)) {
      MemOperand *mem = gen_addr_ext_ix(node->args);
      println("\tclra");
      println("\tldab %s", make_byte_operand(mem, 0));
    } else {
      gen_expr(node->args);
      println("\tclra");
      println("\tldab @long");
    }
    println("\tandb #$80");
    return true;
  }
  return false;
}

//
// isnan(x):
//
bool builtin_isnan(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "isnan")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    double  fval;

    if (!is_flonum(node->args->ty)) {
      error_tok(node->args->tok, "a non-floating point value as an argument");
    }
    if (is_flonum_constant(node->args, &fval)) {
      println("\tclra");
      ldab_i(isnan(fval) != 0);
      return true;
    }
    if (test_addr_ext_ix(node->args)) {
      MemOperand *mem = gen_addr_ext_ix(node->args);
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tldaa %s", make_byte_operand(mem, 0));
      println("\taslb");
      println("\trola");
      println("\tadda #1");
      char *thru = new_label("L_thru_%d");
      println("\tbne %s", thru);
      println("\torab %s", make_byte_operand(mem, 2));
      println("\torab %s", make_byte_operand(mem, 3));
      println("\tnegb");
      println("%s:", thru);
    } else {
      gen_expr(node->args);
      println("\tldab @long+1");
      println("\tldaa @long");
      println("\taslb");
      println("\trola");
      println("\tadda #1");
      char *thru = new_label("L_thru_%d");
      println("\tbne %s", thru);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tnegb");
      println("%s:", thru);
    }
    println("\tldab #0");
    println("\trolb");
    println("\tclra");
    return true;
  }
  return false;
}

//
// isinf(x):
//
bool builtin_isinf(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "isinf")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    double  fval;

    if (!is_flonum(node->args->ty)) {
      error_tok(node->args->tok, "a non-floating point value as an argument");
    }
    if (is_flonum_constant(node->args, &fval)) {
      println("\tclra");
      ldab_i(isinf(fval) != 0);
      return true;
    }
    if (test_addr_ext_ix(node->args)) {
      MemOperand *mem = gen_addr_ext_ix(node->args);
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tldaa %s", make_byte_operand(mem, 0));
      println("\taslb");
      println("\trola");
      println("\tadda #1");
      char *thru = new_label("L_thru_%d");
      println("\tbne %s", thru);
      println("\torab %s", make_byte_operand(mem, 2));
      println("\torab %s", make_byte_operand(mem, 3));
      println("\tsubb #1");
      println("%s:", thru);
    } else {
      gen_expr(node->args);
      println("\tldab @long+1");
      println("\tldaa @long");
      println("\taslb");
      println("\trola");
      println("\tadda #1");
      char *thru = new_label("L_thru_%d");
      println("\tbne %s", thru);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tsubb #1");
      println("%s:", thru);
    }
    println("\tldab #0");
    println("\trolb");
    println("\tclra");
    return true;
  }
  return false;
}

//
// isfinite(x):
//
bool builtin_isfinite(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "isfinite")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    double  fval;

    if (!is_flonum(node->args->ty)) {
      error_tok(node->args->tok, "a non-floating point value as an argument");
    }
    if (is_flonum_constant(node->args, &fval)) {
      println("\tclra");
      ldab_i(isfinite(fval) != 0);
      return true;
    }
    if (test_addr_ext_ix(node->args)) {
      MemOperand *mem = gen_addr_ext_ix(node->args);
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tldaa %s", make_byte_operand(mem, 0));
    } else {
      gen_expr(node->args);
      println("\tldab @long+1");
      println("\tldaa @long");
    }
    println("\taslb");
    println("\trola");
    println("\tclrb");
    println("\tcmpa #$FF");
    println("\trolb");
    println("\tclra");
    return true;
  }
  return false;
}

//
// isnormal(x):
//
bool builtin_isnormal(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "isnormal")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    Node   *arg = node->args;
    double  fval;

    if (!is_flonum(arg->ty)) {
      error_tok(arg->tok, "a non-floating point value as an argument");
    }

    if (is_flonum_constant(arg, &fval)) {
      ldd_i(isnormal((float)fval) != 0);
      return true;
    }

    if (test_addr_ext_ix(arg)) {
      MemOperand *mem = gen_addr_ext_ix(arg);
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tldaa %s", make_byte_operand(mem, 0));
    } else {
      gen_expr(arg);
      println("\tldab @long+1");
      println("\tldaa @long");
    }
    println("\taslb");
    println("\trola");
    println("\tclrb");
    // exp != 0 && exp != 255
    println("\tdeca");
    println("\tcmpa #$FE");
    println("\trolb");
    println("\tclra");
    return true;
  }

  return false;
}

//
// FP_* in include/math.h
//
enum {
  TARGET_FP_INFINITE = 0,
  TARGET_FP_NAN = 1,
  TARGET_FP_ZERO = 2,
  TARGET_FP_SUBNORMAL = 3,
  TARGET_FP_NORMAL = 4,
};

static void gen_fpclassify(const MemOperand *mem)
{
  char *L1 = new_jump_label();
  char *L2 = new_jump_label();
  char *L3 = new_jump_label();

  println("\tldaa %s", make_byte_operand(mem, 1));
  println("\tldab %s", make_byte_operand(mem, 0));
  println("\tasla");
  println("\trolb");
  println("\tbeq %s", L1);
  println("\tincb");
  println("\tbeq %s", L2);
  ldab_i(TARGET_FP_NORMAL);
  println("\tbra %s", L3);

  println("%s:", L1);
  ldab_i(TARGET_FP_ZERO);
  println("%s:", L2);
  println("\toraa %s", make_byte_operand(mem, 2));
  println("\toraa %s", make_byte_operand(mem, 3));
  // FP_INFINITE + (mant != 0) or FP_ZERO + (mant != 0)
  println("\tnega");
  println("\tadcb #0");

  println("%s:", L3);
  println("\tclra");
}

//
// fpclassify(x):
//
bool builtin_fpclassify(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "fpclassify")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    Node   *arg = node->args;
    double  fval;

    if (!is_flonum(arg->ty)) {
      error_tok(arg->tok, "a non-floating point value as an argument");
    }
    if (is_flonum_constant(arg, &fval)) {
      union { float f32; uint32_t u32; } u = { fval };
      int exp = (u.u32 >> 23) & 0xff;
      uint32_t frac = u.u32 & 0x7fffff;

      switch (fpclassify((float)fval)) {
      case FP_NAN:
        ldd_i(TARGET_FP_NAN);
        break;
      case FP_INFINITE:
        ldd_i(TARGET_FP_INFINITE);
        break;
      case FP_ZERO:
        ldd_i(TARGET_FP_ZERO);
        break;
      case FP_SUBNORMAL:
        ldd_i(TARGET_FP_SUBNORMAL);
        break;
      case FP_NORMAL:
        ldd_i(TARGET_FP_NORMAL);
        break;
      default:
        unreachable();
      }
      return true;
    }
    if (test_addr_ext_ix(arg)) {
      MemOperand *mem = gen_addr_ext_ix(arg);
      gen_fpclassify(mem);
      return true;
    }
    gen_expr(arg);
    const MemOperand mem = {.kind = MEM_EXT, .base = "@long"};
    gen_fpclassify(&mem);
    return true;
  }
  return false;
}

//
// ilogbf(x):
//
bool builtin_ilogbf(Node *node)
{
  if (node->lhs->kind != ND_VAR
  || strcmp(node->lhs->var->name, "ilogbf")
  || node->lhs->var->is_static
  || !node->args || node->args->next) {
    return false;
  }

  Node *arg = node->args;
  double fval;
  if (!is_flonum(arg->ty)) {
    error_tok(arg->tok, "a non-floating point value as an argument");
  }
  if (is_flonum_constant(arg, &fval)) {
    union { float f32; uint32_t u32; } u = { fval };
    int exp = (u.u32 >> 23) & 0xff;
    uint32_t frac = u.u32 & 0x7fffff;

    if (exp == 255) {
      ldd_i(INT16_MAX);
    } else if (exp != 0) {
      ldd_i(exp - 127);
    } else if (frac == 0) {
      ldd_i(INT16_MIN);
    } else {
      exp = -126;
      while (!(frac & 0x800000)) {
        frac <<= 1;
        exp--;
      }
      ldd_i(exp);
    }
    return true;
  }
  if (!opt('O','2')) {
    return false;
  }

  if (test_addr_ext_ix(arg)) {
    MemOperand *mem = gen_addr_ext_ix(arg);
    char *slow = new_label("L_%d");
    char *end = new_label("L_%d");
    println("\tldaa %s", make_byte_operand(mem, 1));
    println("\tldab %s", make_byte_operand(mem, 0));
    println("\tasla");
    println("\trolb");
    println("\tbeq %s", slow);
    println("\tcmpb #$ff");
    println("\tbeq %s", slow);
    println("\tclra");
    println("\tsubb #127");
    println("\tsbca #0");
    println("\tbra %s", end);

    println("%s:", slow);
    if (mem->kind == MEM_IX) {
      load_x(arg->ty, mem->off);
    } else {
      ldx_mem(&(MemOperand){.kind = MEM_IMM, .base = mem->base, .off = mem->off});
      println("\tjsr __load32x");
    }
    println("\tjsr _ilogbf");
    println("%s:", end);
    IX_invalidate();
    return true;
  }
  gen_expr(arg);
  char *slow = new_label("L_%d");
  char *end = new_label("L_%d");
  println("\tldaa @long+1");
  println("\tldab @long");
  println("\tasla");
  println("\trolb");
  println("\tbeq %s", slow);
  println("\tcmpb #$ff");
  println("\tbeq %s", slow);
  println("\tclra");
  println("\tsubb #127");
  println("\tsbca #0");
  println("\tbra %s", end);

  println("%s:", slow);
  println("\tjsr _ilogbf");
  println("%s:", end);
  IX_invalidate();
  return true;
}

//
// fabsf(x):
//
bool builtin_fabsf(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "fabsf")
  && !node->lhs->var->is_static
  && node->args && !node->args->next) {
    if (!is_flonum(node->args->ty)) {
      error_tok(node->args->tok, "a non-floating point value as an argument");
    }
    Node *arg = node->args;
    if (opt('O','2') && test_addr_ext_ix(arg)) {
      MemOperand *mem = gen_addr_ext_ix(arg);
      println("\tldab %s", make_byte_operand(mem, 0));
      println("\tandb #$7f");
      println("\tstab @long");
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tstab @long+1");
      println("\tldx %s", make_byte_operand(mem, 2));
      println("\tstx @long+2");
      IX_invalidate();
      return true;
    }
    gen_expr(arg);
    println("\tldab @long");
    println("\tandb #$7f");
    println("\tstab @long");
    return true;
  }
  return false;
}

//
// copysignf(x, y):
//
bool builtin_copysignf(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "copysignf")
  && !node->lhs->var->is_static
  && node->args && node->args->next) {
    Node *x = node->args;
    Node *y = x->next;

    if (!is_flonum(x->ty)) {
      return false;
    }
    if (!is_flonum(y->ty)) {
      return false;
    }
    if (opt('O','2') && test_addr_ext_ix(x)) {
      if (test_addr_ext_ix(y)) {
        MemOperand *mem = gen_addr_ext_ix(y);
        println("\tldab %s", make_byte_operand(mem, 0));
      } else {
        gen_expr(y);
        println("\tldab @long");
      }

      MemOperand *mem = gen_addr_ext_ix(x);
      println("\tldaa %s", make_byte_operand(mem, 0));
      println("\tasla");
      println("\taslb");
      println("\trora");
      println("\tstaa @long");
      println("\tldab %s", make_byte_operand(mem, 1));
      println("\tstab @long+1");
      println("\tldx %s", make_byte_operand(mem, 2));
      println("\tstx @long+2");
      IX_invalidate();
      return true;
    }
    if (test_addr_ext_ix(y)) {
      gen_expr(x);
      MemOperand *mem = gen_addr_ext_ix(y);
      println("\tldab %s", make_byte_operand(mem, 0));
      println("\tldaa @long");
      println("\tasla");
      println("\taslb");
      println("\trora");
      println("\tstaa @long");
      return true;
    }
    if (opt('O','2')) {
      gen_expr(y);
      println("\tldab @long");
      push1();
      gen_expr(x);
      pop1();
      println("\tldaa @long");
      println("\tasla");
      println("\taslb");
      println("\trora");
      println("\tstaa @long");
      return true;
    }
  }
  return false;
}
