#include "chibicc.h"

// This struct represents a variable initializer. Since initializers
// can be nested (e.g. `int x[2][2] = {{1, 2}, {3, 4}}`), this struct
// is a tree data structure.
typedef struct Initializer Initializer;
struct Initializer {
  Initializer *next;
  Type *ty;
  Token *tok;
  bool is_flexible;

  // If it's not an aggregate type and has an initializer,
  // `expr` has an initialization expression.
  Node *expr;

  // If it's an initializer for an aggregate type (e.g. array or struct),
  // `children` has initializers for its children.
  Initializer **children;

  // Only one member can be initialized for a union.
  // `mem` is used to clarify which member is initialized.
  Member *mem;

  // bulk initializer
  bool is_bulk_init;
  char *bulk_data;
  size_t bulk_size;
};

// For local variable initializer.
typedef struct InitDesg InitDesg;
struct InitDesg {
  InitDesg *next;
  int idx;
  Member *member;
  Obj *var;
};

static void array_initializer2(Token **rest, Token *tok, Initializer *init, int i);
static void struct_initializer2(Token **rest, Token *tok, Initializer *init, Member *mem);
static void initializer2(Token **rest, Token *tok, Initializer *init);

static Initializer *new_initializer(Type *ty, bool is_flexible) {
  Initializer *init = calloc(1, sizeof(Initializer));
  init->ty = ty;

  if (ty->kind == TY_ARRAY) {
    if (is_flexible && ty->size < 0) {
      init->is_flexible = true;
      return init;
    }

    init->children = calloc(ty->array_len, sizeof(Initializer *));
    for (int i = 0; i < ty->array_len; i++)
      init->children[i] = new_initializer(ty->base, false);
    return init;
  }

  if (ty->kind == TY_STRUCT || ty->kind == TY_UNION) {
    // Count the number of struct members.
    int len = 0;
    for (Member *mem = ty->members; mem; mem = mem->next)
      len++;

    init->children = calloc(len, sizeof(Initializer *));

    for (Member *mem = ty->members; mem; mem = mem->next) {
      if (is_flexible && ty->is_flexible && !mem->next) {
        Initializer *child = calloc(1, sizeof(Initializer));
        child->ty = mem->ty;
        child->is_flexible = true;
        init->children[mem->idx] = child;
      } else {
        init->children[mem->idx] = new_initializer(mem->ty, false);
      }
    }
    return init;
  }

  return init;
}

static bool is_end(Token *tok) {
  return equal(tok, "}") || (equal(tok, ",") && equal(tok->next, "}"));
}

static Token *skip_excess_element(Token *tok) {
  if (equal(tok, "{")) {
    tok = skip_excess_element(tok->next);
    return skip(tok, "}");
  }

  warn_tok(tok, "excess elements in initializer");
  assign(&tok, tok);
  return tok;
}

// string-initializer = string-literal
static void string_initializer(Token **rest, Token *tok, Initializer *init) {
  if (init->is_flexible)
    *init = *new_initializer(array_of(init->ty->base, tok->ty->array_len), false);

  int len = MIN(init->ty->array_len, tok->ty->array_len);

  if (init->ty->base->size == 1) {
    init->is_bulk_init = true;
    init->bulk_size = init->ty->array_len * init->ty->base->size;
    init->bulk_data = calloc(1, init->bulk_size);
    memcpy(init->bulk_data, tok->str, len);
    // Returning here leaves the global string uninitialized.
    // Both local and global memory are used, but it’s hard to fix.
  };

  switch (init->ty->base->size) {
  case 1: {
    char *str = tok->str;
    for (int i = 0; i < len; i++)
      init->children[i]->expr = new_num(str[i], tok);
    break;
  }
  case 2: {
    uint16_t *str = (uint16_t *)tok->str;
    for (int i = 0; i < len; i++)
      init->children[i]->expr = new_num(str[i], tok);
    break;
  }
  case 4: {
    uint32_t *str = (uint32_t *)tok->str;
    for (int i = 0; i < len; i++)
      init->children[i]->expr = new_num(str[i], tok);
    break;
  }
  default:
    unreachable();
  }

  *rest = tok->next;
}

