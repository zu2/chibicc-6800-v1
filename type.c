#include "chibicc.h"

Type *ty_void = &(Type){TY_VOID, 1, 1};
Type *ty_bool = &(Type){TY_BOOL, 1, 1, true};

Type *ty_char = &(Type){TY_CHAR, 1, 1};
Type *ty_short = &(Type){TY_SHORT, 2, 1};
Type *ty_int = &(Type){TY_INT, 2, 1};
Type *ty_long = &(Type){TY_LONG, 4, 1};

Type *ty_uchar = &(Type){TY_CHAR, 1, 1, true};
Type *ty_ushort = &(Type){TY_SHORT, 2, 1, true};
Type *ty_uint = &(Type){TY_INT, 2, 1, true};
Type *ty_ulong = &(Type){TY_LONG, 4, 1, true};

Type *ty_float = &(Type){TY_FLOAT, 4, 1};
Type *ty_double = &(Type){TY_DOUBLE, 4, 1};
Type *ty_ldouble = &(Type){TY_LDOUBLE, 4, 1};

static Type *new_type(TypeKind kind, int size, int align) {
  Type *ty = calloc(1, sizeof(Type));
  ty->kind = kind;
  ty->size = size;
  ty->align = 1; // align must be 1
  return ty;
}

bool is_integer(Type *ty) {
  TypeKind k = ty->kind;
  return k == TY_BOOL || k == TY_CHAR || k == TY_SHORT ||
         k == TY_INT  || k == TY_LONG || k == TY_ENUM;
}

bool is_integer_or_ptr(Type *ty) {
  TypeKind k = ty->kind;
  return k == TY_BOOL || k == TY_CHAR || k == TY_SHORT ||
         k == TY_INT  || k == TY_LONG || k == TY_ENUM  ||
         k == TY_PTR;
}

bool is_int8(Type *ty) {
  TypeKind k = ty->kind;

  return k == TY_BOOL || k == TY_CHAR;
}

bool is_int16(Type *ty) {
  TypeKind k = ty->kind;

  return k == TY_SHORT || k == TY_INT  || k == TY_ENUM;
}

bool is_int16_or_ptr(Type *ty) {
  return is_int16(ty) || ty->kind == TY_PTR;
}

bool is_int16_or_ptr_or_array(Type *ty) {
  return is_int16_or_ptr(ty) || ty->kind == TY_ARRAY;
}

bool is_flonum(Type *ty) {
  return ty->kind == TY_FLOAT || ty->kind == TY_DOUBLE ||
         ty->kind == TY_LDOUBLE;
}

bool is_numeric(Type *ty) {
  return is_integer(ty) || is_flonum(ty);
}

bool is_scalar(Type *ty) {
  return is_numeric(ty) || ty->kind == TY_PTR;
}

bool is_scalar_after_decay(Type *ty) {
  return is_scalar(ty)
      || ty->kind == TY_ARRAY
      || ty->kind == TY_FUNC
      || ty->kind == TY_VLA;
}

bool is_ptr_or_array(Type *ty) {
  return ty->kind == TY_PTR || ty->kind == TY_ARRAY || ty->kind == TY_VLA;
}

bool is_null_ptr_constant(Node *node) {
  return is_const_expr(node) && is_integer(node->ty) && eval(node) == 0;
}

bool is_bitfield(Node *node) {
  return node->kind == ND_MEMBER && node->member->is_bitfield;
}

bool is_bitfield2(Node *node, int *width) {
  switch (node->kind) {
  case ND_ASSIGN:
  case ND_PRE_INCDEC:
  case ND_POST_INCDEC:
    return is_bitfield2(node->lhs, width);
  case ND_COMMA:
  case ND_COMPLIT:
    return is_bitfield2(node->rhs, width);
  case ND_STMT_EXPR: {
    if (!node->body)
      return false;
    Node *stmt = node->body;
    while (stmt->next)
      stmt = stmt->next;
    if (stmt->kind == ND_EXPR_STMT)
      return is_bitfield2(stmt->lhs, width);
    return false;
  }
  case ND_MEMBER:
    if (!node->member->is_bitfield)
      return false;
    *width = node->member->bit_width;
    return true;
  }
  return false;
}

