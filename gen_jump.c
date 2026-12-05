#include "chibicc.h"
#include <math.h>

bool is_compare(Node *node)
{
  switch (node->kind) {
  case ND_EQ:
  case ND_NE:
  case ND_LT:
  case ND_LE:
  case ND_GT:
  case ND_GE:
    return true;
  }
  return false;
}

bool is_compare_or_not(Node *node)
{
  switch (node->kind) {
  case ND_EQ:
  case ND_NE:
  case ND_LT:
  case ND_LE:
  case ND_GT:
  case ND_GE:
  case ND_NOT:
    return true;
  }
  return false;
}

bool is_boolean_result(Node *node)
{
  switch (node->kind) {
  case ND_EQ:
  case ND_NE:
  case ND_LT:
  case ND_LE:
  case ND_GT:
  case ND_GE:
  case ND_NOT:
  case ND_LOGAND:
  case ND_LOGOR:
    return true;
  }
  return false;
}

Type *is_byte(Node *node)
{
  int64_t val;

  node = skip_integral_promotion(node);

  if (is_int8(node->ty)) {
    return node->ty;
  }

  if (is_integer_constant(node, &val)) {
    if (node->ty->is_unsigned && val >= 0 && val <= 255) {
      return node->ty;
    }
    if (!node->ty->is_unsigned && val >= -128 && val <= 127) {
      return node->ty;
    }
  }
  return NULL;
}

Node *is_array_base(Node *node)
{
  if (node->kind == ND_CAST
  &&  node->ty->kind == TY_PTR
  &&  node->lhs->kind == ND_ADD)
    return node->lhs;
  return NULL;
}

bool is_global_var_with_cast(Node *node)
{
  if (node->kind == ND_CAST
  &&  node->ty->kind == TY_PTR
  &&  node->lhs->ty->kind == TY_PTR) {
    return is_global_var(node->lhs);
  }
  return is_global_var(node);
}

Node *skip_redundant_ptr_cast(Node *node)
{
  if (node->kind == ND_CAST
  &&  node->ty->kind == TY_PTR
  &&  node->lhs->ty->kind == TY_PTR) {
    return node->lhs;
  }
  return node;
}

static int isVAR(Node *node) { return node->kind == ND_VAR; }

//
// check range jump's operand
//
static bool range_operand(Node *node, Node *lhs)
{
  Node *rhs = node->rhs;

  if (lhs->kind != ND_VAR)                    return false;

  if (!is_integer_constant(rhs, NULL))        return false;
  if (!is_compatible(node->lhs->ty, rhs->ty)) return false;

  if (rhs->val < ty_min_value(lhs->ty))       return false;
  if (rhs->val > ty_max_value(lhs->ty))       return false;

  return true;
}

//
// generate range jump
//
// example:
//    if (x>=1 && x<=9) ...
//    if (x<1 || x>9) ...
//
static bool gen_range_jump_8bit(Node *node, char *label, bool jump_if_true)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;

  if (node->kind != ND_LOGAND
  &&  node->kind != ND_LOGOR) {
    return false;
  }
  if (!is_compare(lhs)) return false;
  if (!is_compare(rhs)) return false;

  Node *lhs_var = skip_integral_promotion(lhs->lhs);
  Node *rhs_var = skip_integral_promotion(rhs->lhs);

  if (lhs_var->ty->kind != TY_CHAR) return false;
  if (rhs_var->ty->kind != TY_CHAR) return false;
  if (!range_operand(lhs, lhs_var)) return false;
  if (!range_operand(rhs, rhs_var)) return false;

  if (lhs_var->var != rhs_var->var)
    return false;

  int low, high;

  if (node->kind == ND_LOGAND) {
    if (lhs->kind == ND_GT) {
      low = lhs->rhs->val + 1;
    }else if (lhs->kind == ND_GE) {
      low = lhs->rhs->val;
    }else{
      return false;
    }
    if (rhs->kind == ND_LT) {
      high = rhs->rhs->val - 1;
    }else if (rhs->kind == ND_LE) {
      high = rhs->rhs->val;
    }else{
      return false;
    }
  }
  if (node->kind == ND_LOGOR) {
    if (lhs->kind == ND_LT) {
      low = lhs->rhs->val;
    }else if (lhs->kind == ND_LE) {
      low = lhs->rhs->val + 1;
    }else{
      return false;
    }
    if (rhs->kind == ND_GT) {
      high = rhs->rhs->val;
    }else if (rhs->kind == ND_GE) {
      high = rhs->rhs->val - 1;
    }else{
      return false;
    }
  }

  if (low == ty_min_value(lhs_var->ty)) {
    if (jump_if_true) {
      return gen_jump_if_true(rhs, label);
    }else{
      return gen_jump_if_false(rhs, label);
    }
  }
  if (high == ty_max_value(lhs_var->ty)) {
    if (jump_if_true) {
      return gen_jump_if_true(lhs, label);
    }else{
      return gen_jump_if_false(lhs, label);
    }
  }

  if (low > high) return false;

  int width = high - low + 1;

  gen_expr(lhs_var);

  println("\tsubb #%d", low & 255);
  println("\tsubb #%d", width);
  if ((node->kind == ND_LOGAND) == jump_if_true) {
    println("\tjcs %s", label);
  } else {
    println("\tjcc %s", label);
  }

  return true;
}