// array-designator = "[" const-expr "]"
//
// C99 added the designated initializer to the language, which allows
// programmers to move the "cursor" of an initializer to any element.
// The syntax looks like this:
//
//   int x[10] = { 1, 2, [5]=3, 4, 5, 6, 7 };
//
// `[5]` moves the cursor to the 5th element, so the 5th element of x
// is set to 3. Initialization then continues forward in order, so
// 6th, 7th, 8th and 9th elements are initialized with 4, 5, 6 and 7,
// respectively. Unspecified elements (in this case, 3rd and 4th
// elements) are initialized with zero.
//
// Nesting is allowed, so the following initializer is valid:
//
//   int x[5][10] = { [5][8]=1, 2, 3 };
//
// It sets x[5][8], x[5][9] and x[6][0] to 1, 2 and 3, respectively.
//
// Use `.fieldname` to move the cursor for a struct initializer. E.g.
//
//   struct { int a, b, c; } x = { .c=5 };
//
// The above initializer sets x.c to 5.
static void array_designator(Token **rest, Token *tok, Type *ty, int *begin, int *end) {
  int64_t v = const_expr(&tok, tok->next);
  if (v < 0 || v >= ty->array_len)
    error_tok(tok, "array designator index exceeds array bounds");
  *begin = v;

  if (equal(tok, "...")) {
    v = const_expr(&tok, tok->next);
    if (v < 0 || v >= ty->array_len)
      error_tok(tok, "array designator index exceeds array bounds");
    *end = v;
    if (*end < *begin)
      error_tok(tok, "array designator range [%d, %d] is empty", *begin, *end);
  } else {
    *end = *begin;
  }

  *rest = skip(tok, "]");
}

// struct-designator = "." ident
static Member *struct_designator(Token **rest, Token *tok, Type *ty) {
  Token *start = tok;
  tok = skip(tok, ".");
  if (tok->kind != TK_IDENT)
    error_tok(tok, "expected a field designator");

  for (Member *mem = ty->members; mem; mem = mem->next) {
    // Anonymous struct or union member
    if ((mem->ty->kind == TY_STRUCT || mem->ty->kind == TY_UNION) && !mem->name) {
      if (get_struct_member(mem->ty, tok)) {
        *rest = start;
        return mem;
      }
      continue;
    }

    // Regular struct member
    if (mem->name->len == tok->len && !strncmp(mem->name->loc, tok->loc, tok->len)) {
      *rest = tok->next;
      return mem;
    }
  }

  error_tok(tok, "struct has no such member");
}

// designation = ("[" const-expr "]" | "." ident)* "="? initializer
static void designation(Token **rest, Token *tok, Initializer *init) {
  if (equal(tok, "[")) {
    if (init->ty->kind != TY_ARRAY)
      error_tok(tok, "array index in non-array initializer");

    int begin, end;
    array_designator(&tok, tok, init->ty, &begin, &end);

    Token *tok2;
    for (int i = begin; i <= end; i++)
      designation(&tok2, tok, init->children[i]);
    array_initializer2(rest, tok2, init, end + 1);
    return;
  }

  if (equal(tok, ".") && init->ty->kind == TY_STRUCT) {
    Member *mem = struct_designator(&tok, tok, init->ty);
    designation(&tok, tok, init->children[mem->idx]);
    init->expr = NULL;
    struct_initializer2(rest, tok, init, mem->next);
    return;
  }

  if (equal(tok, ".") && init->ty->kind == TY_UNION) {
    Member *mem = struct_designator(&tok, tok, init->ty);
    init->mem = mem;
    designation(rest, tok, init->children[mem->idx]);
    return;
  }

  if (equal(tok, "."))
    error_tok(tok, "field name not in struct or union initializer");

  if (equal(tok, "="))
    tok = tok->next;
  initializer2(rest, tok, init);
}

// An array length can be omitted if an array has an initializer
// (e.g. `int x[] = {1,2,3}`). If it's omitted, count the number
// of initializer elements.
static int count_array_init_elements(Token *tok, Type *ty) {
  Initializer *dummy = new_initializer(ty->base, true);

  int len = 0, max = 0;

  for (int i = 0; !consume_end(&tok, tok); i++) {
    if (i > 0)
      tok = skip(tok, ",");

    if (equal(tok, "[")) {
      int idx = const_expr(&tok, tok->next);
      if (equal(tok, "..."))
        idx = const_expr(&tok, tok->next);
      tok = skip(tok, "]");
      designation(&tok, tok, dummy);
      len = idx + 1;
    } else {
      initializer2(&tok, tok, dummy);
      len++;
    }

    max = MAX(max, len);
  }
  return max;
}

