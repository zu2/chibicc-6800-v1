#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <glob.h>
#include <libgen.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX(x, y) ((x) < (y) ? (y) : (x))
#define MIN(x, y) ((x) < (y) ? (x) : (y))

#ifndef __GNUC__
# define __attribute__(x)
#endif

typedef struct Type Type;
typedef struct Node Node;
typedef struct Member Member;
typedef struct Relocation Relocation;
typedef struct Hideset Hideset;

//
// strings.c
//

typedef struct {
  char **data;
  int capacity;
  int len;
} StringArray;

void strarray_push(StringArray *arr, char *s);
char *format(char *fmt, ...) __attribute__((format(printf, 1, 2)));

//
// tokenize.c
//

// Token
typedef enum {
  TK_IDENT,   // Identifiers
  TK_PUNCT,   // Punctuators
  TK_KEYWORD, // Keywords
  TK_STR,     // String literals
  TK_NUM,     // Numeric literals
  TK_PP_NUM,  // Preprocessing numbers
  TK_EOF,     // End-of-file markers
} TokenKind;

typedef struct {
  char *name;
  int file_no;
  char *contents;

  // For #line directive
  char *display_name;
  int line_delta;
} File;

// Token type
typedef struct Token Token;
struct Token {
  TokenKind kind;   // Token kind
  Token *next;      // Next token
  int64_t val;      // If kind is TK_NUM, its value
  long double fval; // If kind is TK_NUM, its value
  char *loc;        // Token location
  int len;          // Token length
  Type *ty;         // Used if TK_NUM or TK_STR
  char *str;        // String literal contents including terminating '\0'

  File *file;       // Source location
  char *filename;   // Filename
  int line_no;      // Line number
  int line_delta;   // Line number
  bool at_bol;      // True if this token is at beginning of line
  bool has_space;   // True if this token follows a space character
  Hideset *hideset; // For macro expansion
  Token *origin;    // If this is expanded from a macro, the original token
};

noreturn void error(char *fmt, ...) __attribute__((format(printf, 1, 2)));
noreturn void error_at(char *loc, char *fmt, ...) __attribute__((format(printf, 2, 3)));
noreturn void error_tok(Token *tok, char *fmt, ...) __attribute__((format(printf, 2, 3)));
void warn_tok(Token *tok, char *fmt, ...) __attribute__((format(printf, 2, 3)));
bool equal(Token *tok, char *op);
Token *skip(Token *tok, char *op);
bool consume(Token **rest, Token *tok, char *str);
void convert_pp_tokens(Token *tok);
Token *tokenize_string_literal(Token *tok, Type *basety);
Token *tokenize(File *file);
File **get_input_files(void);
File *new_file(char *name, int file_no, char *contents);
Token *tokenize_file(char *filename);

#define unreachable() \
  error("internal error at %s:%d", __FILE__, __LINE__)

//
// preprocess.c
//

char *search_include_paths(char *filename);
void define_macro_cli(char *name, char *buf);
void define_macro(char *name, char *buf);
void undef_macro(char *name);
void init_macros(void);
Token *preprocess(Token *tok);

//
// parse.c
//
Node *new_copy(Node *node);
Node *new_num(int64_t val, Token *tok);
Node *new_uint(int64_t val, Token *tok);
Node *new_int(int64_t val, Token *tok);
Node *new_ulong(int64_t val, Token *tok);
Node *new_long(int64_t val, Token *tok);

char *new_unique_name(void);
int64_t eval(Node *node);
int64_t fit_to_type(int64_t val, Type *ty);
int64_t eval2(Node *node, char ***label);
bool is_const_expr(Node *node);
bool has_side_effect(Node *node);
double eval_double(Node *node);

// Variable or function
typedef struct Obj Obj;
struct Obj {
  Obj *next;
  char *name;    // Variable name
  Type *ty;      // Type
  Token *tok;    // representative token
  bool is_local; // local or global/function
  bool is_param; // parameter?
  int align;     // alignment

  // Local variable
  int offset;
  int reg_param;

  // Global variable or function
  bool is_function;
  bool is_definition;
  bool is_static;