static bool gen_range_jump_16bit(Node *node, char *label, bool jump_if_true)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;

  if (node->kind != ND_LOGAND
  &&  node->kind != ND_LOGOR) {
    return false;
  }
  if (!is_compare(lhs)) return false;
  if (!is_compare(rhs)) return false;

  Node *lhs_var = lhs->lhs;
  Node *rhs_var = rhs->lhs;

  if (!is_int16(lhs_var->ty)) return false;
  if (!is_int16(rhs_var->ty)) return false;
  if (!range_operand(lhs, lhs_var)) return false;
  if (!range_operand(rhs, rhs_var)) return false;
  if (lhs_var->var != rhs_var->var) return false;

  int32_t low, high;

  if (node->kind == ND_LOGAND) {
    if (lhs->kind == ND_GT) {
      low = lhs->rhs->val + 1;
    }else if (lhs->kind == ND_GE) {
      low = lhs->rhs->val;
    }else{
      return false;
    }
    if (rhs->kind == ND_LT) {
      high = rhs->rhs->val - 1;
    }else if (rhs->kind == ND_LE) {
      high = rhs->rhs->val;
    }else{
      return false;
    }
  }

  if (node->kind == ND_LOGOR) {
    if (lhs->kind == ND_LT) {
      low = lhs->rhs->val;
    }else if (lhs->kind == ND_LE) {
      low = lhs->rhs->val + 1;
    }else{
      return false;
    }
    if (rhs->kind == ND_GT) {
      high = rhs->rhs->val;
    }else if (rhs->kind == ND_GE) {
      high = rhs->rhs->val - 1;
    }else{
      return false;
    }
  }

  if (low == ty_min_value(lhs_var->ty)) {
    if (jump_if_true) {
      return gen_jump_if_true(rhs, label);
    }else{
      return gen_jump_if_false(rhs, label);
    }
  }
  if (high == ty_max_value(lhs_var->ty)) {
    if (jump_if_true) {
      return gen_jump_if_true(lhs, label);
    }else{
      return gen_jump_if_false(lhs, label);
    }
  }

  if (low > high) return false;

  int32_t width = high - low + 1;

  gen_expr(lhs_var);

  println("\tsubb #<%ld", (long)(low & 65535));
  println("\tsbca #>%ld", (long)(low & 65535));
  println("\tsubb #<%ld", (long)width);
  println("\tsbca #>%ld", (long)width);

  if ((node->kind == ND_LOGAND) == jump_if_true) {
    println("\tjcs %s", label);
  } else {
    println("\tjcc %s", label);
  }

  return true;
}


static bool gen_jump_if_false_8bit(Node *node, char *if_false)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;

  int64_t val;

  if (node->kind == ND_BITAND
  &&  is_integer_constant(node->rhs, &val)) {
    if ((val & ~0xFF)==0
    ||  (is_int8(node->lhs->ty) && node->lhs->ty->is_unsigned)) {
      gen_expr(lhs);
      println("\tandb #<%ld", val);
      println("\tjeq %s", if_false);
      return true;
    }
  }

  if (!is_compare(node)) {
    gen_expr(node);
    cmp_zero(node->ty);
    println("\tjeq %s", if_false);
    return true;
  }

  if ( !is_int8(lhs->ty) || !is_int8(rhs->ty) ){
    return false;
  }

  if (can_direct_8bit(rhs)) {
    if (is_integer_constant(rhs, &val)) {
      gen_expr(lhs);
      if (val == 0) {
        switch(node->kind) {
        case ND_EQ:
          println("\ttstb");
          println("\tjne %s",if_false);
          return true;
        case ND_NE:
          println("\ttstb");
          println("\tjeq %s",if_false);
          return true;
        case ND_LT:
          if (lhs->ty->is_unsigned) {
            println("; uchar <0 is always false");
            println("\tjmp %s",if_false);
          }else{
            println("\ttstb");
            println("\tjpl %s",if_false);
          }
          return true;
        case ND_GE:
          if (lhs->ty->is_unsigned) {
            println("; uchar >=0 is always true");
          }else{
            println("\ttstb");
            println("\tjmi %s",if_false);
          }
          return true;
        case ND_LE:
          if (lhs->ty->is_unsigned) {
            println("; uchar <= 0 is uchar == 0");
            println("\ttstb");
            println("\tjne %s", if_false);
          } else {
            println("; schar <= 0 is schar < 1");
            println("\tcmpb #1");
            println("\tjge %s", if_false);
          }
          return true;
        case ND_GT:
          if (lhs->ty->is_unsigned) {
            println("; uchar > 0 is uchar != 0");
            println("\ttstb");
            println("\tjeq %s", if_false);
          } else {
            println("; schar > 0 is schar >= 1");
            println("\tcmpb #1");
            println("\tjlt %s", if_false);
          }
          return true;
        }
        assert(0);
      }else{
        println("\tcmpb #%ld", val);
      }
    } else {
      gen_expr(lhs);
      gen_direct_8bit(rhs, "cmpb");
    }
  }else{
    gen_expr(lhs);
    push1();
    gen_expr(rhs);
    popa();
    println("\tcba");
  }

  switch (node->kind) {
  case ND_EQ:
    println("\tjne %s", if_false);
    break;
  case ND_NE:
    println("\tjeq %s", if_false);
    break;
  case ND_LT:
    if (lhs->ty->is_unsigned) {
      println("\tjcc %s", if_false);
    } else {
      println("\tjge %s", if_false);
    }
    break;
  case ND_GE:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_false);
    } else {
      println("\tjlt %s", if_false);
    }
    break;
  case ND_LE:
    if (lhs->ty->is_unsigned) {
      println("\tjhi %s", if_false);
    } else {
      println("\tjgt %s", if_false);
    }
    break;
  case ND_GT:
    if (lhs->ty->is_unsigned) {
      println("\tjls %s", if_false);
    } else {
      println("\tjle %s", if_false);
    }
    break;
  }
  return true;
}