// array-initializer1 = "{" initializer ("," initializer)* ","? "}"
static void array_initializer1(Token **rest, Token *tok, Initializer *init) {
  tok = skip(tok, "{");

  if (init->is_flexible) {
    int len = count_array_init_elements(tok, init->ty);
    *init = *new_initializer(array_of(init->ty->base, len), false);
  }

  int idx = 0;

  for (int i = 0; !consume_end(rest, tok); i++) {
    if (i > 0)
      tok = skip(tok, ",");

    if (equal(tok, "[")) {
      int begin, end;
      array_designator(&tok, tok, init->ty, &begin, &end);

      Token *tok2;
      for (int j = begin; j <= end; j++)
        designation(&tok2, tok, init->children[j]);
      tok = tok2;

      idx = end + 1;
      continue;
    }

    if (idx < init->ty->array_len)
      initializer2(&tok, tok, init->children[idx++]);
    else
      tok = skip_excess_element(tok);
  }
}

// array-initializer2 = initializer ("," initializer)*
static void array_initializer2(Token **rest, Token *tok, Initializer *init, int i) {
  if (init->is_flexible) {
    int len = count_array_init_elements(tok, init->ty);
    *init = *new_initializer(array_of(init->ty->base, len), false);
  }

  for (; i < init->ty->array_len && !is_end(tok); i++) {
    Token *start = tok;
    if (i > 0)
      tok = skip(tok, ",");

    if (equal(tok, "[") || equal(tok, ".")) {
      *rest = start;
      return;
    }

    initializer2(&tok, tok, init->children[i]);
  }
  *rest = tok;
}

// struct-initializer1 = "{" initializer ("," initializer)* ","? "}"
static void struct_initializer1(Token **rest, Token *tok, Initializer *init) {
  tok = skip(tok, "{");

  Member *mem = init->ty->members;

  for (int i = 0; !consume_end(rest, tok); i++) {
    if (i > 0)
      tok = skip(tok, ",");

    if (equal(tok, ".")) {
      mem = struct_designator(&tok, tok, init->ty);
      designation(&tok, tok, init->children[mem->idx]);
      mem = mem->next;
      continue;
    }

    if (mem) {
      initializer2(&tok, tok, init->children[mem->idx]);
      mem = mem->next;
    } else {
      tok = skip_excess_element(tok);
    }
  }
}

// struct-initializer2 = initializer ("," initializer)*
static void struct_initializer2(Token **rest, Token *tok, Initializer *init, Member *mem) {
  for (; mem && !is_end(tok); mem = mem->next) {
    Token *start = tok;

    if (mem != init->ty->members)
      tok = skip(tok, ",");

    if (equal(tok, "[") || equal(tok, ".")) {
      *rest = start;
      return;
    }

    initializer2(&tok, tok, init->children[mem->idx]);
  }
  *rest = tok;
}

static void union_initializer(Token **rest, Token *tok, Initializer *init) {
  // Unlike structs, union initializers take only one initializer,
  // and that initializes the first union member by default.
  // You can initialize other member using a designated initializer.
  init->mem = init->ty->members;

  if (!equal(tok, "{")) {
    // A union can be initialized with another union. E.g.
    // `union T x = y;` where y is a variable of type `union T`.
    // Handle that case first.
    Node *expr = assign(rest, tok);
    add_type(expr);
    if (expr->ty->kind == TY_UNION) {
      init->expr = expr;
      return;
    }

    initializer2(rest, tok, init->children[0]);
    return;
  }
  tok = tok->next;

  for (int i = 0; !consume_end(rest, tok); i++) {
    if (i > 0)
      tok = skip(tok, ",");

    if (equal(tok, ".")) {
      Member *mem = struct_designator(&tok, tok, init->ty);
      init->mem = mem;
      designation(&tok, tok, init->children[mem->idx]);
      continue;
    }

    // A union takes only one initializer, so the rest is excess
    if (i == 0) {
      initializer2(&tok, tok, init->children[0]);
      continue;
    }

    tok = skip_excess_element(tok);
  }
}