  // Global variable
  bool is_tentative;
  bool is_tls;
  bool is_literal;
  unsigned char *init_data;
  Relocation *rel;

  // Function
  bool is_inline;
  bool inline_static;
  Obj *params;
  Node *body;
  Obj *locals;
  Obj *va_area;
  Obj *alloca_bottom;
  int stack_size;
  int function_no;
  int return_count;
  bool use_bp;
  bool use_alloca;
  bool use_funcall;
  bool use_asm;

  // Static inline function
  bool is_live;
  bool is_root;
  StringArray refs;
};

// Global variable can be initialized either by a constant expression
// or a pointer to another global variable. This struct represents the
// latter.
// typedef struct Relocation Relocation;
struct Relocation {
  Relocation *next;
  int offset;
  char **label;
  long addend;
};

// AST node
typedef enum {
  ND_NULL_EXPR, // 0: Do nothing
  ND_ADD,       // +
  ND_SUB,       // -
  ND_MUL,       // *
  ND_DIV,       // /
  ND_NEG,       // unary -
  ND_MOD,       // %
  ND_BITAND,    // &
  ND_BITOR,     // |
  ND_BITXOR,    // ^
  ND_SHL,       // 10: <<
  ND_SHR,       // >>
  ND_EQ,        // ==
  ND_NE,        // !=
  ND_LT,        // <
  ND_LE,        // <=
  ND_GT,        // >
  ND_GE,        // >=
  ND_ASSIGN,    // =
  ND_COND,      // ?:
  ND_COMMA,     // 20: ,
  ND_MEMBER,    // . (struct member access)
  ND_ADDR,      // unary &
  ND_DEREF,     // unary *
  ND_NOT,       // !
  ND_BITNOT,    // ~
  ND_LOGAND,    // &&
  ND_LOGOR,     // ||
  ND_RETURN,    // "return"
  ND_IF,        // "if"
  ND_FOR,       // 30: "for" or "while"
  ND_DO,        // "do"
  ND_SWITCH,    // "switch"
  ND_CASE,      // "case"
  ND_BLOCK,     // { ... }
  ND_GOTO,      // "goto"
  ND_GOTO_EXPR, // "goto" labels-as-values
  ND_LABEL,     // Labeled statement
  ND_LABEL_VAL, // [GNU] Labels-as-values
  ND_FUNCALL,   // Function call
  ND_EXPR_STMT, // 40: Expression statement
  ND_STMT_EXPR, // Statement expression
  ND_VAR,       // Variable
  ND_VLA_PTR,   // VLA designator
  ND_NUM,       // 44: Integer
  ND_CAST,      // Type cast
  ND_MEMZERO,   // Zero-clear an object
  ND_ASM,       // "asm"
  ND_CAS,       // Atomic compare-and-swap
  ND_EXCH,      // Atomic exchange
  ND_POST_INCDEC,// post inc/dec (++,--)
  ND_PRE_INCDEC, // pre  inc/dec (++,--)
  ND_ADDEQ,	// +=
  ND_SUBEQ,	// -=
  ND_MULEQ,	// *=
  ND_DIVEQ,	// /=
  ND_MODEQ,	// %=
  ND_ANDEQ,	// &=
  ND_OREQ,	// |=
  ND_XOREQ,	// ^=
  ND_SHLEQ,	// <<=
  ND_SHREQ,	// >>=
  ND_BULKINIT,	// bulk initialize an object
  ND_COMPLIT,	// compound literal
} NodeKind;

// AST node type
struct Node {
  NodeKind kind; // Node kind
  Node *next;    // Next node
  Type *ty;      // Type, e.g. int or pointer to int
  Token *tok;    // Representative token
  char *loc;

  Node *lhs;     // Left-hand side
  Node *rhs;     // Right-hand side

  // "if" or "for" statement
  Node *cond;
  Node *then;
  Node *els;
  Node *init;
  Node *inc;

  // "break" and "continue" labels
  char *brk_label;
  char *cont_label;

  // Block or statement expression
  Node *body;

  // Struct member access
  Member *member;

  // Function call
  Type *func_ty;
  Node *args;
  bool pass_by_stack;
  Obj *ret_buffer;