// add from slimcc
bool is_redundant_cast(Node *expr, Type *ty) {
  if (expr->kind != ND_CAST)
    return false;

  Type *ty2 = expr->ty;
  Type *ty3 = expr->lhs->ty;
  int sz = ty->size;
  int sz2 = ty2->size;
  int sz3 = ty3->size;

  if (is_integer(ty) && is_integer(ty2) && is_integer(ty3)) {
    if (ty3->kind == TY_BOOL)
      return true;
    if (ty2->kind == TY_BOOL)
      return false;
    if (ty->kind == TY_BOOL)
      return sz2 >= sz3;

    if (sz <= sz3)
      return sz <= sz2;
    if (sz <= sz2)
      return true;
    if (sz2 == sz3)
      return ty3->is_unsigned == ty2->is_unsigned;
    if (sz2 > sz3)
      return ty3->is_unsigned || !ty2->is_unsigned;
  }
  return false;
}


bool is_compatible(Type *t1, Type *t2) {
  if (t1 == t2)
    return true;

  if (t1->origin)
    return is_compatible(t1->origin, t2);

  if (t2->origin)
    return is_compatible(t1, t2->origin);

  if (opt_fdouble_as_float && is_flonum(t1) && is_flonum(t2))
    return true;

  if (t1->kind != t2->kind)
    return false;

  switch (t1->kind) {
  case TY_CHAR:
  case TY_SHORT:
  case TY_INT:
  case TY_LONG:
    return t1->is_unsigned == t2->is_unsigned;
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    return true;
  case TY_PTR:
    return is_compatible(t1->base, t2->base);
  case TY_FUNC: {
    if (!is_compatible(t1->return_ty, t2->return_ty))
      return false;
    if (t1->is_variadic != t2->is_variadic)
      return false;

    Type *p1 = t1->params;
    Type *p2 = t2->params;
    for (; p1 && p2; p1 = p1->next, p2 = p2->next)
      if (!is_compatible(p1, p2))
        return false;
    return p1 == NULL && p2 == NULL;
  }
  case TY_ARRAY:
    if (!is_compatible(t1->base, t2->base))
      return false;
    return t1->array_len < 0 || t2->array_len < 0 ||
           t1->array_len == t2->array_len;
  case TY_VLA:
    // The length is a run-time value, so only the element type is compared.
    return is_compatible(t1->base, t2->base);
  }
  return false;
}

Type *copy_type(Type *ty) {
  Type *ret = calloc(1, sizeof(Type));
  *ret = *ty;
  ret->origin = ty;
  return ret;
}

Type *pointer_to(Type *base) {
  Type *ty = new_type(TY_PTR, 2, 1);
  ty->base = base;
  ty->is_unsigned = true;
  return ty;
}

Type *func_type(Type *return_ty) {
  // The C spec disallows sizeof(<function type>), but
  // GCC allows that and the expression is evaluated to 1.
  Type *ty = new_type(TY_FUNC, 1, 1);
  ty->return_ty = return_ty;
  return ty;
}

Type *array_of(Type *base, int len) {
  Type *ty = new_type(TY_ARRAY, base->size * len, 1);
  ty->base = base;
  ty->array_len = len;
  ty->is_unsigned = true;
  return ty;
}

Type *vla_of(Type *base, Node *len) {
  Type *ty = new_type(TY_VLA, 2, 1);
  ty->base = base;
  ty->vla_len = len;
  ty->is_unsigned = true;
  return ty;
}

int int_rank(Type *t) {
  switch (t->kind) {
    case TY_BOOL:
    case TY_CHAR:
    case TY_SHORT:
      return 0;
    case TY_ENUM:
    case TY_INT:
      return 1;
    case TY_LONG:
      return 2;
  }
  assert(0);
}

Type *enum_type(void) {
  return new_type(TY_ENUM, 2, 1);
}

Type *struct_type(void) {
  return new_type(TY_STRUCT, 0, 1);
}