static bool gen_jump_if_false_float(Node *node, char *if_false)
{
  if (node->kind == ND_FUNCALL) {
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isnan")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (!isnan(fval)) {
          println("\tjmp %s", if_false);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_false);
        println("\torab _%s+%d", base->var->name, off+2);
        println("\torab _%s+%d", base->var->name, off+3);
        println("\tjeq %s", if_false);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_false);
        println("\torab %d,x", off + 2);
        println("\torab %d,x", off + 3);
        println("\tjeq %s", if_false);
        return true;
      }
      gen_expr(arg);
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tjne %s", if_false);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tjeq %s", if_false);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isinf")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (!isinf(fval)) {
          println("\tjmp %s", if_false);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_false);
        println("\torab _%s+%d", base->var->name, off+2);
        println("\torab _%s+%d", base->var->name, off+3);
        println("\tjne %s", if_false);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_false);
        println("\torab %d,x", off + 2);
        println("\torab %d,x", off + 3);
        println("\tjne %s", if_false);
        return true;
      }
      gen_expr(arg);
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tjne %s", if_false);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tjne %s", if_false);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isfinite")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (!isfinite(fval)) {
          println("\tjmp %s", if_false);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjeq %s", if_false);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjeq %s", if_false);
        return true;
      }
      gen_expr(arg);
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tjeq %s", if_false);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "signbit")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (!signbit(fval)) {
          println("\tjmp %s", if_false);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldab _%s", base->var->name);
        } else {
          println("\tldab _%s+%d", base->var->name, off);
        }
        println("\tjpl %s", if_false);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldab %d,x", off);
        println("\tjpl %s", if_false);
        return true;
      }
      gen_expr(arg);
      println("\tldab @long");
      println("\tjpl %s", if_false);
      return true;
    }
  }

  if (is_compare(node) && is_flonum(node->lhs->ty)) {
    double  fval;
    char   *addr;

    if (is_flonum_constant(node->rhs, &fval)) {
      gen_expr(node->lhs);
      if ((node->kind == ND_EQ || node->kind == ND_NE) && fval == 0.0) {
        println("\tjsr __f32iszero");	// ±0.0: Z=1, others: Z=0
        IX_invalidate();
        if (node->kind == ND_EQ) {
          println("\tjne %s", if_false);
        } else {
          println("\tjeq %s", if_false);
        }
        return true;
      }
      ldx_IMM_STR(float_literal_label(fval));
      println("\tjsr __cmpf32x");
    }else if ((addr = is_var_addr_constant(node->rhs))) {
      gen_expr(node->lhs);
      ldx_IMM_STR(addr);
      println("\tjsr __cmpf32x");
    }else if (test_addr_x_off(node->rhs)) {
      gen_expr(node->lhs);
      cmpf32x(gen_addr_x_off(node->rhs));
    }else{
      gen_expr(node->rhs);
      pushf();
      gen_expr(node->lhs);
      println("\tjsr __cmpf32tos");
      depth -= 4;
    }
    IX_invalidate();

    char *thru = NULL;
    if (node->kind == ND_NE) {
      thru = new_label("L_thru_%d");
      println("\tbcs %s", thru);
    } else {
      println("\tjcs %s", if_false);
    }
    println("\ttstb");
    switch (node->kind) {
    case ND_EQ: println("\tjne %s", if_false); break;
    case ND_NE: println("\tjeq %s", if_false); break;
    case ND_LT: println("\tjpl %s", if_false); break;
    case ND_LE: println("\tjgt %s", if_false); break;
    case ND_GT: println("\tjle %s", if_false); break;
    case ND_GE: println("\tjmi %s", if_false); break;
    default: ;
      assert(0);
    }
    if (thru) {
      println("%s:", thru);
      IX_invalidate();
    }
    return true;
  }
  return false;
}

static bool gen_jump_if_false_long(Node *node, char *if_false)
{
  Node    *lhs = node->lhs;
  Node    *rhs = node->rhs;
  int64_t  val;

  if (!is_compare(node) || lhs->ty->kind != TY_LONG) {
    return false;
  }

  Node    *v    = NULL;
  NodeKind kind = node->kind;

  if (is_integer_constant(rhs, &val) && val == 0) {
    v = lhs;
  }else if (is_integer_constant(lhs, &val) && val == 0) {
    v = rhs;
    kind = swap_lr_condition_kind(kind);
  }
  if (v) {
    switch (kind) {
    case ND_LT:
      if (v->ty->is_unsigned) {
        println("; ulong < 0 is always false");
        if (!test_addr_x_off(v)) {
          gen_expr(v);
        }
        println("\tjmp %s", if_false);
        return true;
      }
      break;
    case ND_GE:
      if (v->ty->is_unsigned) {
        println("; ulong >= 0 is always true");
        if (!test_addr_x_off(v)) {
          gen_expr(v);
        }
        return true;
      }
      break;
    }
    if ((kind == ND_LT || kind == ND_GE) && test_addr_x_off(v)) {
      println("\tldab %d,x", gen_addr_x_off(v));
      println("\t%s %s", (kind == ND_LT)? "jpl": "jmi", if_false);
      return true;
    }
    gen_expr(v);
    switch (kind) {
    case ND_LT:
      println("\tldab @long");
      println("\tjpl %s", if_false);
      return true;
    case ND_GE:
      println("\tldab @long");
      println("\tjmi %s", if_false);
      return true;
    case ND_LE:
    case ND_GT:
      if (v->ty->is_unsigned) {
        println("\tjsr __iszero32");
      } else {
        println("\tjsr __isLEzero32");
      }
      println("\t%s %s", (kind == ND_LE)? "jne": "jeq", if_false);
      return true;
    case ND_EQ:
    case ND_NE:
      println("\tjsr __iszero32");
      println("\t%s %s", (kind == ND_EQ)? "jne": "jeq", if_false);
      return true;
    }
    assert(0);
  }

  char *op;
  char  sc[2] = "";

  switch (node->kind) {
  case ND_EQ: op="eq"; break;
  case ND_NE: op="ne"; break;
  case ND_LT: op="lt"; break;
  case ND_LE: op="le"; break;
  case ND_GT: op="gt"; break;
  case ND_GE: op="ge"; break;
  default: ;
    assert(0);
  }
  if (node->kind != ND_EQ && node->kind != ND_NE) {
    sc[0] = (lhs->ty->is_unsigned)? 'u': 's';
  }
  if (is_long_constant(rhs,&val)) {
    gen_expr(lhs);
    ldx_IMM_STR(long_literal_label(val));
    println("\tjsr __%s32%sx",op,sc);
    if (node->kind == ND_EQ || node->kind == ND_NE) {
      IX_invalidate();
    }
  }else if (test_addr_x_off(rhs)) {
    gen_expr(lhs);
    int off = gen_addr_x_off(rhs);
    if (off == 0) {
      println("\tjsr __%s32%sx",op,sc);
      if (node->kind == ND_EQ || node->kind == ND_NE) {
        IX_invalidate();
      }
    }else if (off <= 255) {
      ldab_i(off);
      println("\tjsr __%s32%sbx",op,sc);
      IX_invalidate();
    }else{
      ldd_i(off);
      println("\tjsr __%s32%sdx",op,sc);
      IX_invalidate();
    }
  }else{
    gen_expr(rhs);
    pushl();
    gen_expr(lhs);
    println("\ttsx");
    println("\tjsr __%s32%sx",op,sc);
    IX_invalidate();
    ins(4);
  }
  println("\tjeq %s", if_false);
  return true;
}

