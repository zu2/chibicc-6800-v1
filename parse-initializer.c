#include "chibicc.h"

// Syntax tree before destination type resolution.
typedef struct {
  Node *expr;
  Type *ty;
  int refs;
  Obj *temp;
} InitValue;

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
  InitValue *value;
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
      if (tok->kind != TK_IDENT) {
        error_tok(tok, "expected a field designator");
      }
      d->name = tok;
      tok = tok->next;
    } else {
      d->begin = const_expr(&tok, tok->next);
      d->end = d->begin;
      if (consume(&tok, tok, "...")) {
        d->end = const_expr(&tok, tok);
      }
      tok = skip(tok, "]");
    }
    cur = cur->next = d;
  }
  if (head.next) {
    consume(&tok, tok, "=");
  }
  *rest = tok;
  return head.next;
}

static InitItem *parse_initializer_list(Token **rest, Token *tok) {
  InitItem head = {};
  InitItem *cur = &head;
  tok = skip(tok, "{");
  while (!consume_end(rest, tok)) {
    if (cur != &head) {
      tok = skip(tok, ",");
    }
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
    if (equal(tok, open)) {
      depth++;
    } else if (equal(tok, close) && --depth == 0) {
      return tok->next;
    }
  }
  return NULL;
}

static bool is_bare_compound_literal(Token *tok) {
  if (!equal(tok, "(") || !is_typename(tok->next)) return false;
  tok = after_group(tok, "(",")");
  if (!tok || !equal(tok, "{")) return false;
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
    init->value = calloc(1, sizeof(InitValue));
    init->value->expr = assign(rest, tok);
    add_type(init->value->expr);
  }
  return init;
}

// A whole-object initializer followed by subobject overrides.
typedef enum {
  BASE_NONE,
  BASE_ZERO,
  BASE_STRING,
  BASE_EXPR,
} InitBase;

typedef struct Initializer Initializer;
struct Initializer {
  Initializer *parent;
  Type *ty;
  int index;
  int len;
  bool is_flexible;
  Initializer **children;
  InitBase base;
  Token *tok;
  InitValue *value;
};

static bool aggregate(Type *ty) {
  return ty->kind == TY_ARRAY || ty->kind == TY_STRUCT || ty->kind == TY_UNION;
}

static Initializer *new_initializer(Type *ty, Initializer *parent,
                                    int index, bool flexible) {
  Initializer *init = calloc(1, sizeof(Initializer));
  init->parent = parent;
  init->ty = ty;
  init->index = index;
  if (ty->kind == TY_ARRAY) {
    init->is_flexible = flexible;
    init->len = MAX(0, ty->array_len);
  } else if (ty->kind == TY_STRUCT || ty->kind == TY_UNION) {
    for (Member *m = ty->members; m; m = m->next) {
      init->len++;
    }
  }
  init->children = calloc(init->len, sizeof(Initializer *));
  return init;
}

static void clear_children(Initializer *init);

static void free_initializer(Initializer *init) {
  if (!init) return;
  clear_children(init);
  free(init->children);
  free(init);
}

static void clear_children(Initializer *init) {
  for (int i = 0; i < init->len; i++) {
    free_initializer(init->children[i]);
    init->children[i] = NULL;
  }
  if (init->is_flexible) {
    init->len = 0;
  }
}

static void grow_array(Initializer *init, int len) {
  if (len <= init->len) return;
  assert(init->is_flexible);
  init->children = realloc(init->children, len * sizeof(Initializer *));
  for (int i = init->len; i < len; i++) {
    init->children[i] = NULL;
  }
  init->len = len;
}

static Member *init_member(Initializer *init) {
  if (!init->parent || init->parent->ty->kind == TY_ARRAY) return NULL;
  for (Member *m = init->parent->ty->members; m; m = m->next) {
    if (m->idx == init->index) return m;
  }
  unreachable();
}

// Select subobjects; switching union members discards previous overrides.
static Initializer *array_element(Initializer *init, int i) {
  grow_array(init, i + 1);
  if (!init->children[i]) {
    init->children[i] = new_initializer(init->ty->base, init, i, false);
  }
  return init->children[i];
}

static Initializer *member_object(Initializer *init, Member *m) {
  if (!init->children[m->idx]) {
    if (init->ty->kind == TY_UNION) {
      clear_children(init);
    }
    bool flexible = !init->parent && init->ty->is_flexible && !m->next;
    init->children[m->idx] = new_initializer(m->ty, init, m->idx, flexible);
  }
  return init->children[m->idx];
}