void int_promotion(Node **node) {
  Type *ty = (*node)->ty;
  int bit_width;

  if (is_bitfield2(*node, &bit_width)) {
    int int_width = ty_int->size * 8;	// byte:8bit

    if (bit_width == int_width && ty->is_unsigned) {
      *node = new_cast(*node, ty_uint);
    } else if (bit_width <= int_width) {
      *node = new_cast(*node, ty_int);
    } else {
      *node = new_cast(*node, ty);
    }
    return;
  }

  if (ty->size < ty_int->size) {
    *node = new_cast(*node, ty_int);
    return;
  }

  if (ty->size == ty_int->size && int_rank(ty) < int_rank(ty_int)) {
    if (ty->is_unsigned)
      *node = new_cast(*node, ty_uint);
    else
      *node = new_cast(*node, ty_int);
    return;
  }
}

Type *get_common_type(Type *ty1, Type *ty2) {

  // Non-NULL ty->base means ptr/array/VLA; decay all of them alike.
  if (ty1->base)
    return pointer_to(ty1->base);
  if (ty2->base)
    return pointer_to(ty2->base);

  if (ty1->kind == TY_FUNC)
    return pointer_to(ty1);
  if (ty2->kind == TY_FUNC)
    return pointer_to(ty2);

  if (ty1->kind == TY_LDOUBLE || ty2->kind == TY_LDOUBLE)
    return ty_ldouble;
  if (ty1->kind == TY_DOUBLE || ty2->kind == TY_DOUBLE)
    return ty_double;
  if (ty1->kind == TY_FLOAT || ty2->kind == TY_FLOAT)
    return ty_float;

  if (ty1->size < 2)
    ty1 = ty_int;
  else if (ty1->kind == TY_SHORT)
    ty1 = ty1->is_unsigned ? ty_uint : ty_int;
  if (ty2->size < 2)
    ty2 = ty_int;
  else if (ty2->kind == TY_SHORT)
    ty2 = ty2->is_unsigned ? ty_uint : ty_int;

  if (ty1->size != ty2->size)
    return (ty1->size < ty2->size) ? ty2 : ty1;

  if (ty2->is_unsigned)
    return ty2;
  return ty1;
}

// For many binary operators, we implicitly promote operands so that
// both operands have the same type. Any integral type smaller than
// int is always promoted to int. If the type of one operand is larger
// than the other's (e.g. "long" vs. "int"), the smaller operand will
// be promoted to match with the other.
//
// This operation is called the "usual arithmetic conversion".
void usual_arith_conv(Node **lhs, Node **rhs) {
  Type *ty = get_common_type((*lhs)->ty, (*rhs)->ty);
  *lhs = new_cast(*lhs, ty);
  *rhs = new_cast(*rhs, ty);
}

bool is_modifiable_lvalue(Node *node)
{
  switch (node->kind) {
  case ND_VLA_PTR:
    return true;
  case ND_VAR:
  case ND_DEREF:
  case ND_MEMBER:
  case ND_COMPLIT:
    break;
  default:
    return false;
  }
  switch (node->ty->kind) {
  case TY_VOID:
  case TY_FUNC:
  case TY_ARRAY:
  case TY_VLA:
    return false;
  }
  return node->ty->size >= 0;
}

