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

static void string_initializer(Token *tok, Initializer *init) {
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
}

// Syntax tree before destination type resolution.
typedef struct InitItem InitItem;
typedef struct Designator Designator;
typedef enum {
  INIT_EXPR,
  INIT_LIST,
  INIT_STRING,
  INIT_COMPOUND,
} InitKind;
struct InitSyntax {
  InitKind kind;
  Token *tok;
  Node *expr;
  InitItem *items;
  Type *literal_ty;
};
struct InitItem {
  InitItem *next;
  Designator *designators;
  InitSyntax *value;
};
struct Designator {
  Designator *next;
  Token *tok;
  Token *name;
  int64_t begin, end;
};

static InitSyntax *parse_initializer(Token **rest, Token *tok);

static Designator *parse_designators(Token **rest, Token *tok) {
  Designator head = {};
  Designator *cur = &head;
  while (equal(tok, ".") || equal(tok, "[")) {
    Designator *d = calloc(1, sizeof(Designator));
    d->tok = tok;
    if (equal(tok, ".")) {
      tok = tok->next;
      if (tok->kind != TK_IDENT)
        error_tok(tok, "expected a field designator");
      d->name = tok;
      tok = tok->next;
    } else {
      d->begin = const_expr(&tok, tok->next);
      d->end = d->begin;
      if (consume(&tok, tok, "..."))
        d->end = const_expr(&tok, tok);
      tok = skip(tok, "]");
    }
    cur = cur->next = d;
  }
  if (head.next)
    consume(&tok, tok, "=");
  *rest = tok;
  return head.next;
}

static InitItem *parse_initializer_list(Token **rest, Token *tok) {
  InitItem head = {};
  InitItem *cur = &head;
  tok = skip(tok, "{");
  while (!consume_end(rest, tok)) {
    if (cur != &head)
      tok = skip(tok, ",");
    InitItem *item = calloc(1, sizeof(InitItem));
    item->designators = parse_designators(&tok, tok);
    item->value = parse_initializer(&tok, tok);
    cur = cur->next = item;
  }
  return head.next;
}

static bool initializer_end(Token *tok) {
  return equal(tok, ",") || equal(tok, "}") || equal(tok, ";");
}

static Token *after_group(Token *tok, char *open, char *close) {
  int depth = 0;
  for (; tok->kind != TK_EOF; tok = tok->next) {
    if (equal(tok, open))
      depth++;
    else if (equal(tok, close) && --depth == 0)
      return tok->next;
  }
  return NULL;
}

static bool is_bare_compound_literal(Token *tok) {
  if (!equal(tok, "(") || !is_typename(tok->next))
    return false;
  tok = after_group(tok, "(",")");
  if (!tok || !equal(tok, "{"))
    return false;
  tok = after_group(tok, "{","}");
  return tok && initializer_end(tok);
}

static InitSyntax *parse_initializer(Token **rest, Token *tok) {
  InitSyntax *init = calloc(1, sizeof(InitSyntax));
  init->tok = tok;
  if (equal(tok, "{")) {
    init->kind = INIT_LIST;
    init->items = parse_initializer_list(rest, tok);
  } else if (tok->kind == TK_STR && initializer_end(tok->next)) {
    init->kind = INIT_STRING;
    *rest = tok->next;
  } else if (is_bare_compound_literal(tok)) {
    init->kind = INIT_COMPOUND;
    init->literal_ty = typename(&tok, tok->next);
    tok = skip(tok, ")");
    init->items = parse_initializer_list(rest, tok);
  } else {
    init->kind = INIT_EXPR;
    init->expr = assign(rest, tok);
    add_type(init->expr);
  }
  return init;
}

// Current subobject within one brace level.
typedef struct InitPos InitPos;
struct InitPos {
  InitPos *parent;
  Initializer *container;
  Member *member;
  int idx;
};

static InitPos *new_pos(InitPos *parent, Initializer *init) {
  InitPos *pos = calloc(1, sizeof(InitPos));
  pos->parent = parent;
  pos->container = init;
  return pos;
}