static Initializer *first_subobject(Initializer *init) {
  if (init->ty->kind == TY_ARRAY) {
    if (init->len || init->is_flexible) return array_element(init, 0);
  } else if (aggregate(init->ty)) {
    for (Member *m = init->ty->members; m; m = m->next) {
      if (!m->is_bitfield || m->name) return member_object(init, m);
    }
  }
  return NULL;
}

static Initializer *next_subobject(Initializer *root, Initializer *init) {
  while (init != root) {
    Initializer *parent = init->parent;
    if (parent->ty->kind == TY_ARRAY) {
      int i = init->index + 1;
      if (i < parent->len || parent->is_flexible) return array_element(parent, i);
    } else if (parent->ty->kind == TY_STRUCT) {
      for (Member *m = init_member(init)->next; m; m = m->next) {
        if (!m->is_bitfield || m->name) return member_object(parent, m);
      }
    }
    init = parent;
  }
  return NULL;
}

static bool is_string_initializer(Type *ty, InitSyntax *syntax) {
  if (syntax->kind != INIT_STRING || ty->kind != TY_ARRAY) return false;
  Type *base = syntax->tok->ty->base;
  return base->kind == TY_CHAR ? ty->base->kind == TY_CHAR
                              : is_compatible(ty->base, base);
}

static bool can_initialize_whole(Type *ty, InitSyntax *syntax) {
  if (syntax->kind == INIT_LIST || !aggregate(ty)) return true;
  if (syntax->kind == INIT_STRING) return is_string_initializer(ty, syntax);
  Type *src = syntax->kind == INIT_EXPR ? syntax->value->expr->ty : syntax->literal_ty;
  return ty->kind != TY_ARRAY && is_compatible(ty, src);
}

static uint64_t eval_initializer(Type *ty, Node *expr, char ***label) {
  if (aggregate(ty)) {
    error_tok(expr->tok, "not a compile-time constant");
  }
  if (is_flonum(ty)) {
    union { float f32; uint32_t u32; } u = { eval_double(expr) };
    return u.u32;
  }
  if (ty->kind == TY_BOOL) return eval_bool(expr);
  uint64_t val = eval2(expr, label);
  if (label && *label && !is_int16_or_ptr(ty)) {
    error_tok(expr->tok, "relocatable initializer requires a 16-bit object");
  }
  return val;
}

// Check even initializers that will be overridden.
static InitValue *resolve_value(Initializer *init, InitSyntax *syntax, bool static_init) {
  if (!syntax->value) {
    syntax->value = calloc(1, sizeof(InitValue));
    if (syntax->kind == INIT_STRING) {
      Obj *str = new_string_literal(syntax->tok->str, syntax->tok->ty);
      syntax->value->expr = new_var_node(str, syntax->tok);
    } else {
      InitSyntax body = {.kind = INIT_LIST, .tok = syntax->tok, .items = syntax->items};
      syntax->value->expr = materialize_compound_literal(syntax->literal_ty, &body, syntax->tok);
    }
  }
  InitValue *value = syntax->value;
  if (!value->ty) {
    value->ty = init->ty;
    value->expr = check_assignment(init->ty, value->expr);
    if (static_init) {
      Member *m = init_member(init);
      char **label = NULL;
      eval_initializer(init->ty, value->expr, m && m->is_bitfield ? NULL : &label);
    }
  }
  return value;
}

static void initialize_object(Initializer *init, InitSyntax *syntax, bool static_init);

static Initializer *initialize_at(Initializer *init, InitSyntax *syntax, bool static_init) {
  while (!can_initialize_whole(init->ty, syntax)) {
    init = first_subobject(init);
    if (!init) {
      error_tok(syntax->tok, "excess elements in initializer");
    }
  }
  initialize_object(init, syntax, static_init);
  return init;
}

static Initializer *resolve_designators(Initializer *init, Designator *d,
                                        InitSyntax *syntax, bool static_init) {
  if (!d) return initialize_at(init, syntax, static_init);
  Type *ty = init->ty;
  if (d->name) {
    if (ty->kind != TY_STRUCT && ty->kind != TY_UNION) {
      error_tok(d->tok, "field name not in struct or union initializer");
    }
    Member *m = get_struct_member(ty, d->name);
    if (!m) {
      error_tok(d->tok, "struct has no such member");
    }
    return resolve_designators(member_object(init, m), m->name ? d->next : d,
                               syntax, static_init);
  }

  if (ty->kind != TY_ARRAY) {
    error_tok(d->tok, "array index in non-array initializer");
  }
  if (d->begin < 0 || d->end < d->begin || d->end >= INT_MAX ||
      (!init->is_flexible && d->end >= init->len)) {
    error_tok(d->tok, "array designator index exceeds array bounds");
  }
  Initializer *last = NULL;
  for (int i = d->begin; i <= d->end; i++) {
    last = resolve_designators(array_element(init, i), d->next, syntax, static_init);
  }
  return last;
}