  // Goto or labeled statement, or labels-as-values
  char *label;
  char *unique_label;
  Node *goto_next;

  // Switch
  Node *case_next;
  Node *default_case;

  // Case
  long begin;
  long end;

  // "asm" string literal
  char *asm_str;

  // Atomic compare-and-swap
  Node *cas_addr;
  Node *cas_old;
  Node *cas_new;

  // Atomic op= operators
  Obj *atomic_addr;
  Node *atomic_expr;

  // Variable
  Obj *var;

  // Numeric literal
  int64_t val;
  long double fval;

  // optimize (to be deleted)
  bool retval_unused;

  // ND_BULKINIT
  Obj *bulk_data;
  unsigned char *bulk_mask;
};

Node *new_node(NodeKind kind, Token *tok);
Node *new_binary(NodeKind kind, Node *lhs, Node *rhs, Token *tok);
Node *new_unary(NodeKind kind, Node *expr, Token *tok);
Node *new_cast(Node *expr, Type *ty);
Node *new_cast_if_needed(Node *expr, Type *ty);
int64_t const_expr(Token **rest, Token *tok);
Obj *parse(Token *tok);
bool is_typename(Token *tok);
Type *typename(Token **rest, Token *tok);
int64_t eval_bool(Node *expr);
Node *assign(Token **rest, Token *tok);
Node *new_add(Node *lhs, Node *rhs, Token *tok);
Member *get_struct_member(Type *ty, Token *tok);
Node *new_var_node(Obj *var, Token *tok);
Obj *new_data_literal(unsigned char *data, Type *ty);
Obj *new_string_literal(char *p, Type *ty);
bool consume_end(Token **rest, Token *tok);

//
// parse-initializer.c
//
typedef struct InitSyntax InitSyntax;
Obj *new_anon_lvar(Type *ty);
Node *materialize_compound_literal(Type *ty, InitSyntax *syntax, Token *tok);
Node *lvar_initializer_syntax(InitSyntax *syntax, Token *tok, Obj *var);
void gvar_initializer_syntax(InitSyntax *syntax, Obj *var);
Node *lvar_initializer(Token **rest, Token *tok, Obj *var);
void gvar_initializer(Token **rest, Token *tok, Obj *var);

//
// type.c
//

typedef enum {
  TY_VOID,	// 0
  TY_BOOL,
  TY_CHAR,
  TY_SHORT,
  TY_INT,
  TY_LONG,	// 5
  TY_FLOAT,
  TY_DOUBLE,
  TY_LDOUBLE,
  TY_ENUM,
  TY_PTR,	// 10
  TY_FUNC,
  TY_ARRAY,
  TY_VLA, // variable-length array
  TY_STRUCT,
  TY_UNION,
} TypeKind;

struct Type {
  TypeKind kind;
  int size;           // sizeof() value
  int align;          // alignment
  bool is_unsigned;   // unsigned or signed
  bool is_atomic;     // true if _Atomic
  Type *origin;       // for type compatibility check

  // Pointer-to or array-of type. We intentionally use the same member
  // to represent pointer/array duality in C.
  //
  // In many contexts in which a pointer is expected, we examine this
  // member instead of "kind" member to determine whether a type is a
  // pointer or not. That means in many contexts "array of T" is
  // naturally handled as if it were "pointer to T", as required by
  // the C spec.
  Type *base;

  // Declaration
  Token *name;
  Token *name_pos;

  // Array
  int array_len;

  // Variable-length array
  Node *vla_len; // # of elements
  Obj *vla_size; // sizeof() value

  // Struct
  Member *members;
  bool is_flexible;
  bool is_packed;

  // Function type
  Type *return_ty;
  Type *params;
  bool is_variadic;
  Type *next;
};

// Struct member
struct Member {
  Member *next;
  Type *ty;
  Token *tok; // for error message
  Token *name;
  int idx;
  int align;
  int offset;

  // Bitfield
  bool is_bitfield;
  int bit_offset;
  int bit_width;
};

extern Type *ty_void;
extern Type *ty_bool;

extern Type *ty_char;
extern Type *ty_short;
extern Type *ty_int;
extern Type *ty_long;

