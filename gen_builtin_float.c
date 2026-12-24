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
      println("\tandb #$80");
      return true;
    }
    gen_expr(node->args);
    println("\tclra");
    println("\tldab @long");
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
      println("\tldab #0");
      println("\trolb");
      println("\tclra");
      return true;
    }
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
      println("\tldab #0");
      println("\trolb");
      println("\tclra");
      return true;
    }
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
      println("\taslb");
      println("\trola");
      println("\tcmpa #$FF");
      println("\tldab #0");
      println("\trolb");
      println("\tclra");
      return true;
    }
    gen_expr(node->args);
      println("\tldab @long+1");
      println("\tldaa @long");
      println("\taslb");
      println("\trola");
      println("\tcmpa #$FF");
      println("\tldab #0");
      println("\trolb");
      println("\tclra");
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

  const MemOperand long_mem = {.kind = MEM_EXT, .base = "@long"};
  const MemOperand *mem = &long_mem;

  if (test_addr_ext_ix(arg)) {
    mem = gen_addr_ext_ix(arg);
  } else {
    gen_expr(arg);
  }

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
  if (mem != &long_mem) {
    if (mem->kind == MEM_IX) {
      load_x(arg->ty, mem->off);
    } else {
      ldx_mem(&(MemOperand){.kind = MEM_IMM, .base = mem->base, .off = mem->off});
      println("\tjsr __load32x");
    }
  }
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
    gen_expr(node->args);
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
    if (!is_flonum(node->args->ty)) {
      return false;
    }
    if (!is_flonum(node->args->next->ty)) {
      return false;
    }
    if (test_addr_ext_ix(node->args->next)) {
      gen_expr(node->args);
      MemOperand *mem = gen_addr_ext_ix(node->args->next);
      println("\tldab %s", make_byte_operand(mem, 0));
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
