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