static void initialize_list(Initializer *init, InitItem *item, bool static_init) {
  Initializer *pos = init;
  for (; item; item = item->next) {
    if (item->designators) {
      pos = resolve_designators(init, item->designators, item->value, static_init);
    } else {
      if (pos == init) {
        pos = first_subobject(init);
      } else if (pos) {
        pos = next_subobject(init, pos);
      }
      if (pos) {
        pos = initialize_at(pos, item->value, static_init);
      } else {
        warn_tok(item->value->tok, "excess elements in initializer");
      }
    }
  }
}

// Whole-object initialization replaces previous subobject initializers.
static void initialize_object(Initializer *init, InitSyntax *syntax, bool static_init) {
  Type *ty = init->ty;
  if (syntax->kind == INIT_LIST) {
    InitItem *item = syntax->items;
    if (item && !item->next && !item->designators &&
        is_string_initializer(ty, item->value)) {
      syntax = item->value;
    }
  }

  clear_children(init);
  init->base = BASE_ZERO;
  init->tok = syntax->tok;
  init->value = NULL;

  if (syntax->kind == INIT_LIST) {
    if (aggregate(ty)) {
      initialize_list(init, syntax->items, static_init);
    } else if (syntax->items) {
      if (syntax->items->designators || syntax->items->next) {
        error_tok(syntax->tok, "excess elements in scalar initializer");
      }
      initialize_object(init, syntax->items->value, static_init);
    }
    return;
  }

  if (is_string_initializer(ty, syntax)) {
    if (init->is_flexible) {
      grow_array(init, syntax->tok->ty->array_len);
    }
    init->base = BASE_STRING;
    return;
  }

  if (static_init && syntax->kind == INIT_COMPOUND &&
      (ty->kind == TY_STRUCT || ty->kind == TY_UNION) &&
      is_compatible(ty, syntax->literal_ty)) {
    initialize_list(init, syntax->items, static_init);
    return;
  }

  if (!can_initialize_whole(ty, syntax)) {
    error_tok(syntax->tok, "invalid initializer");
  }
  init->base = BASE_EXPR;
  init->value = resolve_value(init, syntax, static_init);
}

static Type *copy_struct_type(Type *ty) {
  ty = copy_type(ty);
  Member head = {};
  Member *cur = &head;
  for (Member *m = ty->members; m; m = m->next) {
    Member *copy = calloc(1, sizeof(Member));
    *copy = *m;
    cur = cur->next = copy;
  }
  ty->members = head.next;
  return ty;
}

static Initializer *resolve_initializer(InitSyntax *syntax, Obj *var, bool static_init) {
  Type *ty = var->ty;
  Initializer *init = new_initializer(ty, NULL, 0, ty->size < 0);
  initialize_object(init, syntax, static_init);
  if (init->is_flexible) {
    init->ty = array_of(ty->base, init->len);
  } else if ((ty->kind == TY_STRUCT || ty->kind == TY_UNION) && ty->is_flexible) {
    ty = copy_struct_type(ty);
    Member *m = ty->members;
    while (m->next) {
      m = m->next;
    }
    Initializer *child = init->children[m->idx];
    m->ty = array_of(m->ty->base, child ? child->len : 0);
    if (child) {
      child->ty = m->ty;
    }
    ty->size += m->ty->size;
    init->ty = ty;
  }
  var->ty = init->ty;
  return init;
}

typedef struct {
  Obj *var;
  Obj *data;
  unsigned char *mask;
  Relocation **rel;
  Node **body;
} InitContext;

static uint64_t read_buf(unsigned char *buf, int size) {
  uint64_t val = 0;
  for (int i = 0; i < size; i++) {
    val = (val << 8) | buf[i];
  }
  return val;
}

static void write_buf(unsigned char *buf, uint64_t val, int size) {
  for (int i = size - 1; i >= 0; i--) {
    buf[i] = val & 0xff;
    val >>= 8;
  }
}