bool gen_jump_if_false(Node *node, char *if_false)
{
  int64_t val;

  node = skip_integral_promotion(node);
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;
  char *addr;
  char *if_thru = new_label("L_thru_%d");

  if (is_integer_constant(node,&val)) {
    if (val==0) {
      println("\tjmp %s",if_false);
    }
    return true;
  }
      
  if (node->kind == ND_NOT) {
    return gen_jump_if_true(lhs, if_false);
  }
  if (node->kind == ND_PRE_INCDEC
  &&  lhs->ty->kind == TY_CHAR
  &&  is_global_var(lhs)) {
    assert(rhs->val == 1 || rhs->val == -1);
    if (rhs->val == 1) {
      println("\tinc _%s", lhs->var->name);
    } else {
      println("\tdec _%s", lhs->var->name);
    }
    invalidate_EXT(lhs);
    println("\tjeq %s", if_false);
    return true;
  }
  if (node->kind == ND_PRE_INCDEC
  &&  lhs->ty->kind == TY_CHAR
  &&  test_addr_x_off(lhs)) {
    assert(rhs->val == 1 || rhs->val == -1);
    int off = gen_addr_x_off(lhs);
    if (rhs->val == 1) {
      println("\tinc %d,x", off);
    } else {
      println("\tdec %d,x", off);
    }
    println("\tjeq %s", if_false);
    return true;
  }
  if (gen_jump_if_false_float(node, if_false)) {
    return true;
  }
  if (gen_jump_if_false_long(node, if_false)) {
    return true;
  }
  if (isVAR(node) && is_byte(node)) {
    if (gen_jump_if_false_8bit(node, if_false)) {
      return true;
    }
    goto fallback;
  }

  if (is_int16_or_ptr(node->ty)) {
    if (test_expr_x(node)) {
      gen_expr_x(node);
      println("\tcpx #0");
      println("\tjeq %s", if_false);
      return true;
    }
    if (test_addr_x_off(node)) {
      int off = gen_addr_x_off(node);
      ldx_nX(off);
      println("\tcpx #0");
      println("\tjeq %s", if_false);
      return true;
    }
  }

  if (gen_range_jump_16bit(node, if_false, false))
    return true;

  if (gen_range_jump_8bit(node, if_false, false))
    return true;

  if (node->kind == ND_LOGOR) {
    if (!gen_jump_if_true(lhs, if_thru)) {
      return false;
    }
    if (!gen_jump_if_false(rhs, if_false)) {
      assert(0);
    }
    println("%s:", if_thru);
    IX_invalidate();
    return true;
  }
  if (node->kind == ND_LOGAND) {
    if (!gen_jump_if_false(lhs, if_false)) {
      return false;
    }
    if (!gen_jump_if_false(rhs, if_false)) {
      assert(0);
    }
    return true;
  }

  if (node->kind == ND_BITAND && is_int8(node->lhs->ty)) {
    if (gen_jump_if_false_8bit(node,if_false)) {
      return true;
    }
  }

  if (!is_compare(node)) {
    gen_expr(node);
    cmp_zero(node->ty);
    println("\tjeq %s", if_false);
    return true;
  }

  if ((is_uchar_or_u8num(lhs) && is_uchar_or_u8num(rhs))
  ||  (is_schar_or_s8num(lhs) && is_schar_or_s8num(rhs)) ){
    if (gen_jump_if_false_8bit(node, if_false)) {
      return true;
    }
  }

  if (!is_int16_or_ptr(lhs->ty)) {
    goto fallback;
  }
  if (!is_int16_or_ptr(rhs->ty)) {
    goto fallback;
  }

  // if (expr op 0)
  if (is_integer_constant(rhs,&val) && val==0) {
    if (test_expr_x(lhs)) {
      gen_expr_x(lhs);
      println("\tcpx #0");
      switch (node->kind) {
      case ND_EQ:
        println("\tjne %s", if_false);
        return true;
      case ND_NE:
        println("\tjeq %s", if_false);
        return true;
      case ND_LT:
        if (lhs->ty->is_unsigned) {
          println("; uint < 0 is always false");
          println("\tjmp %s", if_false);
          return true;
        }
        println("\tjpl %s", if_false);
        return true;
      case ND_GT:
        if (lhs->ty->is_unsigned) {
          println("; uint > 0 is true for any value other than zero.");
          println("\tjeq %s", if_false);
          return true;
        } else {
          println("; int>0 is !(int<0) && !(int==0)");
          println("\tjmi %s", if_false);
          println("\tjeq %s", if_false);
          return true;
        }
        break;
      case ND_GE:
        if (lhs->ty->is_unsigned) {
          println("; uint >= 0 is always true");
          return true;
        } else {
          println("\tjmi %s", if_false);
          return true;
        }
        break;
      case ND_LE:
        if (lhs->ty->is_unsigned) {
          println("; uint<=0 only when it is exactly 0");
          println("\tjne %s", if_false);
          return true;
        } else {
          println("; int<=0 is !(int==0 || int<0)");
          println("\tbeq %s", if_thru);
          println("\tjpl %s", if_false);
          println("%s:",if_thru);
          return true;
        }
        break;
      }
    } else {
      gen_expr(lhs);
      switch (node->kind) {
      case ND_EQ:
      case ND_NE:
        break;
      case ND_LT:
        if (lhs->ty->is_unsigned) {
          println("; uint < 0 is always false");
          println("\tjmp %s", if_false);
          return true;
        }
        println("\ttsta");
        break;
      case ND_GT:
        if (lhs->ty->is_unsigned) {
          println("; uint > 0 is true for any value other than zero.");
          node->kind = ND_NE;
        } else {
          println("\ttsta");
        }
        break;
      case ND_GE:
        if (lhs->ty->is_unsigned) {
          println("; uint >= 0 is always true");
          return true;
        } else {
          println("\ttsta");
        }
        break;
      case ND_LE:
        if (lhs->ty->is_unsigned) {
          println("; uint<=0 only when it is exactly 0");
          node->kind = ND_EQ;
        } else {  // int<=0  is !(int>=1)
          println("\tsubb #<1");
          println("\tsbca #>1");
          println("\tjge %s",if_false);
          return true;
        }
        break;
      }
    }
    // ↑ if (expr op 0) 
    // ↓ if (expr op const/var)
  } else if (is_integer_constant(rhs,&val)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      println("\tcpx #%ld",val);
      switch(node->kind) {
      case ND_EQ:
        println("\tjne %s", if_false);
        return true;
      case ND_NE:
        println("\tjeq %s", if_false);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if (is_integer_constant(rhs,&val)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_addr_x_off(lhs))) {
      int off = gen_addr_x_off(lhs);
      ldx_nX(off);
      println("\tcpx #%ld",val);
      switch(node->kind) {
      case ND_EQ:
        println("\tjne %s", if_false);
        return true;
      case ND_NE:
        println("\tjeq %s", if_false);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if (is_global_var_with_cast(rhs)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      cpx_EXT(skip_redundant_ptr_cast(rhs));
      switch(node->kind) {
      case ND_EQ:
        println("\tjne %s", if_false);
        return true;
      case ND_NE:
        println("\tjeq %s", if_false);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
    // ↑ rhs==const/var && EQ or NE
  } else if ((addr=is_addr_constant(rhs))
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      println("\tcpx #%s",addr);
      switch(node->kind) {
      case ND_EQ:
        println("\tjne %s", if_false);
        return true;
      case ND_NE:
        println("\tjeq %s", if_false);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if ((node->kind==ND_EQ || node->kind==ND_NE)
         && (can_addsub_local_array_addr(rhs))) {
    gen_expr(lhs);
    if (!gen_addsub_local_array_addr(rhs, "subb", "sbca")) {
      assert(0);
    }
  } else if ((node->kind==ND_EQ || node->kind==ND_NE)
         && (can_addsub_local_array_addr(lhs))) {
    gen_expr(rhs);
    if (!gen_addsub_local_array_addr(lhs, "subb", "sbca")) {
      assert(0);
    }
  } else if (can_direct(rhs)) {
    gen_expr(lhs);
    if (!gen_direct(rhs, "subb", "sbca")) {
      assert(0);
    }
  } else {
    gen_expr(rhs);
    push();
    gen_expr(lhs);
    println("\ttsx");
    IX_invalidate();
    println("\tsubb 1,x");
    println("\tsbca 0,x");
    println("\tins");
    println("\tins");
    depth -= 2;
  }
  switch (node->kind) {
  case ND_EQ:
    println("\taba");
    println("\tadca #0");
    println("\tjne %s", if_false);
    break;
  case ND_NE:
    println("\taba");
    println("\tadca #0");
    println("\tjeq %s", if_false);
    break;
  case ND_LT:
    if (lhs->ty->is_unsigned) {
      println("\tjcc %s", if_false);
    } else {
      println("\tjge %s", if_false);
    }
    break;
  case ND_GE:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_false);
    } else {
      println("\tjlt %s", if_false);
    }
    break;
  case ND_LE:
    if (lhs->ty->is_unsigned) {
      println("\tjhi %s", if_false);
      println("\tbcs %s", if_thru);
      println("\ttstb");
      println("\tjne %s", if_false);
      println("%s:", if_thru);
    } else {
      println("\tjgt %s", if_false);
      println("\tblt %s", if_thru);
      println("\ttstb");
      println("\tjne %s", if_false);
      println("%s:", if_thru);
    }
    break;
  case ND_GT:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_false);
      println("\tbhi %s", if_thru);
      println("\ttstb");
      println("\tjeq %s", if_false);
      println("%s:", if_thru);
    } else {
      println("\tjlt %s", if_false);
      println("\tbgt %s", if_thru);
      println("\ttstb");
      println("\tjeq %s", if_false);
      println("%s:", if_thru);
    }
    break;
  }
  return true;
fallback:
  gen_expr(node);
  cmp_zero(node->ty);
  println("\tjeq %s", if_false);
  return true;
}

static bool gen_jump_if_true_8bit(Node *node, char *if_true)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;
  int64_t val;

  if (node->kind == ND_BITAND
  &&  is_integer_constant(node->rhs, &val)) {
    if ((val & ~0xFF)==0
    ||  (is_int8(node->lhs->ty) && node->lhs->ty->is_unsigned)) {
      gen_expr(lhs);
      println("\tandb #<%ld", val);
      println("\tjne %s", if_true);
      return true;
    }
  }

  if (!is_compare(node)) {
    gen_expr(node);
    cmp_zero(node->ty);
    println("\tjne %s", if_true);
    return true;
  }

  if ( !is_int8(lhs->ty) || !is_int8(rhs->ty) ){
    return false;
  }

  if (can_direct_8bit(rhs)) {
    if (is_integer_constant(rhs, &val)) {
      gen_expr(lhs);
      if (val == 0) {
       switch (node->kind) {
        case ND_EQ:
          println("\ttstb");
          println("\tjeq %s", if_true);
          return true;
        case ND_NE:
          println("\ttstb");
          println("\tjne %s", if_true);
          return true;
        case ND_LT:
          if (lhs->ty->is_unsigned) {
            println("; uchar < 0 is always false");
          } else {
            println("\ttstb");
            println("\tjmi %s", if_true);
          }
          return true;
        case ND_GE:
          if (lhs->ty->is_unsigned) {
            println("; uchar >= 0 is always true");
            println("\tjmp %s", if_true);
          } else {
            println("\ttstb");
            println("\tjpl %s", if_true);
          }
          return true;
        case ND_LE:
          if (lhs->ty->is_unsigned) {
            println("; uchar <= 0 is uchar == 0");
            println("\ttstb");
            println("\tjeq %s", if_true);
          } else {
            println("; schar <= 0 is schar < 1");
            println("\tcmpb #1");
            println("\tjlt %s", if_true);
          }
          return true;
        case ND_GT:
          if (lhs->ty->is_unsigned) {
            println("; uchar > 0 is uchar != 0");
            println("\ttstb");
            println("\tjne %s", if_true);
          } else {
            println("; schar > 0 is schar >= 1");
            println("\tcmpb #1");
            println("\tjge %s", if_true);
          }
          return true;
        }
        assert(0);
      }else{
        println("\tcmpb #%ld", val);
      }
    } else {
      gen_expr(lhs);
      gen_direct_8bit(rhs, "cmpb");
    }
  }else{
    gen_expr(lhs);
    push1();
    gen_expr(rhs);
    popa();
    println("\tcba");
  }

  switch (node->kind) {
  case ND_EQ:
    println("\tjeq %s", if_true);
    break;
  case ND_NE:
    println("\tjne %s", if_true);
    break;
  case ND_LT:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_true);
    } else {
      println("\tjlt %s", if_true);
    }
    break;
  case ND_GE:
    if (lhs->ty->is_unsigned) {
      println("\tjcc %s", if_true);
    } else {
      println("\tjge %s", if_true);
    }
    break;
  case ND_LE:
    if (lhs->ty->is_unsigned) {
      println("\tjls %s", if_true);
    } else {
      println("\tjle %s", if_true);
    }
    break;
  case ND_GT:
    if (lhs->ty->is_unsigned) {
      println("\tjhi %s", if_true);
    } else {
      println("\tjgt %s", if_true);
    }
    break;
  }
  return true;
}

