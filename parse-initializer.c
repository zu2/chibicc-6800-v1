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

typedef struct {
  Obj *var;
  Obj *data;
  unsigned char *mask;
  Relocation **rel;
  Node **body;
} InitContext;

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

static void write_const_init(InitContext *ctx, Node *expr,
                             Type *ty, int offset) {
  char *buf = (char *)ctx->data->init_data;

  if (aggregate(ty))
    error_tok(expr->tok, "not a compile-time constant");

  expr = check_assignment(ty, expr);

  if (is_flonum(ty)) {
    union { float f32; uint32_t u32; } u = { eval_double(expr) };
    write_buf(buf + offset, u.u32, ty->size);
    return;
  }

  if (ty->kind == TY_BOOL) {
    write_buf(buf + offset, eval_bool(expr), ty->size);
    return;
  }

  char **label = NULL;
  uint64_t val = eval2(expr, &label);

  if (!label) {
    write_buf(buf + offset, val, ty->size);
    return;
  }

  // Only 16-bit relocations. See ztest/5048-addr-cast.c.
  if (!is_int16_or_ptr(ty))
    error_tok(expr->tok, "relocatable initializer requires a 16-bit object");

  Relocation *rel = calloc(1, sizeof(Relocation));
  rel->offset = offset;
  rel->label = label;
  rel->addend = val;
  *ctx->rel = rel;
  ctx->rel = &rel->next;
}

static void write_const_bitfield(InitContext *ctx, Node *expr,
                                 Member *member, int offset, int size) {
  char *loc = (char *)ctx->data->init_data + offset;
  expr = check_assignment(member->ty, expr);

  uint64_t oldval = read_buf(loc, size);
  uint64_t val = member->ty->kind == TY_BOOL ? eval_bool(expr) : eval(expr);
  uint64_t mask = (1L << member->bit_width) - 1;
  // bit_offset counts from the LSB of the packing unit.
  write_buf(loc, oldval | ((val & mask) << member->bit_offset), size);
}

static Node *init_lvalue(Obj *var, Type *ty, int offset, Token *tok) {
  Node *node = new_var_node(var, tok);
  if (offset == 0 && ty == var->ty)
    return node;

  node = new_unary(ND_ADDR, node, tok);
  node = new_cast(node, pointer_to(ty_uchar));
  node = new_add(node, new_num(offset, tok), tok);
  node = new_cast(node, pointer_to(ty));
  return new_unary(ND_DEREF, node, tok);
}

static void append_init_assignment(InitContext *ctx, Node *lhs, Node *rhs) {
  Node *node = new_binary(ND_ASSIGN, lhs, rhs, rhs->tok);
  *ctx->body = new_unary(ND_EXPR_STMT, node, rhs->tok);
  ctx->body = &(*ctx->body)->next;
}

static void lower_init_expr(InitContext *ctx, Node *expr,
                            Type *ty, int offset) {
  if (ctx->var->is_local && !is_const_expr(expr)) {
    Node *lhs = init_lvalue(ctx->var, ty, offset, expr->tok);
    append_init_assignment(ctx, lhs, expr);
    memset(ctx->mask + offset, 0, ty->size);
    return;
  }

  write_const_init(ctx, expr, ty, offset);
}

static void lower_initializer(InitContext *ctx, Initializer *init,
                              Type *ty, int offset);

static void lower_member(InitContext *ctx, Initializer *init,
                         Type *ty, int offset, Member *member) {
  if (!member->is_bitfield) {
    lower_initializer(ctx, init, member->ty, offset + member->offset);
    return;
  }

  Node *expr = init->expr;
  if (!expr)
    return;

  if (ctx->var->is_local && !is_const_expr(expr)) {
    Node *lhs = init_lvalue(ctx->var, ty, offset, expr->tok);
    lhs = new_unary(ND_MEMBER, lhs, expr->tok);
    lhs->member = member;
    append_init_assignment(ctx, lhs, expr);
    // Preserve the initial contents of the packing unit.
    return;
  }

  write_const_bitfield(ctx, expr, member, offset + member->offset,
                       MIN(2, ty->size - member->offset));
}

static void lower_initializer(InitContext *ctx, Initializer *init,
                              Type *ty, int offset) {
  if (init->expr) {
    lower_init_expr(ctx, init->expr, ty, offset);
    return;
  }

  switch (ty->kind) {
  case TY_ARRAY:
    for (int i = 0; i < ty->array_len; i++)
      lower_initializer(ctx, init->children[i], ty->base,
                        offset + i * ty->base->size);
    return;

  case TY_STRUCT:
    for (Member *member = ty->members; member; member = member->next)
      lower_member(ctx, init->children[member->idx], ty, offset, member);
    return;

  case TY_UNION:
    if (init->mem)
      lower_member(ctx, init->children[init->mem->idx], ty, offset, init->mem);
    return;
  }
}

static bool is_all_zero(Obj *data) {
  if (data->rel)
    return false;
  for (int i = 0; i < data->ty->size; i++)
    if (data->init_data[i])
      return false;
  return true;
}

static Node *new_bulk_initializer(Obj *var, Obj *data,
                                  unsigned char *mask, Token *tok) {
  int size = var->ty->size;
  if (!size || !memchr(mask, 1, size))
    return NULL;

  if (is_all_zero(data))
    return new_unary(ND_MEMZERO, new_var_node(var, tok), tok);

  Obj *literal = new_data_literal(data->init_data, var->ty);
  literal->is_definition = false;
  literal->rel = data->rel;

  Node *node = new_node(ND_BULKINIT, tok);
  node->ty = var->ty;
  node->var = var;
  node->bulk_data = literal;
  node->bulk_mask = mask;
  return node;
}

Node *lvar_initializer_syntax(InitSyntax *syntax, Token *tok, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var->ty, &var->ty);
  Node *node = new_node(ND_BLOCK, tok);

  if (!aggregate(var->ty)) {
    Node *rhs = init->expr ? init->expr : new_num(0, tok);
    Node *lhs = new_var_node(var, tok);
    Node *assign = new_binary(ND_ASSIGN, lhs, rhs, tok);
    node->body = new_unary(ND_EXPR_STMT, assign, tok);
    return node;
  }

  int size = var->ty->size;
  Obj data = {
    .ty = var->ty,
    .init_data = calloc(1, size),
  };
  unsigned char *mask = calloc(1, size);
  memset(mask, 1, size);
  Node *body = NULL;

  InitContext ctx = {
    .var = var,
    .data = &data,
    .mask = mask,
    .rel = &data.rel,
    .body = &body,
  };
  lower_initializer(&ctx, init, var->ty, 0);

  Node *bulk = new_bulk_initializer(var, &data, mask, tok);
  if (bulk) {
    Node *stmt = new_unary(ND_EXPR_STMT, bulk, tok);
    stmt->next = body;
    body = stmt;
  }

  if (!bulk || bulk->kind == ND_MEMZERO) {
    free(data.init_data);
    free(mask);
  }

  node->body = body;
  return node;
}

Node *lvar_initializer(Token **rest, Token *tok, Obj *var) {
  return lvar_initializer_syntax(parse_initializer(rest, tok), tok, var);
}

void gvar_initializer_syntax(InitSyntax *syntax, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var->ty, &var->ty);

  var->init_data = calloc(1, var->ty->size);
  InitContext ctx = {
    .var = var,
    .data = var,
    .rel = &var->rel,
  };
  lower_initializer(&ctx, init, var->ty, 0);
}

void gvar_initializer(Token **rest, Token *tok, Obj *var) {
  gvar_initializer_syntax(parse_initializer(rest, tok), var);
}