static void write_const_init(InitContext *ctx, Node *expr, Type *ty, int offset) {
  char **label = NULL;
  uint64_t val = eval_initializer(ty, expr, &label);
  if (!label) {
    write_buf(ctx->data->init_data + offset, val, ty->size);
    return;
  }

  Relocation *rel = calloc(1, sizeof(Relocation));
  rel->offset = offset;
  rel->label = label;
  rel->addend = val;
  *ctx->rel = rel;
  ctx->rel = &rel->next;
}

static void write_const_bitfield(InitContext *ctx, Node *expr,
                                 Member *m, int offset, int size) {
  unsigned char *loc = ctx->data->init_data + offset;
  uint64_t val = eval_initializer(m->ty, expr, NULL);
  uint64_t mask = (1ULL << m->bit_width) - 1;
  uint64_t old = read_buf(loc, size);
  write_buf(loc, (old & ~(mask << m->bit_offset)) |
                 ((val & mask) << m->bit_offset), size);
}

static int child_offset(Initializer *init) {
  Member *m = init_member(init);
  return m ? m->offset : init->index * init->ty->size;
}

static Node *initializer_lhs(Obj *var, Initializer *init, Token *tok) {
  if (!init->parent) return new_var_node(var, tok);
  Node *lhs = initializer_lhs(var, init->parent, tok);
  Member *m = init_member(init);
  if (m) {
    lhs = new_unary(ND_MEMBER, lhs, tok);
    lhs->member = m;
    return lhs;
  }
  return new_unary(ND_DEREF, new_add(lhs, new_num(init->index, tok), tok), tok);
}

static void count_init_values(Initializer *init) {
  if (!init) return;
  if (init->value) {
    init->value->refs++;
  }
  for (int i = 0; i < init->len; i++) {
    count_init_values(init->children[i]);
  }
}

static void append_init_assignment(InitContext *ctx, Node *lhs, Node *rhs) {
  add_type(lhs);
  if (!aggregate(lhs->ty)) {
    rhs = new_cast_if_needed(rhs, lhs->ty);
  }
  Node *node = new_binary(ND_ASSIGN, lhs, rhs, rhs->tok);
  node->ty = lhs->ty;
  *ctx->body = new_unary(ND_EXPR_STMT, node, rhs->tok);
  ctx->body = &(*ctx->body)->next;
}

static void lower_value(InitContext *ctx, Initializer *init) {
  InitValue *value = init->value;
  Node *rhs = value->expr;
  if (value->refs > 1 && !is_const_expr(rhs)) {
    if (!value->temp) {
      value->temp = new_anon_lvar(value->ty);
      append_init_assignment(ctx, new_var_node(value->temp, rhs->tok), rhs);
    }
    rhs = new_var_node(value->temp, rhs->tok);
  }
  append_init_assignment(ctx, initializer_lhs(ctx->var, init, rhs->tok), rhs);
}

static void lower_object(InitContext *ctx, Initializer *init);

// symbol + constant offset
static bool is_init_reloc(Node *node) {
  switch (node->kind) {
  case ND_VAR:
    return !node->var->is_local
        && (node->ty->kind == TY_ARRAY || node->ty->kind == TY_FUNC);
  case ND_CAST:
    return is_int16_or_ptr(node->ty) && is_init_reloc(node->lhs);
  case ND_ADD:
  case ND_SUB:
    return is_int16_or_ptr(node->ty)
        && is_init_reloc(node->lhs) && is_const_expr(node->rhs);
  case ND_ADDR:
    node = node->lhs;
    break;
  case ND_MEMBER:
    if (node->ty->kind != TY_ARRAY) return false;
    break;
  default:
    return false;
  }

  // Address of an object or subobject.
  while (node->kind == ND_MEMBER) {
    node = node->lhs;
  }
  if (node->kind == ND_VAR) return !node->var->is_local;
  return node->kind == ND_DEREF && is_init_reloc(node->lhs);
}

static bool can_write_const_init(Type *ty, Node *expr) {
  if (aggregate(ty)) return false;
  if (is_const_expr(expr)) return true;
  return is_int16_or_ptr(ty) && is_init_reloc(expr);
}