static bool gen_jump_if_true_float(Node *node, char *if_true)
{
  if (node->kind == ND_FUNCALL) {
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isnan")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (isnan(fval)) {
          println("\tjmp %s", if_true);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        char *thru = new_label("L_thru_%d");
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tbne %s", thru);
        println("\torab _%s+%d", base->var->name, off+2);
        println("\torab _%s+%d", base->var->name, off+3);
        println("\tjne %s", if_true);
        println("%s:", thru);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        char *thru = new_label("L_thru_%d");
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tbne %s", thru);
        println("\torab %d,x", off + 2);
        println("\torab %d,x", off + 3);
        println("\tjne %s", if_true);
        println("%s:", thru);
        return true;
      }
      gen_expr(arg);
      char *thru = new_label("L_thru_%d");
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tbne %s", thru);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tjne %s", if_true);
      println("%s:", thru);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isinf")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (isinf(fval)) {
          println("\tjmp %s", if_true);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        char *thru = new_label("L_thru_%d");
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tbne %s", thru);
        println("\torab _%s+%d", base->var->name, off+2);
        println("\torab _%s+%d", base->var->name, off+3);
        println("\tjeq %s", if_true);
        println("%s:", thru);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        char *thru = new_label("L_thru_%d");
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tbne %s", thru);
        println("\torab %d,x", off + 2);
        println("\torab %d,x", off + 3);
        println("\tjeq %s", if_true);
        println("%s:", thru);
        return true;
      }
      gen_expr(arg);
      char *thru = new_label("L_thru_%d");
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tbne %s", thru);
      println("\torab @long+2");
      println("\torab @long+3");
      println("\tjeq %s", if_true);
      println("%s:", thru);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "isfinite")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (isfinite(fval)) {
          println("\tjmp %s", if_true);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldaa _%s", base->var->name);
        } else {
          println("\tldaa _%s+%d", base->var->name, off);
        }
        println("\tldab _%s+%d", base->var->name, off+1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_true);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldaa %d,x", off);
        println("\tldab %d,x", off + 1);
        println("\taslb");
        println("\trola");
        println("\tinca");
        println("\tjne %s", if_true);
        return true;
      }
      gen_expr(arg);
      println("\tldaa @long");
      println("\tldab @long+1");
      println("\taslb");
      println("\trola");
      println("\tinca");
      println("\tjne %s", if_true);
      return true;
    }
    if (node->lhs->kind == ND_VAR
    && !strcmp(node->lhs->var->name, "signbit")
    && !node->lhs->var->is_static
    &&  node->args && !node->args->next) {
      Node   *arg = node->args;
      double  fval;

      if (!is_flonum(arg->ty)) {
        error_tok(arg->tok, "a non-floating point value as an argument");
      }
      if (is_flonum_constant(arg, &fval)) {
        if (signbit(fval)) {
          println("\tjmp %s", if_true);
        }
        return true;
      }
      Node   *base;
      int off;

      if ((base = find_addr_var(arg,&off))) {
        if (off == 0) {
          println("\tldab _%s", base->var->name);
        } else {
          println("\tldab _%s+%d", base->var->name, off);
        }
        println("\tjmi %s", if_true);
        return true;
      }
      if (test_addr_x_off(arg)) {
        int off = gen_addr_x_off(arg);
        println("\tldab %d,x", off);
        println("\tjmi %s", if_true);
        return true;
      }
      gen_expr(arg);
      println("\tldab @long");
      println("\tjmi %s", if_true);
      return true;
    }
  }

  if (is_compare(node) && is_flonum(node->lhs->ty)) {
    double  fval;
    char   *addr;

    if (is_flonum_constant(node->rhs, &fval)) {
      gen_expr(node->lhs);
      if ((node->kind == ND_EQ || node->kind == ND_NE) && fval == 0.0) {
        println("\tjsr __f32iszero");	// ±0.0: Z=1, NaN and others: Z=0
        IX_invalidate();
        if (node->kind == ND_EQ) {
          println("\tjeq %s", if_true);
        } else {
          println("\tjne %s", if_true);
        }
        return true;
      }
      ldx_IMM_STR(float_literal_label(fval));
      println("\tjsr __cmpf32x");
    }else if ((addr = is_var_addr_constant(node->rhs))) {
      gen_expr(node->lhs);
      ldx_IMM_STR(addr);
      println("\tjsr __cmpf32x");
    }else if (test_addr_x_off(node->rhs)) {
      gen_expr(node->lhs);
      cmpf32x(gen_addr_x_off(node->rhs));
    }else{
      gen_expr(node->rhs);
      pushf();
      gen_expr(node->lhs);
      println("\tjsr __cmpf32tos");
      depth -= 4;
    }
    IX_invalidate();

    char *thru = NULL;
    if (node->kind == ND_NE) {		// NaN is true only for !=
      println("\tjcs %s", if_true);
    } else {
      thru = new_label("L_thru_%d");
      println("\tbcs %s", thru);
    }
    println("\ttstb");
    switch (node->kind) {
    case ND_EQ: println("\tjeq %s", if_true); break;
    case ND_NE: println("\tjne %s", if_true); break;
    case ND_LT: println("\tjmi %s", if_true); break;
    case ND_LE: println("\tjle %s", if_true); break;
    case ND_GT: println("\tjgt %s", if_true); break;
    case ND_GE: println("\tjge %s", if_true); break;
    default: ;
      assert(0);
    }
    if (thru) {
      println("%s:", thru);
      IX_invalidate();
    }
    return true;
  }
  return false;
}