static InitPos *first_subobject(InitPos *parent, Initializer *init) {
  Type *ty = init->ty;
  if (ty->kind == TY_ARRAY) {
    if (!init->is_flexible && ty->array_len <= 0)
      return NULL;
  } else if (ty->kind == TY_STRUCT || ty->kind == TY_UNION) {
    if (!ty->members)
      return NULL;
  } else {
    return NULL;
  }
  InitPos *pos = new_pos(parent, init);
  if (ty->kind != TY_ARRAY)
    pos->member = ty->members;
  return pos;
}

static InitPos *next_subobject(InitPos *pos) {
  while (pos) {
    Initializer *init = pos->container;
    Type *ty = init->ty;
    if (ty->kind == TY_ARRAY) {
      if (init->is_flexible || pos->idx + 1 < ty->array_len) {
        pos->idx++;
        return pos;
      }
    } else if (ty->kind == TY_STRUCT && pos->member->next) {
      pos->member = pos->member->next;
      return pos;
    }
    InitPos *parent = pos->parent;
    free(pos);
    pos = parent;
  }
  return NULL;
}

static void clear_pos(InitPos *pos, InitPos *stop) {
  while (pos != stop) {
    InitPos *parent = pos->parent;
    free(pos);
    pos = parent;
  }
}

static void grow_array(Initializer *init, int len) {
  int old_len = init->children ? init->ty->array_len : 0;
  if (len <= old_len)
    return;
  assert(init->is_flexible);
  init->children = realloc(init->children, (size_t)len * sizeof(Initializer *));
  assert(init->children);
  for (int i = old_len; i < len; i++)
    init->children[i] = new_initializer(init->ty->base, false);
  init->ty = array_of(init->ty->base, len);
}

static Type *pos_type(InitPos *pos) {
  return pos->member ? pos->member->ty : pos->container->ty->base;
}

static Initializer *get_initializer(InitPos *pos) {
  Initializer *init = pos->container;
  init->expr = NULL;
  if (init->ty->kind == TY_ARRAY) {
    if (init->is_flexible)
      grow_array(init, pos->idx + 1);
    init->is_bulk_init = false;
    return init->children[pos->idx];
  }
  if (init->ty->kind == TY_UNION)
    init->mem = pos->member;
  return init->children[pos->member->idx];
}

static bool aggregate(Type *ty) {
  return ty->kind == TY_ARRAY || ty->kind == TY_STRUCT || ty->kind == TY_UNION;
}

static bool is_string_initializer(Type *ty, InitSyntax *value) {
  if (value->kind != INIT_STRING || ty->kind != TY_ARRAY)
    return false;

  Type *base = value->tok->ty->base;
  return base->kind == TY_CHAR ? ty->base->kind == TY_CHAR
                              : is_compatible(ty->base, base);
}

static bool can_initialize_whole(Type *ty, InitSyntax *value) {
  if (value->kind == INIT_LIST)
    return true;
  if (!aggregate(ty))
    return true;
  if (value->kind == INIT_STRING)
    return is_string_initializer(ty, value);
  Type *src = value->kind == INIT_EXPR ? value->expr->ty : value->literal_ty;
  return (ty->kind == TY_STRUCT || ty->kind == TY_UNION) && ty->kind == src->kind;
}

static void initialize_object(Initializer *init, InitSyntax *value);

static InitPos *initialize_at(InitPos *pos, InitSyntax *value) {
  while (!can_initialize_whole(pos_type(pos), value)) {
    Initializer *init = get_initializer(pos);
    pos = first_subobject(pos, init);
    if (!pos)
      error_tok(value->tok, "excess elements in initializer");
  }
  initialize_object(get_initializer(pos), value);
  return pos;
}