// Build a constant image and collect runtime writes.
static void lower_initializer(InitContext *ctx, Initializer *init, int offset) {
  if (!init) return;
  Type *ty = init->ty;
  Member *m = init_member(init);
  if (m && m->is_bitfield) {
    if (init->base == BASE_NONE) return;
    Node *expr = init->value ? init->value->expr : new_num(0, init->tok);
    if (ctx->body && !is_const_expr(expr)) {
      lower_object(ctx, init);
    } else {
      write_const_bitfield(ctx, expr, m, offset, MIN(2, init->parent->ty->size - m->offset));
    }
    return;
  }

  unsigned char *loc = ctx->data->init_data + offset;
  switch (init->base) {
  case BASE_NONE:
    break;
  case BASE_ZERO:
    memset(loc, 0, ty->size);
    break;
  case BASE_STRING:
    memset(loc, 0, ty->size);
    memcpy(loc, init->tok->str, MIN(ty->size, init->tok->ty->size));
    break;
  case BASE_EXPR: {
    Node *expr = init->value->expr;
    if (ctx->body && !can_write_const_init(ty, expr)) {
      memset(ctx->mask + offset, 0, ty->size);
      lower_object(ctx, init);
    } else {
      write_const_init(ctx, expr, ty, offset);
    }
    return;
  }
  }
  for (int i = 0; i < init->len; i++) {
    Initializer *child = init->children[i];
    if (child) {
      lower_initializer(ctx, child, offset + child_offset(child));
    }
  }
}

static bool is_all_zero(Obj *data) {
  if (data->rel) return false;
  for (int i = 0; i < data->ty->size; i++) {
    if (data->init_data[i]) return false;
  }
  return true;
}

static Node *new_bulk_initializer(Node *lhs, Obj *data, unsigned char *mask, Token *tok) {
  add_type(lhs);
  int size = lhs->ty->size;
  if (!size || !memchr(mask, 1, size)) return NULL;

  if (is_all_zero(data)) {
    return new_unary(ND_MEMZERO, lhs, tok);
  }

  Obj *literal = new_data_literal(data->init_data, lhs->ty);
  literal->is_definition = false;
  literal->rel = data->rel;
  Node *node = new_unary(ND_BULKINIT, lhs, tok);
  node->ty = lhs->ty;
  node->bulk_data = literal;
  node->bulk_mask = mask;
  return node;
}

static void lower_region(InitContext *ctx, Initializer *init) {
  int size = init->ty->size;
  if (!size) return;
  Obj data = {.ty = init->ty, .init_data = calloc(1, size)};
  unsigned char *mask = malloc(size);
  memset(mask, 1, size);
  Node *body = NULL;
  InitContext region = {
    .var = ctx->var,
    .data = &data,
    .mask = mask,
    .rel = &data.rel,
    .body = &body,
  };
  lower_initializer(&region, init, 0);

  Node *lhs = initializer_lhs(ctx->var, init, init->tok);
  Node *bulk = new_bulk_initializer(lhs, &data, mask, init->tok);
  if (bulk) {
    *ctx->body = new_unary(ND_EXPR_STMT, bulk, init->tok);
    ctx->body = &(*ctx->body)->next;
  }
  if (!bulk || bulk->kind == ND_MEMZERO) {
    free(data.init_data);
    free(mask);
  }
  *ctx->body = body;
  ctx->body = body ? region.body : ctx->body;
}

// Apply a copy first, then initialize only the overridden subobjects.
static void lower_object(InitContext *ctx, Initializer *init) {
  if (!init) return;
  switch (init->base) {
  case BASE_EXPR:
    lower_value(ctx, init);
    break;
  case BASE_ZERO:
    if (!aggregate(init->ty)) {
      append_init_assignment(ctx, initializer_lhs(ctx->var, init, init->tok),
                             new_num(0, init->tok));
      return;
    }
    lower_region(ctx, init);
    return;
  case BASE_STRING:
    lower_region(ctx, init);
    return;
  case BASE_NONE:
    break;
  }
  for (int i = 0; i < init->len; i++) {
    lower_object(ctx, init->children[i]);
  }
}

Node *lvar_initializer_syntax(InitSyntax *syntax, Token *tok, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var, false);
  count_init_values(init);
  Node *node = new_node(ND_BLOCK, tok);
  InitContext ctx = {.var = var, .body = &node->body};
  lower_object(&ctx, init);
  free_initializer(init);
  return node;
}

Node *lvar_initializer(Token **rest, Token *tok, Obj *var) {
  return lvar_initializer_syntax(parse_initializer(rest, tok), tok, var);
}

void gvar_initializer_syntax(InitSyntax *syntax, Obj *var) {
  Initializer *init = resolve_initializer(syntax, var, true);
  var->init_data = calloc(1, var->ty->size);
  InitContext ctx = {.var = var, .data = var, .rel = &var->rel};
  lower_initializer(&ctx, init, 0);
  free_initializer(init);
}

void gvar_initializer(Token **rest, Token *tok, Obj *var) {
  gvar_initializer_syntax(parse_initializer(rest, tok), var);
}