void add_type(Node *node) {
  if (!node || node->ty)
    return;

  add_type(node->lhs);
  add_type(node->rhs);
  add_type(node->cond);
  add_type(node->then);
  add_type(node->els);
  add_type(node->init);
  add_type(node->inc);

  for (Node *n = node->body; n; n = n->next)
    add_type(n);
  for (Node *n = node->args; n; n = n->next)
    add_type(n);

  switch (node->kind) {
  case ND_NUM:
    node->ty = ty_int;	// TODO: LONG, CHAR
    return;
  case ND_ADD:
  case ND_SUB:
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = node->lhs->ty;
    return;
  case ND_MUL:
  case ND_DIV:
    if (!is_numeric(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_numeric(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = node->lhs->ty;
    return;
  case ND_MOD:
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = node->lhs->ty;
    return;
  case ND_BITAND:
  case ND_BITOR:
  case ND_BITXOR:
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = node->lhs->ty;
    return;
  case ND_NEG: {
    if (!is_numeric(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (is_integer(node->lhs->ty))
      int_promotion(&node->lhs);
    node->ty = node->lhs->ty;
    return;
  }
  case ND_ASSIGN:
    // check error.
    // int a[3]; a = 0;
    if (!is_modifiable_lvalue(node->lhs)) {
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    }
    // void v(void); int x; x = v();
    if (node->rhs->ty->kind == TY_VOID) {
      error_tok(node->rhs->tok, "assignment from a void value");
    }
    // char *p; p = 1;
    if (node->lhs->ty->kind == TY_PTR
    &&  is_integer(node->rhs->ty)
    && !(is_const_expr(node->rhs)
    &&  eval(node->rhs) == 0)) {
      warn_tok(node->rhs->tok, "assignment to a pointer from an integer");
    }
    // char *p; int x; x = p;
    if (node->rhs->ty->kind == TY_PTR
    &&  is_integer(node->lhs->ty)
    &&  node->lhs->ty->kind != TY_BOOL) {
      error_tok(node->rhs->tok, "assignment to an integer from a pointer");
    }
    // char *p; p = 1.0;
    if (node->lhs->ty->kind == TY_PTR
    &&  is_flonum(node->rhs->ty)) {
      error_tok(node->rhs->tok, "assignment to a pointer from a floating point number");
    }
    // char *p ; double d; d = p
    if (node->rhs->ty->kind == TY_PTR
    &&  is_flonum(node->lhs->ty)) {
      error_tok(node->rhs->tok, "assignment to a floating point number from a pointer");
    }
    if (node->rhs->ty->kind == TY_FUNC) {
      node->rhs = new_cast(node->rhs, pointer_to(node->rhs->ty));
    }
    // int f(void); void *p; p = f;
    if (node->lhs->ty->base && node->rhs->ty->base) {
      TypeKind lb = node->lhs->ty->base->kind;
      TypeKind rb = node->rhs->ty->base->kind;
      if ((lb == TY_VOID && rb == TY_FUNC)
      ||  (lb == TY_FUNC && rb == TY_VOID)) {
        warn_tok(node->rhs->tok, "assignment between a void pointer and a function pointer");
      }
    }
    if (node->lhs->ty->kind == TY_STRUCT
    ||  node->lhs->ty->kind == TY_UNION
    ||  node->rhs->ty->kind == TY_STRUCT
    ||  node->rhs->ty->kind == TY_UNION  ) {
      if (!is_compatible(node->lhs->ty, node->rhs->ty)) {
        error_tok(node->rhs->tok, "incompatible struct or union assignment");
      }
    }
    if (node->lhs->ty->kind != TY_STRUCT && node->lhs->ty->kind != TY_UNION)
      node->rhs = new_cast(node->rhs, node->lhs->ty);
    node->ty = node->lhs->ty;
    return;
  case ND_ADDEQ:
  case ND_SUBEQ:
    if (!is_modifiable_lvalue(node->lhs))
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    if (node->lhs->ty->kind == TY_PTR) {
      if (!is_integer(node->rhs->ty)) {
        error_tok(node->lhs->tok, "invalid operands");
      }
    }else if (!is_numeric(node->lhs->ty) || !is_numeric(node->rhs->ty)) {
      error_tok(node->lhs->tok, "invalid operands");
    }
#if 0
    if (is_integer(node->rhs->ty)) {
      int_promotion(&node->rhs);
    }
#else
    node->rhs = new_cast(node->rhs,
                        get_common_type(node->lhs->ty,node->rhs->ty));
#endif
    node->ty = node->lhs->ty;
    return;
  case ND_MULEQ:
  case ND_DIVEQ:
    if (!is_modifiable_lvalue(node->lhs))
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    if (!is_numeric(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_numeric(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    node->rhs = new_cast(node->rhs, get_common_type(node->lhs->ty, node->rhs->ty));
    node->ty = node->lhs->ty;
    return;
  case ND_MODEQ:
    if (!is_modifiable_lvalue(node->lhs))
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    node->rhs = new_cast(node->rhs,
                        get_common_type(node->lhs->ty,node->rhs->ty));
    node->ty = node->lhs->ty;
    return;
  case ND_ANDEQ:
  case ND_OREQ:
  case ND_XOREQ:
    if (!is_modifiable_lvalue(node->lhs))
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
#if 1
    node->rhs = new_cast(node->rhs,
                        get_common_type(node->lhs->ty,node->rhs->ty));
    node->ty = node->lhs->ty;
#else
    if (is_integer(node->rhs->ty)) {
      int_promotion(&node->rhs);
    }
    node->ty = get_common_type(node->lhs->ty,node->rhs->ty);
#endif
    return;
  case ND_SHLEQ:
  case ND_SHREQ:
    if (!is_modifiable_lvalue(node->lhs))
      error_tok(node->lhs->tok, "not a modifiable lvalue");
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    node->rhs = new_cast(node->rhs, ty_uchar);
    node->ty = node->lhs->ty;
    return;
  case ND_EQ:
  case ND_NE:
  // C99 6.3.2.1p4: a function designator becomes a pointer to function.
    if (node->lhs->ty->kind == TY_FUNC){
      node->lhs = new_cast(node->lhs, pointer_to(node->lhs->ty));
    }
    if (node->rhs->ty->kind == TY_FUNC){
      node->rhs = new_cast(node->rhs, pointer_to(node->rhs->ty));
    }
    if (is_numeric(node->lhs->ty) && is_numeric(node->rhs->ty)) {
      usual_arith_conv(&node->lhs, &node->rhs);
      node->ty = ty_int;
      return;
    }
    if (is_ptr_or_array(node->lhs->ty)
    &&  is_ptr_or_array(node->rhs->ty)) {
      usual_arith_conv(&node->lhs, &node->rhs);
      node->ty = ty_int;
      return;
    }
    if (is_ptr_or_array(node->lhs->ty)
    && !is_null_ptr_constant(node->rhs)) {
      warn_tok(node->rhs->tok, "invalid operand (expected pointer or 0)");
    }
    if (is_ptr_or_array(node->rhs->ty)
    && !is_null_ptr_constant(node->lhs)) {
      warn_tok(node->lhs->tok, "invalid operand (expected pointer or 0)");
    }
    if (node->lhs->ty->kind == TY_VOID
    ||  node->rhs->ty->kind == TY_VOID) {
      error_tok(node->tok, "invalid operand");
    }
    if (node->lhs->ty->kind == TY_STRUCT
    ||  node->lhs->ty->kind == TY_UNION) {
      error_tok(node->lhs->tok, "invalid operand");
    }
    if (node->rhs->ty->kind == TY_STRUCT
    ||  node->rhs->ty->kind == TY_UNION) {
      error_tok(node->rhs->tok, "invalid operand");
    }
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = ty_int;
    return;
  case ND_LT:
  case ND_LE:
  case ND_GT:
  case ND_GE:
    if (is_numeric(node->lhs->ty)
    &&  is_numeric(node->rhs->ty)) {
      usual_arith_conv(&node->lhs, &node->rhs);
      node->ty = ty_int;
      return;
    }
    if (!is_ptr_or_array(node->lhs->ty)) {
      error_tok(node->lhs->tok, "invalid operand");
    }
    if (!is_ptr_or_array(node->rhs->ty)) {
      error_tok(node->rhs->tok, "invalid operand");
    }
    usual_arith_conv(&node->lhs, &node->rhs);
    node->ty = ty_int;
    return;
  case ND_NOT:
    if (!is_scalar_after_decay(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    node->ty = ty_int;
    return;
  case ND_LOGOR:
  case ND_LOGAND:
    if (!is_scalar_after_decay(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_scalar_after_decay(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    node->ty = ty_int;
    return;
  case ND_BITNOT:
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    int_promotion(&node->lhs);
    node->ty = node->lhs->ty;
    return;
  case ND_SHL:
  case ND_SHR:
    if (!is_integer(node->lhs->ty))
      error_tok(node->lhs->tok, "invalid operand");
    if (!is_integer(node->rhs->ty))
      error_tok(node->rhs->tok, "invalid operand");
    int_promotion(&node->lhs);
    node->rhs = new_cast(node->rhs, ty_uchar);
    node->ty = node->lhs->ty;
    return;
  case ND_VAR:
  case ND_VLA_PTR:
    node->ty = node->var->ty;
    return;
  case ND_COND:
    if (node->then->ty->kind == TY_FUNC){
      node->then = new_cast(node->then, pointer_to(node->then->ty));
    }
    if (node->els->ty->kind == TY_FUNC){
      node->els = new_cast(node->els, pointer_to(node->els->ty));
    }
    if (node->then->ty->kind == TY_VOID && node->els->ty->kind == TY_VOID) {
      node->ty = ty_void;
      return;
    }
    if (is_numeric(node->then->ty) && is_numeric(node->els->ty)) {
      usual_arith_conv(&node->then, &node->els);
      node->ty = node->then->ty;
      return;
    }
    if (is_ptr_or_array(node->then->ty) && is_ptr_or_array(node->els->ty)) {
      usual_arith_conv(&node->then, &node->els);
      node->ty = node->then->ty;
      return;
    }
    if (is_ptr_or_array(node->then->ty) && is_null_ptr_constant(node->els)) {
      usual_arith_conv(&node->then, &node->els);
      node->ty = node->then->ty;
      return;
    }
    if (is_ptr_or_array(node->els->ty) && is_null_ptr_constant(node->then)) {
      usual_arith_conv(&node->then, &node->els);
      node->ty = node->els->ty;
      return;
    }
    if (node->then->ty->kind == TY_STRUCT && is_compatible(node->then->ty, node->els->ty)) {
      node->ty = node->then->ty;
      return;
    }
    if (node->then->ty->kind == TY_UNION && is_compatible(node->then->ty, node->els->ty)) {
      node->ty = node->then->ty;
      return;
    }
    error_tok(node->tok, "invalid operand in conditional expression");
    //
  case ND_FUNCALL:
    node->ty = node->func_ty->return_ty;
    return;
  case ND_COMMA:
  case ND_COMPLIT:
    node->ty = node->rhs->ty;
    return;
  case ND_MEMBER:
    node->ty = node->member->ty;
    return;
  case ND_ADDR: {
    if (node->lhs->kind == ND_COMMA)
      error_tok(node->lhs->tok, "not an lvalue");
    Type *ty = node->lhs->ty;
    if (ty->kind == TY_ARRAY)
      node->ty = pointer_to(ty->base);
    else
      node->ty = pointer_to(ty);
    return;
  }
  case ND_DEREF:
    if (!node->lhs->ty->base)
      error_tok(node->lhs->tok, "invalid pointer dereference");
    if (node->lhs->ty->base->kind == TY_VOID)
      error_tok(node->lhs->tok, "dereferencing a void pointer");

    node->ty = node->lhs->ty->base;
    return;
  case ND_STMT_EXPR:
    if (node->body) {
      Node *stmt = node->body;
      while (stmt->next)
        stmt = stmt->next;
      if (stmt->kind == ND_EXPR_STMT) {
        node->ty = stmt->lhs->ty;
        return;
      }
    }
    error_tok(node->tok, "statement expression returning void is not supported");
    return;
  case ND_LABEL_VAL:
    node->ty = pointer_to(ty_void);
    return;
  case ND_CAS:
    add_type(node->cas_addr);
    add_type(node->cas_old);
    add_type(node->cas_new);
    node->ty = ty_bool;

    if (node->cas_addr->ty->kind != TY_PTR)
      error_tok(node->cas_addr->tok, "pointer expected");
    if (node->cas_old->ty->kind != TY_PTR)
      error_tok(node->cas_old->tok, "pointer expected");
    return;
  case ND_EXCH:
    if (node->lhs->ty->kind != TY_PTR)
      error_tok(node->cas_addr->tok, "pointer expected");
    node->ty = node->lhs->ty->base;
    return;
  }
}