// initializer = string-initializer | array-initializer
//             | struct-initializer | union-initializer
//             | assign
static void initializer2(Token **rest, Token *tok, Initializer *init) {
  if (init->ty->kind == TY_ARRAY && tok->kind == TK_STR) {
    string_initializer(rest, tok, init);
    return;
  }

  if (init->ty->kind == TY_ARRAY) {
    if (equal(tok, "{"))
      array_initializer1(rest, tok, init);
    else
      array_initializer2(rest, tok, init, 0);
    return;
  }

  if (init->ty->kind == TY_STRUCT) {
    if (equal(tok, "{")) {
      struct_initializer1(rest, tok, init);
      return;
    }

    // A compound literal is written straight into the parent initializer.
    if (equal(tok, "(") && is_typename(tok->next)) {
      Token *tok2;
      Type *ty2 = typename(&tok2, tok->next);
      if (equal(tok2, ")") && equal(tok2->next, "{") && is_compatible(init->ty, ty2)) {
        struct_initializer1(rest, tok2->next, init);
        return;
      }
    }

    // A struct can be initialized with another struct. E.g.
    // `struct T x = y;` where y is a variable of type `struct T`.
    // Handle that case first.
    Node *expr = assign(rest, tok);
    add_type(expr);
    if (expr->ty->kind == TY_STRUCT) {
      init->expr = expr;
      return;
    }

    struct_initializer2(rest, tok, init, init->ty->members);
    return;
  }

  if (init->ty->kind == TY_UNION) {
    union_initializer(rest, tok, init);
    return;
  }

  if (equal(tok, "{")) {
    // An initializer for a scalar variable can be surrounded by
    // braces. E.g. `int x = {3};`. Handle that case.
    initializer2(&tok, tok->next, init);
    *rest = skip(tok, "}");
    return;
  }

  init->expr = assign(rest, tok);
}

static Type *copy_struct_type(Type *ty) {
  ty = copy_type(ty);

  Member head = {};
  Member *cur = &head;
  for (Member *mem = ty->members; mem; mem = mem->next) {
    Member *m = calloc(1, sizeof(Member));
    *m = *mem;
    cur = cur->next = m;
  }

  ty->members = head.next;
  return ty;
}

static Initializer *initializer(Token **rest, Token *tok, Type *ty, Type **new_ty) {
  Initializer *init = new_initializer(ty, true);
  initializer2(rest, tok, init);

  if ((ty->kind == TY_STRUCT || ty->kind == TY_UNION) && ty->is_flexible) {
    ty = copy_struct_type(ty);

    Member *mem = ty->members;
    while (mem->next)
      mem = mem->next;
    mem->ty = init->children[mem->idx]->ty;
    ty->size += mem->ty->size;

    *new_ty = ty;
    return init;
  }

  *new_ty = init->ty;
  return init;
}

static Node *init_desg_expr(InitDesg *desg, Token *tok) {
  if (desg->var)
    return new_var_node(desg->var, tok);

  if (desg->member) {
    Node *node = new_unary(ND_MEMBER, init_desg_expr(desg->next, tok), tok);
    node->member = desg->member;
    return node;
  }

  Node *lhs = init_desg_expr(desg->next, tok);
  Node *rhs = new_num(desg->idx, tok);
  return new_unary(ND_DEREF, new_add(lhs, rhs, tok), tok);
}