extern Type *ty_uchar;
extern Type *ty_ushort;
extern Type *ty_uint;
extern Type *ty_ulong;

extern Type *ty_float;
extern Type *ty_double;
extern Type *ty_ldouble;

bool is_integer(Type *ty);
bool is_integer_or_ptr(Type *ty);
bool is_int8(Type *ty);
bool is_int16(Type *ty);
bool is_int16_or_ptr(Type *ty);
bool is_int16_or_ptr_or_array(Type *ty);
bool is_flonum(Type *ty);
bool is_numeric(Type *ty);
bool is_scalar(Type *ty);
bool is_scalar_after_decay(Type *ty);
bool is_ptr_or_array(Type *ty);
bool is_null_ptr_constant(Node *node);
bool is_bitfield(Node *node);
Member *get_bitfield_member(Node *node);
bool is_redundant_cast(Node *expr, Type *ty);
bool is_compatible(Type *t1, Type *t2);
Type *copy_type(Type *ty);
Type *pointer_to(Type *base);
Type *func_type(Type *return_ty);
Type *array_of(Type *base, int size);
Type *vla_of(Type *base, Node *expr);
Type *enum_type(void);
Type *struct_type(void);
void int_promotion(Node **node);
Type *get_common_type(Type *ty1, Type *ty2);
void usual_arith_conv(Node **lhs, Node **rhs);
bool is_lvalue(Node *node);
Node *check_assignment(Type *ty, Node *rhs);
void add_type(Node *node);

//
// ast_dump.c
//
char *type_str(Type *ty);
void ast_node_dump(Node *node);

//
// optimize.c
//
bool is_integral_promotion(Node *node);
bool is_integral_promotion_or_char(Node *node);
Node *skip_integral_promotion(Node *node);
Node *skip_byte_to_int(Node *node);
bool is_u8num(Node *node);
bool is_s8num(Node *node);
bool is_uchar_or_u8num(Node *node);
bool is_schar_or_s8num(Node *node);
bool is_char_or_8num(Node *node);
int  exact_log2(int64_t val);
int64_t ty_min_value(Type *ty);
int64_t ty_max_value(Type *ty);

NodeKind swap_lr_condition_kind(NodeKind kind);
Node *swap_lr_condition(Node *node);
Node *swap_lr(Node *node);
Node *optimize_expr(Node *node);
Node *optimize_condition(Node *node);
Obj *optimize(Obj *prog);

//
// codegen.c
//

typedef struct {
  enum { MEM_EXT, MEM_IX, MEM_IMM } kind;
  char *base;
  int64_t off;
  unsigned gen;
} MemOperand;