static bool gen_jump_if_true_long(Node *node, char *if_true)
{
  Node    *lhs = node->lhs;
  Node    *rhs = node->rhs;
  int64_t  val;

  if (!is_compare(node) || lhs->ty->kind != TY_LONG) {
    return false;
  }

  Node    *v    = NULL;
  NodeKind kind = node->kind;

  if (is_integer_constant(rhs, &val) && val == 0) {
    v = lhs;
  }else if (is_integer_constant(lhs, &val) && val == 0) {
    v = rhs;
    kind = swap_lr_condition_kind(kind);
  }
  if (v) {
    switch (kind) {
    case ND_LT:
      if (v->ty->is_unsigned) {
        println("; ulong < 0 is always false");
        if (!test_addr_x_off(v)) {
          gen_expr(v);
        }
        return true;
      }
      break;
    case ND_GE:
      if (v->ty->is_unsigned) {
        println("; ulong >= 0 is always true");
        if (!test_addr_x_off(v)) {
          gen_expr(v);
        }
        println("\tjmp %s", if_true);
        return true;
      }
      break;
    }
    if ((kind == ND_LT || kind == ND_GE) && test_addr_x_off(v)) {
      println("\tldab %d,x", gen_addr_x_off(v));
      println("\t%s %s", (kind == ND_LT)? "jmi": "jpl", if_true);
      return true;
    }
    gen_expr(v);
    switch (kind) {
    case ND_LT:
      println("\tldab @long");
      println("\tjmi %s", if_true);
      return true;
    case ND_GE:
      println("\tldab @long");
      println("\tjpl %s", if_true);
      return true;
    case ND_LE:
    case ND_GT:
      if (v->ty->is_unsigned) {
        println("\tjsr __iszero32");
      } else {
        println("\tjsr __isLEzero32");
      }
      println("\t%s %s", (kind == ND_LE)? "jeq": "jne", if_true);
      return true;
    case ND_EQ:
    case ND_NE:
      println("\tjsr __iszero32");
      println("\t%s %s", (kind == ND_EQ)? "jeq": "jne", if_true);
      return true;
    }
    assert(0);
  }

  char *op;
  char  sc[2] = "";

  switch (node->kind) {
  case ND_EQ: op="eq"; break;
  case ND_NE: op="ne"; break;
  case ND_LT: op="lt"; break;
  case ND_LE: op="le"; break;
  case ND_GT: op="gt"; break;
  case ND_GE: op="ge"; break;
  default: ;
    assert(0);
  }
  if (node->kind != ND_EQ && node->kind != ND_NE) {
    sc[0] = (lhs->ty->is_unsigned)? 'u': 's';
  }
  if (is_long_constant(rhs,&val)) {
    gen_expr(lhs);
    ldx_IMM_STR(long_literal_label(val));
    println("\tjsr __%s32%sx",op,sc);
    if (node->kind == ND_EQ || node->kind == ND_NE) {
      IX_invalidate();
    }
  }else if (test_addr_x_off(rhs)) {
    gen_expr(lhs);
    int off = gen_addr_x_off(rhs);
    if (off == 0) {
      println("\tjsr __%s32%sx",op,sc);
      if (node->kind == ND_EQ || node->kind == ND_NE) {
        IX_invalidate();
      }
    }else if (off <= 255) {
      ldab_i(off);
      println("\tjsr __%s32%sbx",op,sc);
      IX_invalidate();
    }else{
      ldd_i(off);
      println("\tjsr __%s32%sdx",op,sc);
      IX_invalidate();
    }
  }else{
    gen_expr(rhs);
    pushl();
    gen_expr(lhs);
    println("\ttsx");
    println("\tjsr __%s32%sx",op,sc);
    IX_invalidate();
    ins(4);
  }
  println("\tjne %s", if_true);
  return true;
}