static Node *create_lvar_init(Node *cur, Initializer *init, Type *ty,
                              InitDesg *desg, Token *tok, bool skip_zero) {
  // ND_BULKINIT copies to bp + var->offset, so it cannot reach a subobject.
  if (ty->kind == TY_ARRAY && init->is_bulk_init && desg->var) {
    Obj *bulk_data = new_string_literal(init->bulk_data,desg->var->ty);

    Node *node = new_node(ND_BULKINIT, tok);
    node->ty  = ty;
    node->var = desg->var;
    node->bulk_data = bulk_data;
    cur->next = new_unary(ND_EXPR_STMT, node, tok);
    return cur->next;
  }

  if (ty->kind == TY_ARRAY) {
    for (int i = 0; i < ty->array_len; i++) {
      InitDesg desg2 = {desg, i};
      cur = create_lvar_init(cur, init->children[i], ty->base, &desg2, tok, skip_zero);
    }
    return cur;
  }

  if (ty->kind == TY_STRUCT && !init->expr) {
    for (Member *mem = ty->members; mem; mem = mem->next) {
      InitDesg desg2 = {desg, 0, mem};
      cur = create_lvar_init(cur, init->children[mem->idx], mem->ty, &desg2, tok, skip_zero);
    }
    return cur;
  }

  if (ty->kind == TY_UNION && !init->expr) {
    Member *mem = init->mem ? init->mem : ty->members;
    InitDesg desg2 = {desg, 0, mem};
    return create_lvar_init(cur, init->children[mem->idx], mem->ty, &desg2, tok, skip_zero);
  }

  if (!init->expr) return cur;

  if (skip_zero && is_integer_or_ptr(ty) && is_const_expr(init->expr)
  &&  !is_flonum(init->expr->ty) && eval(init->expr) == 0) {
    return cur;
  }

  Node *lhs = init_desg_expr(desg, tok);
  Node *expr = new_binary(ND_ASSIGN, lhs, init->expr, tok);
  cur->next = new_unary(ND_EXPR_STMT, expr, tok);
  return cur->next;
}

static bool is_fully_initialized(Initializer *init, Type *ty) {
  if (init->expr)
    return true;

  switch (ty->kind) {
  case TY_ARRAY:
    for (int i = 0; i < ty->array_len; i++)
      if (!is_fully_initialized(init->children[i], ty->base))
        return false;
    return true;
  case TY_STRUCT:
    for (Member *mem = ty->members; mem; mem = mem->next)
      if (!is_fully_initialized(init->children[mem->idx], mem->ty))
        return false;
    return true;
  case TY_UNION: {
    Member *mem = init->mem ? init->mem : ty->members;
    return is_fully_initialized(init->children[mem->idx], mem->ty);
  }
  }
  return false;
}

static bool has_side_effect_init(Initializer *init, Type *ty) {
  if (init->expr)
    return has_side_effect(init->expr);

  switch (ty->kind) {
  case TY_ARRAY:
    for (int i = 0; i < ty->array_len; i++)
      if (has_side_effect_init(init->children[i], ty->base))
        return true;
    return false;
  case TY_STRUCT:
    for (Member *mem = ty->members; mem; mem = mem->next)
      if (has_side_effect_init(init->children[mem->idx], mem->ty))
        return true;
    return false;
  case TY_UNION: {
    Member *mem = init->mem ? init->mem : ty->members;
    return has_side_effect_init(init->children[mem->idx], mem->ty);
  }
  }
  return false;
}

// A variable definition with an initializer is a shorthand notation
// for a variable definition followed by assignments. This function
// generates a block of statements for an initializer. For example,
// `int x[2][2] = {{6, 7}, {8, 9}}` is converted to the following
// statements:
//
//   x[0][0] = 6;
//   x[0][1] = 7;
//   x[1][0] = 8;
//   x[1][1] = 9;
Node *lvar_initializer(Token **rest, Token *tok, Obj *var) {
  Initializer *init = initializer(rest, tok, var->ty, &var->ty);
  InitDesg desg = {NULL, 0, NULL, var};

  // Clear the whole object when an omitted initializer needs a zero value.
  bool cleared = false;
  switch(var->ty->kind){
  case TY_ARRAY:
    cleared = !init->is_bulk_init && !is_fully_initialized(init, var->ty);
    break;
  case TY_STRUCT:
  case TY_UNION:
    cleared = !is_fully_initialized(init, var->ty);
    break;
  }

  bool skip_zero = cleared && !has_side_effect_init(init, var->ty);

  Node head = {};
  Node *cur = &head;

  if (cleared) {
    Node *expr = new_unary(ND_MEMZERO, new_var_node(var, tok), tok);
    cur = cur->next = new_unary(ND_EXPR_STMT, expr, tok);
  }

  create_lvar_init(cur, init, var->ty, &desg, tok, skip_zero);

  Node *node = new_node(ND_BLOCK, tok);
  node->body = head.next;
  return node;
}