__attribute__((format(printf, 1, 2)))
void println(char *fmt, ...);
__attribute__((format(printf, 1, 2)))
void printout(char *fmt, ...);
char *new_label(char *fmt);
char *new_jump_label();
void push1(void);
void push(void);
void pop1(void);
void popa(void);
void pop(void);
void popx(void);
void ins(int n);
void sign_extend(void);
void remove_args(int n);
void ldab_i(int n);
void ldaa_i(int n);
void ldd_i(int n);
void ldx_i(int n);
void andb_i(int n);
void and_i(int n);
void orab_i(int n);
void ora_i(int n);
void eorb_i(int n);
void eor_i(int n);
void add_i(int n);
void sub_i(int n);
void sub_bp_off(int off);
void pushl(void);
void popl(void);
void pushf(void);
void popf(void);
int align_to(int n, int align);
void negd(void);
void inx_dex(int n);
void ldx_bp(void);
void ldx_nX(int off);
bool is_decay_type(Type *ty);
void ldx_bp_nX(int off);
bool can_ldx_ext(Node *node);
void gen_ldx_ext(Node *node);
bool can_cpx_ext(Node *node);
void gen_cpx_ext(Node *node);
bool can_stx_ext(Node *node);
void gen_stx_ext(Node *node);
bool can_ldx_imm(Node *node);
void gen_ldx_imm(Node *node);
void invalidate_ext(Node *node);
void ldx_label(char *s);
void op32x_jsr(int off, char *x, char *bx, char *dx);
void tfr_dx();
bool is_local_var(Node *node);
bool is_local_array(Node *node);
bool is_local_array_with_constant(Node *node);
bool is_global_var(Node *node);
bool is_global_array(Node *node);
bool is_global_array_with_constant(Node *node);
Type *is_integer_constant(Node *node, int64_t *val);
Type *is_pointer_constant(Node *node, int64_t *val);
Type *is_long_constant(Node *node, int64_t *val);
Type *is_flonum_constant(Node *node, double *val);
void gen_shl(Type *ty, uint64_t val);
void gen_shr(Type *ty, uint64_t val);
void gen_jsr_shift(NodeKind kind, Type *ty);
bool find_local_addr(Node *node, int *offset);
void gen_addr(Node *node);
void op16_x(int off, char *opb, char *opa);
void gen_expr_x(Node *node);
int gen_expr_x_off(Node *node);
bool test_expr_x_off(Node *node);
bool test_expr_x(Node *node);
bool test_expr_d(Node *node);
void gen_expr_d(Node *node);
MemOperand *gen_addr_ext(Node *node);
bool test_addr_ext(Node *node);
MemOperand *gen_addr_imm(Node *node);
bool test_addr_imm(Node *node);
MemOperand *gen_addr_ix(Node *node);
bool test_addr_ix(Node *node);
MemOperand *gen_addr_ext_ix(Node *node);
bool test_addr_ext_ix(Node *node);
void ldx_mem(const MemOperand *mem);
MemOperand *ldx_nX_mem(const MemOperand *mem);
void stx_mem(const MemOperand *mem);
void cpx_mem(const MemOperand *mem);
void op_mem(const MemOperand *mem, Type *ty, char *opb, char *opa);
void op_store_mem(const MemOperand *mem, Type *ty, char *opb, char *opa);
void gen_shl_mem(const MemOperand *mem, Type *ty, int val);
void gen_shr_mem(const MemOperand *mem, Type *ty, int val);
char *make_byte_operand(const MemOperand *mem, int k);
MemOperand *gen_addr_to_ext_ix(Node *node);
void gen_addr_to_x(Node *node);
void load(Type *ty);
bool can_load_x(Type *ty);
void load_x(Type *ty,int off);
void load_var(Node *node);
void store_x(Type *ty,int off);
void cmp_zero(Type *ty);
Node *skip_empty_cast(Node *node);
void gen_expr(Node *node);
char *long_literal_label(int64_t val);
void codegen(Obj *prog, FILE *out);
bool opt(char op, char lv);
//
// gen_direct.c
//
bool can_direct_8bit_imm(Node *rhs);
bool gen_direct_8bit_imm(Node *rhs, char *opb);
bool can_direct_8bit_ext(Node *rhs);
bool gen_direct_8bit_ext(Node *rhs, char *opb);
bool can_direct_8bit_imm_ext(Node *rhs);
bool gen_direct_8bit_imm_ext(Node *rhs, char *opb);
bool can_direct_8bit_ix(Node *rhs);
bool gen_direct_8bit_ix(Node *rhs, char *opb);
bool can_direct_8bit_ext_ix(Node *rhs);
bool gen_direct_8bit_ext_ix(Node *rhs, char *opb);
bool can_direct_8bit(Node *rhs);
bool gen_direct_8bit(Node *rhs, char *opb);
int gen_direct_lr_8bit(Node *node, char *opb);
bool can_direct_imm(Node *rhs);
bool gen_direct_imm(Node *rhs,char *opb, char *opa);
bool can_direct_ext(Node *rhs);
bool gen_direct_ext(Node *rhs,char *opb, char *opa);
bool can_direct_imm_ext(Node *rhs);
bool gen_direct_imm_ext(Node *rhs,char *opb, char *opa);
bool can_direct_ext_ix(Node *rhs);
bool gen_direct_ext_ix(Node *rhs,char *opb, char *opa);
bool can_direct(Node *rhs);
bool gen_direct(Node *rhs,char *opb, char *opa);
int gen_direct_lr(Node *node, char *opb, char *opa);
//
// gen_direct_long.c
//
int gen_direct_shl_long(Node *node,int64_t val);
int gen_direct_shr_long(Node *node,int64_t val);
void gen_direct_long_addsub_imm(Node *node, int64_t val);
void gen_direct_long_bitop_imm(Node *node, int64_t val);
//
// gen_long.c
//
bool gen_long_expr(Node *node);
bool gen_long_assign(Node *node);
bool gen_long_opeq(Node *node);
bool gen_long_rsub(Node *lhs);
//
// gen_float.c
//
char *float_literal_label(double fval);
void emit_float_literals(void);
void cmpf32x(int off);
void gen_expr_float(Node *node);
void gen_direct_pushl(int64_t val);
void pushlx(int off);
int count(void);