bool gen_jump_if_true(Node *node, char *if_true)
{
  int64_t val;

  node = skip_integral_promotion(node);
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;
  char *addr;
  char *if_thru = new_label("L_thru_%d");

  if (is_integer_constant(node,&val)) {
    if (val) {
      println("\tjmp %s",if_true);
    }
    return true;
  }
  if (node->kind == ND_NOT) {
    return (gen_jump_if_false(lhs, if_true));
  }
  if (node->kind == ND_PRE_INCDEC
  &&  lhs->ty->kind == TY_CHAR
  &&  is_global_var(lhs)) {
    assert(rhs->val == 1 || rhs->val == -1);
    if (rhs->val == 1) {
      println("\tinc _%s", lhs->var->name);
    } else {
      println("\tdec _%s", lhs->var->name);
    }
    invalidate_EXT(lhs);
    println("\tjne %s", if_true);
    return true;
  }
  if (node->kind == ND_PRE_INCDEC
  &&  lhs->ty->kind == TY_CHAR
  &&  test_addr_x_off(lhs)) {
    assert(rhs->val == 1 || rhs->val == -1);
    int off = gen_addr_x_off(lhs);
    if (rhs->val == 1) {
      println("\tinc %d,x", off);
    } else {
      println("\tdec %d,x", off);
    }
    println("\tjne %s", if_true);
    return true;
  }
  if (gen_jump_if_true_float(node, if_true)) {
    return true;
  }
  if (gen_jump_if_true_long(node, if_true)) {
    return true;
  }

  if (isVAR(node) && is_byte(node)) {
    if (gen_jump_if_true_8bit(node, if_true)) {
      return true;
    }
    goto fallback;
  }

  if (is_int16_or_ptr(node->ty)) {
    if (test_expr_x(node)) {
      gen_expr_x(node);
      println("\tcpx #0");
      println("\tjne %s", if_true);
      return true;
    }
    if (test_addr_x_off(node)) {
      int off = gen_addr_x_off(node);
      ldx_nX(off);
      println("\tcpx #0");
      println("\tjne %s", if_true);
      return true;
    }
  }

  if (gen_range_jump_16bit(node, if_true, true))
    return true;

  if (gen_range_jump_8bit(node, if_true, true))
    return true;

  if (node->kind == ND_LOGOR) {
    if (!gen_jump_if_true(lhs, if_true)) {
      return false;
    }
    if (!gen_jump_if_true(rhs, if_true)) {
      assert(0);
    }
    return true;
  }
  if (node->kind == ND_LOGAND) {
    if (!gen_jump_if_false(lhs, if_thru)) {
      return false;
    }
    if (!gen_jump_if_true(rhs, if_true)) {
      assert(0);
    }
    println("%s:", if_thru);
    IX_invalidate();
    return true;
  }

  if (node->kind == ND_BITAND && is_int8(node->lhs->ty)) {
    if (gen_jump_if_true_8bit(node,if_true)) {
      return true;
    }
  }

  if (!is_compare(node)) {
    gen_expr(node);
    cmp_zero(node->ty);
    println("\tjne %s",if_true);
    return true;
  }

  if ((is_uchar_or_u8num(lhs) && is_uchar_or_u8num(rhs))
  ||  (is_schar_or_s8num(lhs) && is_schar_or_s8num(rhs)) ){
    if (gen_jump_if_true_8bit(node, if_true)) {
      return true;
    }
  }


  if (!is_int16_or_ptr(lhs->ty)) {
    goto fallback;
  }
  if (!is_int16_or_ptr(rhs->ty)) {
    goto fallback;
  }

 // if (expr op 0)
  if (is_integer_constant(rhs,&val) && val==0) {
    if (test_expr_x(lhs)) {
      gen_expr_x(lhs);
      println("\tcpx #0");
      switch (node->kind) {
      case ND_EQ:
        println("\tjeq %s", if_true);
        return true;
      case ND_NE:
        println("\tjne %s", if_true);
        return true;
      case ND_LT:
        if (lhs->ty->is_unsigned) {
          println("; uint < 0 is always false");
          return true;
        }
        println("\tjmi %s", if_true);
        return true;
      case ND_GT:
        if (lhs->ty->is_unsigned) {
          println("; uint > 0 is true for any value other than zero.");
          println("\tjne %s", if_true);
          return true;
        } else {
          println("; int>0 is !(int<0) && !(int==0)");
          println("\tbeq %s", if_thru);
          println("\tjpl %s", if_true);
          println("%s:",if_thru);
          return true;
        }
        break;
      case ND_GE:
        if (lhs->ty->is_unsigned) {
          println("; uint >= 0 is always true");
          println("\tjmp %s",if_true);
          return true;
        } else {
          println("\tjpl %s", if_true);
          return true;
        }
        break;
      case ND_LE:
        if (lhs->ty->is_unsigned) {
          println("; uint<=0 only when it is exactly 0");
          println("\tjeq %s", if_true);
          return true;
        } else {
          println("; int<=0 is !(int==0 || int<0)");
          println("\tjmi %s", if_true);
          println("\tjeq %s", if_true);
          return true;
        }
        break;
      }
    } else {
      gen_expr(lhs);
      switch (node->kind) {
      case ND_EQ:
      case ND_NE:
        break;
      case ND_LT:
        if (lhs->ty->is_unsigned) {
          println("; uint < 0 is always false");
          return true;
        }
        println("\ttsta");
        break;
      case ND_GT:
        if (lhs->ty->is_unsigned) {
          println("; uint > 0 is true for any value other than zero.");
          node->kind = ND_NE;
        } else {
          println("\ttsta");
        }
        break;
      case ND_GE:
        if (lhs->ty->is_unsigned) {
          println("; uint >= 0 is always true");
          println("\tjmp %s",if_true);
          return true;
        } else {
          println("\ttsta");
        }
        break;
      case ND_LE:
        if (lhs->ty->is_unsigned) {
          println("; uint<=0 only when it is exactly 0");
          node->kind = ND_EQ;
        } else {  // int<=0  is !(int>=1)
          println("\tsubb #<1");
          println("\tsbca #>1");
          println("\tjlt %s",if_true);
          return true;
        }
        break;
      }
    }
    // ↑ if (expr op 0) 
    // ↓ if (expr op const)
  } else if (is_integer_constant(rhs,&val)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      println("\tcpx #%ld",val);
      switch(node->kind) {
      case ND_EQ:
        println("\tjeq %s", if_true);
        return true;
      case ND_NE:
        println("\tjne %s", if_true);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if (is_integer_constant(rhs,&val)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_addr_x_off(lhs))) {
      int off = gen_addr_x_off(lhs);
      ldx_nX(off);
      println("\tcpx #%ld",val);
      switch(node->kind) {
      case ND_EQ:
        println("\tjeq %s", if_true);
        return true;
      case ND_NE:
        println("\tjne %s", if_true);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if (is_global_var_with_cast(rhs)
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      cpx_EXT(skip_redundant_ptr_cast(rhs));
      switch(node->kind) {
      case ND_EQ:
        println("\tjeq %s", if_true);
        return true;
      case ND_NE:
        println("\tjne %s", if_true);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
    // ↑ rhs==const && EQ or NE
  } else if ((addr=is_addr_constant(rhs))    // rhs == addr const
         && (node->kind==ND_EQ || node->kind==ND_NE)
         && (test_expr_x(lhs))) {
      gen_expr_x(lhs);
      println("\tcpx #%s",addr);
      switch(node->kind) {
      case ND_EQ:
        println("\tjeq %s", if_true);
        return true;
      case ND_NE:
        println("\tjne %s", if_true);
        return true;
      default: ;
        assert(0);    // It's strange to fail
      }
  } else if ((node->kind==ND_EQ || node->kind==ND_NE)
         && (can_addsub_local_array_addr(rhs))) {
    gen_expr(lhs);
    if (!gen_addsub_local_array_addr(rhs, "subb", "sbca")) {
      assert(0);
    }
  } else if ((node->kind==ND_EQ || node->kind==ND_NE)
         && (can_addsub_local_array_addr(lhs))) {
    gen_expr(rhs);
    if (!gen_addsub_local_array_addr(lhs, "subb", "sbca")) {
      assert(0);
    }
  } else if (can_direct(rhs)) {
    gen_expr(lhs);
    if (!gen_direct(rhs, "subb", "sbca")) {
      assert(0);
    }
  } else {
    gen_expr(rhs);
    push();
    gen_expr(lhs);
    println("\ttsx");
    IX_invalidate();
    println("\tsubb 1,x");
    println("\tsbca 0,x");
    println("\tins");
    println("\tins");
    depth -= 2;
  }
  switch (node->kind) {
  case ND_EQ:
    println("\taba");
    println("\tadca #0");
    println("\tjeq %s", if_true);
    break;
  case ND_NE:
    println("\taba");
    println("\tadca #0");
    println("\tjne %s", if_true);
    break;
  case ND_LT:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_true);
    } else {
      println("\tjlt %s", if_true);
    }
    break;
  case ND_GE:
    if (lhs->ty->is_unsigned) {
      println("\tjcc %s", if_true);
    } else {
      println("\tjge %s", if_true);
    }
    break;
  case ND_LE:
    if (lhs->ty->is_unsigned) {
      println("\tjcs %s", if_true);
      println("\tbhi %s", if_thru);
      println("\ttstb");
      println("\tjeq %s", if_true);
      println("%s:", if_thru);
    } else {
      println("\tjlt %s", if_true);
      println("\tbgt %s", if_thru);
      println("\ttstb");
      println("\tjeq %s", if_true);
      println("%s:", if_thru);
    }
    break;
  case ND_GT:
    if (lhs->ty->is_unsigned) {
      println("\tjhi %s", if_true);
      println("\tbcs %s", if_thru);
      println("\ttstb");
      println("\tjne %s", if_true);
      println("%s:", if_thru);
    } else {
      println("\tjgt %s", if_true);
      println("\tblt %s", if_thru);
      println("\ttstb");
      println("\tjne %s", if_true);
      println("%s:", if_thru);
    }
    break;
  }
  return true;
fallback:
  gen_expr(node);
  cmp_zero(node->ty);
  println("\tjne %s", if_true);
  return true;
}