static uint64_t read_buf(char *buf, int sz) {
  uint64_t val = 0;
  for (int i = 0; i < sz; i++)
    val = (val << 8) | (unsigned char)buf[i];
  return val;
}

static void write_buf(char *buf, uint64_t val, int sz) {
  for (int i = sz - 1; i >= 0; i--) {
    buf[i] = val & 0xff;
    val >>= 8;
  }
}

static Relocation *
write_gvar_data(Relocation *cur, Initializer *init, Type *ty, char *buf, int offset) {
  if (ty->kind == TY_ARRAY) {
    int sz = ty->base->size;
    for (int i = 0; i < ty->array_len; i++)
      cur = write_gvar_data(cur, init->children[i], ty->base, buf, offset + sz * i);
    return cur;
  }

  if (ty->kind == TY_STRUCT) {
    if (init->expr)
      error_tok(init->expr->tok, "not a compile-time constant");

    for (Member *mem = ty->members; mem; mem = mem->next) {
      if (mem->is_bitfield) {
        Node *expr = init->children[mem->idx]->expr;
        if (!expr)
          continue;

        // mem->bit_offset counts from the LSB of the 16-bit packing unit.
        char *loc = buf + offset + mem->offset;
        uint64_t oldval = read_buf(loc, 2);
        // C99 6.3.1.2: a value becomes 1 if it is not 0.
        uint64_t newval = (mem->ty->kind == TY_BOOL) ? eval_bool(expr)
                                                     : eval(expr);
        uint64_t mask = (1L << mem->bit_width) - 1;
        uint64_t combined = oldval | ((newval & mask) << mem->bit_offset);
        write_buf(loc, combined, 2);
      } else {
        cur = write_gvar_data(cur, init->children[mem->idx], mem->ty, buf,
                              offset + mem->offset);
      }
    }
    return cur;
  }

  if (ty->kind == TY_UNION) {
    if (!init->mem)
      return cur;
    return write_gvar_data(cur, init->children[init->mem->idx],
                           init->mem->ty, buf, offset);
  }

  if (!init->expr)
    return cur;

  if (ty->kind == TY_FLOAT || ty->kind == TY_DOUBLE || ty->kind == TY_LDOUBLE) {
    union { float f32; uint32_t u32; } u = { eval_double(init->expr) };
    write_buf(buf+offset, u.u32, ty->size);
    return cur;
  }

  if (ty->kind == TY_BOOL) {
    write_buf(buf + offset, eval_bool(init->expr), ty->size);
    return cur;
  }

  // C11 6.7.9p11: an initializer follows the rules of a simple assignment.
  add_type(init->expr);
  if (ty->kind == TY_PTR && is_flonum(init->expr->ty))
    error_tok(init->expr->tok, "initialization of a pointer from a floating point number");
  if (ty->kind == TY_PTR && is_integer(init->expr->ty) &&
      !is_null_ptr_constant(init->expr))
    warn_tok(init->expr->tok, "initialization of a pointer from an integer");
  if (init->expr->ty->kind == TY_PTR && is_integer(ty))
    error_tok(init->expr->tok, "initialization of an integer from a pointer");

  char **label = NULL;
  uint64_t val = eval2(init->expr, &label);

  if (!label) {
    write_buf(buf + offset, val, ty->size);
    return cur;
  }

  // Only 16-bit relocations. See ztest/5048-addr-cast.c.
  if (!is_int16_or_ptr(ty))
    error_tok(init->expr->tok, "relocatable initializer requires a 16-bit object");

  Relocation *rel = calloc(1, sizeof(Relocation));
  rel->offset = offset;
  rel->label = label;
  rel->addend = val;
  cur->next = rel;
  return cur->next;
}

// Initializers for global variables are evaluated at compile-time and
// embedded to .data section. This function serializes Initializer
// objects to a flat byte array. It is a compile error if an
// initializer list contains a non-constant expression.
void gvar_initializer(Token **rest, Token *tok, Obj *var) {
  Initializer *init = initializer(rest, tok, var->ty, &var->ty);

  Relocation head = {};
  char *buf = calloc(1, var->ty->size);
  write_gvar_data(&head, init, var->ty, buf, 0);
  var->init_data = (unsigned char *)buf;
  var->rel = head.next;
}