extern int depth;
//
// ix_tracking.c
//
void IX_invalidate(void);
unsigned IX_generation(void);
void IX_check(const MemOperand *mem);
typedef struct {
  enum { IX_UNKNOWN, IX_IMM, IX_EXT, IX_PTR } kind;
  char *base;
  int64_t off;
} IXState;

extern IXState IX_state;
void IX_changed(void);
void IX_invalidate_mem(const MemOperand *mem);

//
// gen_jump.c
//
bool is_compare(Node *node);
bool is_compare_or_not(Node *node);
bool is_boolean_result(Node *node);
Type *is_byte(Node *node);
bool gen_jump_if_false(Node *node,char *if_false);
bool gen_jump_if_true(Node *node,char *if_true);

//
// gen_mul.c
//
bool gen_mul8u(Node *node);
bool gen_mul8s(Node *node);
bool gen_mul16(Node *node);

//
// gen_bitfield.c
//
void load_bitfield(Node *node);
void assign_to_bitfield(Node *node);
void post_inc_dec_bitfield(Node *node);
void pre_inc_dec_bitfield(Node *node);

//
// unicode.c
//

int encode_utf8(char *buf, uint32_t c);
uint32_t decode_utf8(char **new_pos, char *p);
bool is_ident1(uint32_t c);
bool is_ident2(uint32_t c);
int display_width(char *p, int len);

//
// hashmap.c
//

typedef struct {
  char *key;
  int keylen;
  void *val;
} HashEntry;

typedef struct {
  HashEntry *buckets;
  int capacity;
  int used;
} HashMap;

void *hashmap_get(HashMap *map, char *key);
void *hashmap_get2(HashMap *map, char *key, int keylen);
void hashmap_put(HashMap *map, char *key, void *val);
void hashmap_put2(HashMap *map, char *key, int keylen, void *val);
void hashmap_delete(HashMap *map, char *key);
void hashmap_delete2(HashMap *map, char *key, int keylen);
void hashmap_test(void);

//
// main.c
//

bool file_exists(char *path);

extern StringArray include_paths;
extern bool opt_fcommon;
extern bool opt_nostatic_locals;
extern char *base_file;
extern char opt_O;
extern char opt_g;

extern bool opt_fbuiltin_memcpy;
extern bool opt_fbuiltin_memset;
extern bool opt_fbuiltin_strcpy;
extern bool opt_fbuiltin_signbit;
extern bool opt_fbuiltin_isnan;
extern bool opt_fbuiltin_isinf;
extern bool opt_fbuiltin_isfinite;
extern bool opt_fbuiltin_isnormal;
extern bool opt_fbuiltin_fpclassify;
extern bool opt_fbuiltin_ilogbf;
extern bool opt_fbuiltin_fabsf;
extern bool opt_fbuiltin_copysignf;
//
// gen_builtin.c
//
bool builtin_memset(Node *node);
bool builtin_memcpy(Node *node);
bool builtin_strcpy(Node *node);
//
// gen_builtin_float.c
//
bool builtin_signbit(Node *node);
bool builtin_isnan(Node *node);
bool builtin_isinf(Node *node);
bool builtin_isfinite(Node *node);
bool builtin_isnormal(Node *node);
bool builtin_fpclassify(Node *node);
bool builtin_ilogbf(Node *node);
bool builtin_fabsf(Node *node);
bool builtin_copysignf(Node *node);

extern bool opt_fdouble_as_float;
extern bool opt_foptimize;