static InitPos *resolve_designators(InitPos *parent, Initializer *init, Designator *d, InitSyntax *value) {
  if (!d)
    return initialize_at(parent, value);

  Type *ty = init->ty;
  if (d->name) {
    if (ty->kind != TY_STRUCT && ty->kind != TY_UNION)
      error_tok(d->tok, "field name not in struct or union initializer");
    Member *member = get_struct_member(ty, d->name);
    if (!member)
      error_tok(d->tok, "struct has no such member");
    InitPos *pos = new_pos(parent, init);
    pos->member = member;
    Designator *next = member->name ? d->next : d;
    if (!next)
      return initialize_at(pos, value);
    return resolve_designators(pos, get_initializer(pos), next, value);
  }

  if (ty->kind != TY_ARRAY)
    error_tok(d->tok, "array index in non-array initializer");
  if (d->begin < 0 || d->end < d->begin || d->end >= INT_MAX ||
      (!init->is_flexible && d->end >= ty->array_len))
    error_tok(d->tok, "array designator index exceeds array bounds");
  for (int i = d->begin; ; i++) {
    InitPos *pos = new_pos(parent, init);
    pos->idx = i;
    if (d->next)
      pos = resolve_designators(pos, get_initializer(pos), d->next, value);
    else
      pos = initialize_at(pos, value);
    if (i == d->end)
      return pos;
    clear_pos(pos, parent);
  }
}

static void initialize_list(Initializer *init, InitItem *item) {
  InitPos *pos = first_subobject(NULL, init);
  for (; item; item = item->next) {
    if (item->designators) {
      clear_pos(pos, NULL);
      pos = resolve_designators(NULL, init, item->designators, item->value);
    } else if (pos) {
      pos = initialize_at(pos, item->value);
    } else {
      warn_tok(item->value->tok, "excess elements in initializer");
      continue;
    }
    pos = next_subobject(pos);
  }
  clear_pos(pos, NULL);
}

static void initialize_object(Initializer *init, InitSyntax *value) {
  Type *ty = init->ty;
  if (value->kind == INIT_LIST) {
    InitItem *item = value->items;
    if (item && !item->next && !item->designators &&
        is_string_initializer(ty, item->value))
      value = item->value;
  }

  if (value->kind == INIT_LIST) {
    if (aggregate(ty)) {
      initialize_list(init, value->items);
      return;
    }
    if (!value->items)
      return;
    if (value->items->designators || value->items->next)
      error_tok(value->tok, "excess elements in scalar initializer");
    initialize_object(init, value->items->value);
    return;
  }

  if (is_string_initializer(ty, value)) {
    string_initializer(value->tok, init);
    return;
  }

  if (value->kind == INIT_COMPOUND && ty->kind == TY_STRUCT &&
      is_compatible(ty, value->literal_ty)) {
    initialize_list(init, value->items);
    return;
  }

  if (!can_initialize_whole(ty, value)) {
    InitItem one = {.value = value};
    initialize_list(init, &one);
    return;
  }

  switch (value->kind) {
  case INIT_EXPR:
    init->expr = value->expr;
    return;
  case INIT_STRING:
    init->expr = new_var_node(new_string_literal(value->tok->str, value->tok->ty), value->tok);
    return;
  case INIT_COMPOUND: {
    InitSyntax body = {.kind = INIT_LIST, .tok = value->tok, .items = value->items};
    init->expr = materialize_compound_literal(value->literal_ty, &body, value->tok);
    return;
  }
  default:
    unreachable();
  }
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

static Initializer *resolve_initializer(InitSyntax *syntax, Type *ty, Type **new_ty) {
  Initializer *init = new_initializer(ty, true);
  initialize_object(init, syntax);
  if (init->is_flexible && !init->children)
    init->ty = array_of(ty->base, 0);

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
Node *lvar_initializer_syntax(InitSyntax *syntax, Token *tok, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var->ty, &var->ty);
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

Node *lvar_initializer(Token **rest, Token *tok, Obj *var) {
  return lvar_initializer_syntax(parse_initializer(rest, tok), tok, var);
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
void gvar_initializer_syntax(InitSyntax *syntax, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var->ty, &var->ty);

  Relocation head = {};
  char *buf = calloc(1, var->ty->size);
  write_gvar_data(&head, init, var->ty, buf, 0);
  var->init_data = (unsigned char *)buf;
  var->rel = head.next;
}

void gvar_initializer(Token **rest, Token *tok, Obj *var) {
  gvar_initializer_syntax(parse_initializer(rest, tok), var);
}
