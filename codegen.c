#include "chibicc.h"

static FILE *output_file;
int depth;
static Obj *current_fn;

static void gen_stmt(Node *node);


__attribute__((format(printf, 1, 2)))
void println(char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(output_file, fmt, ap);
  va_end(ap);
  fprintf(output_file, "\n");
}

__attribute__((format(printf, 1, 2)))
void printout(char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(output_file, fmt, ap);
  va_end(ap);
}

char *new_label_count(char *fmt,int c)
{
  char *buf = calloc(1,strlen(fmt)+20); // 20?

  sprintf(buf, fmt, c);

  return buf;
}

char *new_label(char *fmt)
{
  return new_label_count(fmt,count());
}

char *new_jump_label(void)
{
  return new_label("L_%d");
}

typedef struct label_link {
  char *label;
  struct label_link *next;
} label_link_t;

label_link_t *llink = NULL;

static bool check_used_label(char *s)
{
  label_link_t *p = llink;

  while (p != NULL) {
    if (strcmp(s,p->label)==0) {
      return true;
    }
    p = p->next;
  }
  return false;
}

static void mark_used_label(char *s)
{
  if (check_used_label(s)) {
    return;
  }

  label_link_t *p = malloc(sizeof(label_link_t));

  p->label = s;
  p->next = llink;
  llink = p;
}


void push1(void) {	// push char parameter
  println("\tpshb");
  depth+=1;
}

void push(void) {
  println("\tpshb");
  println("\tpsha");
  depth+=2;
}

void pop1(void) {
  println("\tpulb");
  depth-=1;
}
void popa(void) {
  println("\tpula");
  depth-=1;
}
void pop(void) {
  println("\tpula");
  println("\tpulb");
  depth-=2;
}

void popx(void) {
  if (opt('O','s')) {
    println("\tjsr __popx");
  } else {
    println("\ttsx");
    println("\tldx 0,x");
    println("\tins");
    println("\tins");
  }
  IX_invalidate();
  depth-=2;
}

void ins(int n)
{
  for (int i=0; i<n; i++) {
    println("\tins");
  }
  depth -= n;

  return;
}

void sign_extend()
{
  println("\tclra");
  println("\tasrb");
  println("\trolb");
  println("\tsbca #0");
}

// 
// Removes stack args (flags may be affected).
//
void remove_args(int n)
{
  assert(depth>=n && n>=0);
  if (opt('g','2')) {
    println("; remove_args(%d), depth=%d",n,depth);
  }
  if (n==0) {
    return;
  }
  // function has @bp, and not use alloca()
  if ((current_fn->params
    || current_fn->stack_size)
  &&  !current_fn->use_alloca) {
    if (depth==n) { // Removes all stack args.
      if (n>=3 || (n>=2 && opt('O','2'))) {
        ldx_bp();
        println("\ttxs");
        depth = 0;
        return;
      }
    }
    if ((opt('O','s') && n*2 > depth+3) // Fewer bytes
    ||  (n*2 > depth+2)) {              // Reduce cycles?
      ldx_bp();
      for (int i=n; i<depth; i++) {
        println("\tdex");
        IX_invalidate();
      }
      println("\ttxs");
      depth -= n;
      return;
    }
  }
  if (opt('O','s')) {
    if (n<=8) {                      // Smaller than sts/lds
      ins(n);
      return;
    }
    if (n<=20) {                     // Smallest, but slower
      println("\tjsr __ins_i");
      println("\t.byte  %d",n);
      IX_invalidate();
      depth-=n;
      return;
    }
  }else{
    if (n*4 <= 34) {                 // Faster than sts/lds
      ins(n);
      return;
    }
  }
  println("; ins*%d",n);
  println("\tstaa @tmp2");		// 4
  println("\tsts @tmp1");		// 5
  println("\tldaa @tmp1+1");	// 3
  println("\tadda #<%d",n);// 2
  println("\tstaa @tmp1+1"); 	// 4
  println("\tldaa @tmp1");		// 3
  println("\tadca #>%d",n);// 2
  println("\tstaa @tmp1");		// 4
  println("\tlds @tmp1");		// 4
  println("\tldaa @tmp2");		// 3
  depth-=n;
}

static void des(int n)
{
  depth -= n;
  while (n-->0) {
    println("\tdes");
  }
}

void ldab_i(int n)
{
  if ((n & 0x00ff)==0) {
    println("\tclrb");
  } else {
    println("\tldab #<%d",n);
  }
}

void ldaa_i(int n)
{
  if ((n & 0x00ff)==0) {
    println("\tclra");
  } else {
    println("\tldaa #<%d",n);
  }
}

void ldd_i(int n)
{
  ldab_i(n);

  if ((n & 0x0ff00)!=0
  &&  (n & 0x00ff) == ((n & 0x0ff00)>>8)) {
    println("\ttba");
  } else {
    ldaa_i(n>>8);
  }
}

void ldx_i(int n)
{
  n = (uint16_t)n;
  if (IX_state.kind == IX_IMM && IX_state.base == NULL && IX_state.off == n) {
    if (opt('g','3')) {
      println("; optimize ldx #%d", n);
    }
    return;
  }
  println("\tldx #%d", n);
  IX_state = (IXState){.kind = IX_IMM, .base = NULL, .off = n};
  IX_changed();
}

void add_i(int n)
{
  if ((n & 0x00ff)==0) {
    if ((n & 0xff00)!=0) {
      println("\tadda #>%u",n);
    }
    return;
  }
  println("\taddb #<%u",n);
  println("\tadca #>%u",n);
}

void sub_i(int n)
{
  if ((n & 0xffff)==0) {
    println("\ttsta");
    return;
  }
  if ((n & 0x00ff)==0) {
    println("\tsuba #>%u",n);
    return;
  }
  println("\tsubb #<%u",n);
  println("\tsbca #>%u",n);
}

static void add_bp_off(int off)
{
  println("\taddb @bp+1");
  println("\tadca @bp");
  add_i(off);
}

void sub_bp_off(int off)
{
  println("\tsubb @bp+1");
  println("\tsbca @bp");
  if (off) {
    sub_i(off);
  }
}

void andb_i(int n)
{
  if ((n & 0x00ff)==0) {
    println("\tclrb");
  } else if ((n & 0x00ff)!=0x00ff) {
    println("\tandb #<%u",n);
  }
}

void and_i(int n)
{
  andb_i(n);
  if ((n & 0x0ff00)==0) {
    println("\tclra");
  } else if ((n & 0xff00)!=0xff00) {
    println("\tanda #>%u",n);
  }
}

void orab_i(int n)
{
  if ((n & 0x00ff)!=0) {
    println("\torab #<%u",n);
  }
}

void ora_i(int n)
{
  orab_i(n);
  if ((n & 0xff00)!=0) {
    println("\toraa #>%u",n);
  }
}

void eorb_i(int n)
{
  if ((n & 0x00ff)==0) {
    ;
  } else if ((n & 0x00ff)==0x00ff) {
    println("\tcomb");
  } else {
    println("\teorb #<%u",n);
  }
}

void eor_i(int n)
{
  eorb_i(n);

  if ((n & 0xff00)==0) {
    ;
  } else if ((n & 0xff00)==0xff00) {
    println("\tcoma");
  } else {
    println("\teora #>%u",n);
  }
}

//
// push @long
//
// push32/32x/32bx/32dx destroy IX
//
void pushl(void) {
  if (opt('O','2')) {
    println("\tldab @long+3");
    println("\tpshb");
    println("\tldab @long+2");
    println("\tpshb");
    println("\tldab @long+1");
    println("\tpshb");
    println("\tldab @long");
    println("\tpshb");
    depth+=4;
    return;
  }
  println("\tjsr __push32");
  IX_invalidate();
  depth+=4;
}

void popl(void) {
  if (opt('O','2')) {
    println("\tpulb");
    println("\tstab @long");
    println("\tpulb");
    println("\tstab @long+1");
    println("\tpulb");
    println("\tstab @long+2");
    println("\tpulb");
    println("\tstab @long+3");
    depth-=4;
    return;
  }
  println("\tjsr __pop32");
  IX_invalidate();
  depth-=4;
}

void pushf(void) {
  pushl();
}

void popf(void) {
  popl();
}

//
//  align_to(n, align) returns n.
//  6800: no alignment
//
int align_to(int n, int align) {
  return n;
//  return (n + align - 1) / align * align;
}

void negd()
{
  println("\tnega");
  println("\tnegb");
  println("\tsbca #0");
}

void inx_dex(int n)
{
  for (int i=0; i<n; i++) {
    println("\tinx");
  }
  for (int i=0; i>n; i--) {
    println("\tdex");
  }
  if (n) {
    if (IX_state.kind == IX_IMM) {
      if (IX_state.base == NULL) {
        IX_state.off = (uint16_t)(IX_state.off + n);
      } else {
        IX_state.off += n;
      }
      IX_changed();
    } else {
      IX_invalidate();
    }
  }
}

void abx()
{
  println("\tjsr __abx");
  IX_invalidate();
}

void adx()
{
  println("\tjsr __adx");
  IX_invalidate();
}

void ldx_bp()
{
  if (IX_state.kind == IX_EXT && IX_state.base != NULL
  &&  strcmp(IX_state.base, "@bp") == 0 && IX_state.off == 0) {
    if (opt('g','3')) {
      println("; optimize ldx @bp");
    }
  } else {
    if (opt('g','3')) {
      println("; stack depth = %d",depth);
    }
    if(depth==0 && !current_fn->use_alloca) {
      println("\ttsx");
    }else if (!current_fn->use_bp) {
      // function has no @bp. depth = @bp - sp
      println("\ttsx");
      for (int i=0; i<depth; i++) {
        println("\tinx");
      }
    }else{
      println("\tldx @bp");	// can't use tsx for VLA/alloca
    }
    IX_state = (IXState){.kind = IX_EXT, .base = "@bp", .off = 0};
    IX_changed();
  }
}

void ldx_nX(int off)
{
  println("\tldx %d,x",off);
  if (IX_state.kind == IX_EXT && IX_state.base != NULL
  &&  strcmp(IX_state.base, "@bp") == 0 && IX_state.off == 0) {
    IX_state = (IXState){.kind = IX_PTR, .off = off};
    IX_changed();
  } else {
    IX_invalidate();
  }
}

MemOperand *ldx_nX_mem(const MemOperand *mem)
{
  IX_check(mem);
  ldx_nX(mem->off);
  MemOperand *new_mem = calloc(1, sizeof(MemOperand));
  *new_mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = 0, .gen = IX_generation()};
  return new_mem;
}

bool is_decay_type(Type *ty)
{
  switch (ty->kind) {
  case TY_ARRAY:
  case TY_FUNC:
  case TY_VLA:
    return true;
  }
  return false;
}

void ldx_bp_nX(int off)
{
  if (IX_state.kind == IX_PTR && IX_state.off == off){
    if (opt('g','3')) {
      println("; optimize ldx %d,x",off);
    }
    return;
  }
  ldx_bp();
  ldx_nX(off);
}

bool can_ldx_ext(Node *node)
{
  return test_addr_ext(node);
}

void gen_ldx_ext(Node *node)
{
  ldx_mem(gen_addr_ext(node));
}

bool can_cpx_ext(Node *node)
{
  return test_addr_ext(node);
}

void gen_cpx_ext(Node *node)
{
  cpx_mem(gen_addr_ext(node));
}

bool can_stx_ext(Node *node)
{
  return test_addr_ext(node);
}

void gen_stx_ext(Node *node)
{
  stx_mem(gen_addr_ext(node));
}

void invalidate_ext(Node *node)
{
  IX_invalidate_mem(gen_addr_ext(node));
}

void ldx_label(char *s)
{
  ldx_mem(&(MemOperand){.kind = MEM_IMM, .base = s, .off = 0});
}

void tfr_dx()
{
  println("\tjsr __tfr_dx");
  IX_invalidate();
}

static void load32x(int off)
{
  if (off==0) {
    println("\tjsr __load32x");
  }else if (1<=off && off<=255) {
    if (!opt('O','s') && off<=252 && current_fn->use_bp
    &&  IX_state.kind == IX_EXT && IX_state.base != NULL
    &&  strcmp(IX_state.base, "@bp") == 0 && IX_state.off == 0) {
      println("\tldx %d,x",off+2);
      println("\tstx @long+2");
      IX_invalidate();
      ldx_bp();
      println("\tldx %d,x",off);
      println("\tstx @long");
    }else{
      ldab_i(off);
      println("\tjsr __load32bx");
    }
    IX_invalidate();
  }else{
    ldd_i(off);
    println("\tjsr __load32dx");
    IX_invalidate();
  }
}

//
// store @long to off,x
//
static void store32x(int off)
{
  if (off == 0) {
    println("\tjsr __store32x");
  }else if (1<=off && off<=255) {
    ldab_i(off);
    println("\tjsr __store32bx");
    IX_invalidate();
  }else{
    ldd_i(off);
    println("\tjsr __store32dx");
    IX_invalidate();
  }
  return;
}

//
// node is local variable ?
//
bool is_local_var(Node *node)
{
  if (node->kind == ND_VAR
  &&  node->var->ty->kind != TY_VLA
  &&  node->ty->kind != TY_FUNC
  &&  node->ty->kind != TY_ARRAY
  &&  node->var->is_local ) {
    return 1;
  }
  return 0;
}
//
// node is local array ?
//
bool is_local_array(Node *node)
{
  if (node->kind != ND_VAR)
    return 0;
  if (node->var->ty->kind == TY_VLA)
    return 0;
  if (!node->var->is_local)
    return 0;
  if (node->ty->kind == TY_ARRAY)
     return 1;
  return 0;
}

//
// (ND_DEREF ty_uchar (+ TY_ARRAY(12) (ND_VAR TY_ARRAY(12) g global) 0))
//
bool is_local_array_with_constant(Node *node)
{
  int64_t val;

  if (node->kind  == ND_DEREF
  &&  node->lhs->kind == ND_ADD
  &&  is_local_array(node->lhs->lhs)
  &&  is_integer_constant(node->lhs->rhs,&val)) {
     return 1;
  }

  return 0;
}


bool is_global_var(Node *node)
{
  if (node->kind != ND_VAR)
    return 0;
  if (node->var->ty->kind == TY_VLA)
    return 0;
  if (node->var->is_local)
    return 0;
  if (node->ty->kind == TY_FUNC)
    return 0;
  if (node->ty->kind == TY_ARRAY)
    return 0;

  return 1;
}

bool is_global_array(Node *node)
{
   if (node->kind != ND_VAR)
     return 0;
   if (node->var->ty->kind == TY_VLA)
     return 0;
   if (node->var->is_local)
     return 0;
   if (node->ty->kind == TY_FUNC)
     return 0;
   if (node->ty->kind == TY_ARRAY)
     return 1;

   return 0;
}

//
// (ND_DEREF ty_uchar (+ TY_ARRAY(12) (ND_VAR TY_ARRAY(12) g global) 0))
//
bool is_global_array_with_constant(Node *node)
{
  int64_t val;

  if (node->kind  == ND_DEREF
  &&  node->lhs->kind == ND_ADD
  &&  is_global_array(node->lhs->lhs)
  &&  is_integer_constant(node->lhs->rhs,&val)) {
    return 1;
  }

  return 0;
}

Type *is_integer_constant(Node *node, int64_t *val)
{
  if (!node->ty)
    return NULL;

  if (node->kind != ND_NUM || !is_integer_or_ptr(node->ty))
    return NULL;

  if (val) {
    *val = node->val;
  }

  return node->ty;
}


Type *is_pointer_constant(Node *node, int64_t *val)
{
  if (node->kind == ND_CAST && node->ty->kind == TY_PTR) {
    node = node->lhs;
  }
  if (node->kind != ND_NUM || !is_integer_or_ptr(node->ty)){
    return NULL;
  }

  if (val) {
    *val = node->val;
  }

  return node->ty;
}

Type *is_long_constant(Node *node, int64_t *val)
{
  if (node->kind == ND_CAST && node->ty->kind == TY_LONG) {
    node = node->lhs;
  }
  if (node->kind != ND_NUM || !is_integer(node->ty)) {
    return NULL;
  }
  if (val) {
    *val = node->val;
  }

  return node->ty;
}

Type *is_flonum_constant(Node *node, double *val)
{
  if (node->kind != ND_NUM ||!is_flonum(node->ty)) {
    return NULL;
  }

  *val = node->fval;

  return node->ty;
}

//
// cf. https://www.zukeran.org/shin/d/2024/12/30/6800-programing-11/
//
void gen_shl(Type *ty, uint64_t val)
{
  assert(is_int8(ty)||is_int16(ty));
  if (val==0) return;

  switch(ty->size){
  case 1:
    if (val >= 8) {
      println("\tclrb");
      return;
    }

    switch(val) {
    case 6:                 // 8cyc, 5bytes
      println("\trorb");
      println("\trorb");
      println("\trorb");
      println("\tandb #$C0");
      return;

    case 7:                 // 6cyc, 4bytes
      println("\trorb");
      println("\trorb");
      println("\tandb #$80");
      return;
    }
    for (int i=0; i<val; i++) {   // 1-5,  2*n cyc, n bytes
      println("\taslb");
    }
    return;

  case 2:
    if (val >= 16) {        // TODO: bit field
      println("\tclrb");
      println("\tclra");
      return;
    }

    switch(val) {
    case 6:                 // 22cyc, 10bytes
      println("\tpsha");    // exchange A<->B
      println("\ttba");
      println("\tpulb");
      println("\tlsrb");
      println("\trora");
      println("\trorb");
      println("\trora");
      println("\trorb");
      println("\tandb #$C0");
      return;

    case 7:                 // 10cyc, 6bytes
      println("\tlsra");
      println("\ttba");
      println("\trora");
      println("\trorb");
      println("\tandb #$80");
      return;

    case 8:                 // 4cyc,  2bytes
    case 9:                 // 6cyc,  3bytes
    case 10:                // 8cyc,  4bytes
    case 11:                // 10cyc, 5bytes
    case 12:                // 12cyc, 6bytes
    case 13:                // 14cyc, 7bytes
      println("\ttba");
      println("\tclrb");
      for (int i=8; i<val; i++) {
        println("\tasla");
      }
      return;

    case 14:                // 12cyc, 6bytes
    case 15:                // 8cyc,  4bytes
      println("\tclra");
      for (int i=val; i<=15; i++) {
        println("\tlsrb");
        println("\trora");
      }
      println("\tclrb");
      return;
    }
    for (int i=0; i<val; i++) {   // 1-5, 4*n cyc, 2*n bytes
      println("\taslb");
      println("\trola");
    }
    return;
  }
  assert(0); // ty->size!=1 && !=2
}

void gen_shr(Type *ty, uint64_t val)
{
  assert (is_int8(ty)||is_int16(ty));
  if (val==0) return;

  switch(ty->size){
  case 1:
    if (ty->is_unsigned) {
      if (val >= 8) {
        println("\tclrb");
        return;
      }

      switch(val) {
      case 6:   // 8cyc, 5bytes
        println("\taslb");
        println("\trolb");
        println("\trolb");
        println("\tandb #$03");
        return;

      case 7:   // 6cyc, 4bytes
        println("\taslb");
        println("\trolb");
        println("\tandb #$01");
        return;
      }
      for (int i=0; i<val; i++) {   // 2*n cyc, n bytes
        println("\tlsrb");
      }
    }else{
      if (val >= 7) {   // 6cyc, 5bytes
        println("\taslb");
        println("\tldab #0");
        println("\tsbcb #0");
        return;
      }

      switch(val) {
      case 6:   // 10cyc, 7bytes
        if (opt('O','s')) break;

        // B=abcdefgh -> B=cdefgh0a, C=b -> B=aaaaaaab
        println("\taslb");
        println("\trolb");
        println("\tdecb");
        println("\tandb #$02");
        println("\tadcb #$FE");
        return;
      }
      for (int i=0; i<val; i++) {   // 2*n cyc, n bytes
        println("\tasrb");
      }
    }
    return;

  case 2:
    if (ty->is_unsigned) {
      if (val >= 16) {
        println("\tclrb");
        println("\tclra");
        return;
      }
      if (val > 4) {
        println("; lsrd %d",(int)val);
      }

      switch(val) {
      case 6:   // 22cyc, 10bytes
        println("\taslb");
        println("\trola");
        println("\trolb");
        println("\trola");
        println("\trolb");
        println("\tpshb");
        println("\ttab");
        println("\tpula");
        println("\tanda #$03");
        return;

      case 7:   // 10cyc, 6bytes
        println("\taslb");
        println("\trola");
        println("\ttab");
        println("\trola");
        println("\tanda #$01");
        return;

      case 8:   // 4cyc,  2bytes
      case 9:   // 6cyc,  3bytes
      case 10:  // 8cyc,  4bytes
      case 11:  // 10cyc, 5bytes
      case 12:  // 12cyc, 6bytes
      case 13:  // 14cyc, 7bytes
        println("\ttab");
        for (int i=8; i<val; i++) {
          println("\tlsrb");
        }
        println("\tclra");
        return;

      case 14:  // 12cyc, 6bytes
      case 15:  // 8cyc,  4bytes
        println("\tclrb");
        for (int i=val; i<=15; i++) {
          println("\tasla");
          println("\trolb");
        }
        println("\tclra");
        return;
      }
      for (int i=0; i<val; i++) {   // 4*n cyc, 2*n bytes
        println("\tlsra");
        println("\trorb");
      }
    }else{
      if (val >= 15) {   // 8cyc, 5bytes
        println("\tclrb");
        println("\tasla");
        println("\tsbcb #0");
        println("\ttba");
        return;
      }
      if (val > 4) {
        println("; asrd %d",(int)val);
      }

      switch(val) {
      case 7:   // 10cyc, 6bytes
        println("\taslb");
        println("\trola");
        println("\ttab");
        println("\tsbca #0");
        println("\tsba");
        return;

      case 8:   // 8cyc,  6bytes
      case 9:   // 10cyc, 7bytes
      case 10:  // 12cyc, 8bytes
      case 11:  // 14cyc, 9bytes
      case 12:  // 16cyc, 10bytes
        if (opt('O','s')) {   // -1 byte, +2cyc if negative
          // https://www.zukeran.org/shin/d/2024/12/30/6800-programing-11/
          char *label = new_jump_label();
          println("\ttab");
          println("\tbpl %s",label);
          println("\tdeca");
          println("%s:",label);
          println("\tsba");
        }else{
          println("\ttab");
          println("\tasla");
          println("\tldaa #0");
          println("\tsbca #0");
        }
        for (int i=8; i<val; i++) {
          println("\tasrb");
        }
        return;

      case 13:  // 18cyc, 10bytes
        println("\tclrb");
        println("\tasla");
        println("\tsbcb #0");
        println("\tasla");
        println("\trolb");
        println("\tasla");
        println("\ttba");
        println("\trolb");
        println("\tasra");
        return;

      case 14:  // 12cyc, 7bytes
        println("\tclrb");
        println("\tasla");
        println("\tsbcb #0");
        println("\tasla");
        println("\ttba");
        println("\trolb");
        return;
      }
      for (int i=0; i<val; i++) {   // 4*n cyc, 2*n bytes
        println("\tasra");
        println("\trorb");
      }
    }
    return;
  }
  assert(0); // 1 and 2 bytes only. gen_direct_shr_long does long.
}

void gen_jsr_shift(NodeKind kind, Type *ty)
{
  switch (kind) {
  case ND_SHL:
  case ND_SHLEQ:
    switch (ty->size) {
    case 1:
      println("\tjsr __shl8");
      return;
    case 2:
      println("\tjsr __shl16");
      return;
    case 4:
      println("\tjsr __shl32");
      return;
    }
    break;
  case ND_SHR:
  case ND_SHREQ:
    switch (ty->size) {
    case 1:
      println("\tjsr __shr8%s", ty->is_unsigned ? "u" : "s");
      return;
    case 2:
      println("\tjsr __shr16%s", ty->is_unsigned ? "u" : "s");
      return;
    case 4:
      println("\tjsr __shr32%s", ty->is_unsigned ? "u" : "s");
      return;
    }
    break;
  }
  assert(0);
}


// Preserves @long.
static bool gen_base_sub(Node *base, int *off, char *opb, char *opa, bool test)
{
  if (base->kind == ND_ADDR) {
    if (is_global_var(base->lhs)
    ||  is_global_array(base->lhs)) {

      if (test) return true;

      if (*off == 0) {
        println("\t%s #<_%s", opb, base->lhs->var->name);
        println("\t%s #>_%s", opa, base->lhs->var->name);
      } else {
        println("\t%s #<_%s%+d", opb, base->lhs->var->name, *off);
        println("\t%s #>_%s%+d", opa, base->lhs->var->name, *off);
        *off = 0;
      }

      return true;
    }

    if (is_local_var(base->lhs)
    ||  is_local_array(base->lhs)) {

      if (test) return true;

      *off += base->lhs->var->offset;
      println("\t%s @bp+1", opb);
      println("\t%s @bp", opa);

      return true;
    }
  }
  if (can_direct(base)) {
    if (test) return true;
    return gen_direct(base, opb, opa);
  }
  return false;
}

static bool can_base(Node *base, char *opb, char *opa)
{
  int off = 0;
  return gen_base_sub(base, &off, opb, opa, true);
}

// Preserves @long.
static bool gen_base(Node *base, int *off, char *opb, char *opa)
{
  return gen_base_sub(base, off, opb, opa, false);
}


static Node *find_addr_expr_base(Node *node, int64_t *off, Node **index);

static Node *find_addr_off(Node *node, int64_t *off, Node **index)
{
  if (node->kind == ND_MEMBER) {
    *off += node->member->offset;
    return find_addr_off(node->lhs, off, index);
  }

  if (node->kind == ND_DEREF) {
    return find_addr_expr_base(node->lhs, off, index);
  }

  // TODO: need more check?
  Node *addr = new_copy(node);
  addr->kind = ND_ADDR;
  addr->lhs = node;
  addr->rhs = NULL;
  addr->ty = pointer_to(node->ty);

  return addr;
}


// char a[16], *p; int i;
// expr           base   off   index
// &a[i]          &a       0   i
// &a[i + 1]      &a       1   i
// p + 3          p        3   NULL
// &i             &i      0   NULL
static Node *find_addr_expr_base(Node *node, int64_t *off, Node **index)
{
  if (is_int16_or_ptr(node->ty) || is_decay_type(node->ty)) {
    int64_t val;

    switch (node->kind) {
    // &a[3]:   (ND_ADD a 3)            -> base:&a, off:3, index:NULL
    // &a[i+1]: (ND_ADD a (ND_ADD i 1)) -> base:&a, off:1, index:i
    case ND_ADD: {
      if (is_integer_constant(node->rhs,&val)) {
        *off += val;
        return find_addr_expr_base(node->lhs, off, index);
      }

      if (*index != NULL)
        return node;
      if (node->ty->kind != TY_PTR && node->ty->kind != TY_ARRAY)
        return node;

      Node *ptr;
      if (is_int16(node->lhs->ty)) {
        *index = node->lhs;
        ptr = node->rhs;
      } else if (is_int16(node->rhs->ty)) {
        *index = node->rhs;
        ptr = node->lhs;
      } else {
        return node;
      }

      *index = find_addr_expr_base(*index, off, index);

      Node *inner_index = NULL;
      Node *base = find_addr_expr_base(ptr, off, &inner_index);
      if (inner_index) {
        *index = new_binary(ND_ADD, inner_index, *index, node->tok);
        (*index)->ty = ty_uint;
      }
      return base;
    }

    // &a[-3]: (ND_SUB a 3)  -> base:&a, off:-3
    case ND_SUB:
      if (is_integer_constant(node->rhs,&val)) {
        *off -= val;
        return find_addr_expr_base(node->lhs, off, index);
      }
      return node;

    // (ND_CAST TY_PTR (ND_VAR TY_ARRAY a))
    case ND_CAST:
      if (is_int16_or_ptr(node->lhs->ty) || is_decay_type(node->lhs->ty)) {
        return find_addr_expr_base(node->lhs, off, index);
      }
      return node;

    // &a.b: (ND_ADDR (ND_MEMBER b (ND_VAR a)))
    case ND_ADDR:
      return find_addr_off(node->lhs, off, index);

    // Array expressions: a, s.a, *p
    // (ND_VAR a), (ND_MEMBER a (ND_VAR s)), (ND_DEREF p)
    case ND_VAR:
    case ND_MEMBER:
    case ND_DEREF:
      if (is_decay_type(node->ty)) {
        return find_addr_off(node, off, index);
      }
      return node;

    default:
      return node;
    }
  }
  return NULL;
}

bool find_local_addr(Node *node, int *offset)
{
  if (!is_ptr_or_array(node->ty)) {
    return false;
  }

  int64_t off = 0;
  Node *index = NULL;
  Node *base = find_addr_expr_base(node, &off, &index);
  if (!index && base && base->kind == ND_ADDR
  &&  (is_local_var(base->lhs) || is_local_array(base->lhs))) {
    *offset = base->lhs->var->offset + off;
    return true;
  }
  return false;
}

// Preserves none.
static int gen_base_off(Node *base, Node *index, int off)
{
  if (index == NULL) {
    if (!gen_base(base, &off, "ldab", "ldaa")) {
      gen_expr(base);
    }
    return off;
  }

  if (can_base(base, "addb", "adca")) {
    gen_expr(index);
    if (gen_base(base, &off, "addb", "adca")) {
      return off;
    }
    assert(0);
  }

  if (can_direct(index)) {
    gen_expr(base);
    if (gen_direct(index, "addb", "adca")) {
      return off;
    }
    assert(0);
  }

  gen_expr(index);

  push();
  gen_expr(base);
  println("\ttsx");
  println("\taddb 1,x");
  println("\tadca 0,x");
  ins(2);
  IX_invalidate();

  return off;
}


// Preserves none.
static int gen_addr_off(Node *node)
{
  switch (node->kind) {
  case ND_VAR:
    // Variable-length array, which is always local.
    if (node->var->ty->kind == TY_VLA) {
      println("\tldab @bp+1");
      println("\tldaa @bp");
      if (node->var->offset) {
        println("\taddb #<%d",node->var->offset);
        println("\tadca #>%d",node->var->offset);
      }
      tfr_dx();
      println("\tldab 1,x");
      println("\tldaa 0,x");
      return 0;
    }

    // Local variable
    if (node->var->is_local) {
      println("\tldab @bp+1");
      println("\tldaa @bp");
      return node->var->offset;
    }

    // Function and Global variable
    println("\tldab #<_%s", node->var->name);
    println("\tldaa #>_%s", node->var->name);
    return 0;
  case ND_DEREF:
  case ND_MEMBER: {
    int64_t off = 0;
    Node *index = NULL;
    Node *base = find_addr_off(node, &off, &index);

    return gen_base_off(base, index, off);
  }
  case ND_COMMA:
    gen_expr(node->lhs);
    return gen_addr_off(node->rhs);

  case ND_COMPLIT:
    gen_stmt(node->lhs);
    return gen_addr_off(node->rhs);

  case ND_FUNCALL:
    if (node->ret_buffer) {
      gen_expr(node);
      return 0;
    }
    break;
  case ND_ASSIGN:
  case ND_COND:
    if (node->ty->kind == TY_STRUCT || node->ty->kind == TY_UNION) {
      gen_expr(node);
      return 0;
    }
    break;
  case ND_VLA_PTR:
    println("\tldab @bp+1");
    println("\tldaa @bp");
    return node->var->offset;
  }

  error_tok(node->tok, "not an lvalue");
}


// Preserves none.
void gen_addr(Node *node)
{
  int off = gen_addr_off(node);

  if (off) {
    println("\taddb #<%d",off);
    println("\tadca #>%d",off);
  }
}

void gen_expr_x(Node *node);
int gen_expr_x_off(Node *node);
bool test_expr_x_off(Node *node);
bool test_expr_x(Node *node);
static MemOperand *gen_addr_to_ix(Node *node);

#define TRUE_MEM ((MemOperand *)1)

// Preserves D, X and @long.
static MemOperand *gen_addr_ext_sub(Node *node, bool test)
{
  int64_t off = 0;
  Node *index = NULL;
  Node *base;

  if (is_bitfield(node)) {
    return NULL;
  }
  base = find_addr_off(node, &off, &index);
  if (base == NULL
  ||  index != NULL) {
    return NULL;
  }
  if (base->kind == ND_ADDR
  &&  (is_global_var(base->lhs) || is_global_array(base->lhs))) {

    if (off < 0) return NULL;
    if (test) return TRUE_MEM;

    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_EXT, 
                        .base = format("_%s", base->lhs->var->name),
                         .off = off};
    return mem;
  }

  if (base->kind == ND_NUM) {
    if (test) return TRUE_MEM;

    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_EXT,
                        .base = NULL,
                        .off = (uint16_t)(base->val + off)};
    return mem;
  }

  return NULL;
}

// (!= ty_int (ND_CAST TY_PTR(10):u (ND_VAR TY_ARRAY(12) arr global)) (ND_CAST TY_PTR(10):u (ND_VAR TY_PTR(10) _L_5 global)))
// (!= ty_int (ND_CAST TY_PTR(10):u (+ TY_ARRAY(12) (ND_VAR TY_ARRAY(12) arr global) 0)) (ND_CAST TY_PTR(10):u (ND_VAR TY_PTR(10) _L_5 global)))
// (!= ty_int (ND_CAST TY_PTR(10):u (+ TY_ARRAY(12) (ND_VAR TY_ARRAY(12) arr global) 100)) (ND_CAST TY_PTR(10):u (ND_VAR TY_PTR(10) _L_5 global)))
// Preserves D, X and @long.
static MemOperand *gen_addr_imm_sub(Node *node, bool test)
{
  int64_t off = 0;
  Node *index = NULL;
  Node *base = find_addr_expr_base(node, &off, &index);

  if (index || base == NULL) {
    return NULL;
  }

  if (base->kind != ND_ADDR) {
    return NULL;
  }

  if (!is_global_var(base->lhs)
  &&  !is_global_array(base->lhs)
  &&  !(base->lhs->kind == ND_VAR && base->lhs->ty->kind == TY_FUNC)) {
    return NULL;
  }
  if (off < 0) return NULL;
  if (test) return TRUE_MEM;

  MemOperand *mem = calloc(1, sizeof(MemOperand));
  *mem = (MemOperand){.kind = MEM_IMM, .base = format("_%s", base->lhs->var->name), .off = off};
  return mem;
}

static bool get_operand_imm_ext(Node *node, MemOperand *mem)
{
  int64_t val;
  if (is_integer_constant(node, &val)) {
    *mem = (MemOperand){.kind = MEM_IMM, .base = NULL, .off = val};
    return true;
  }
  if (test_addr_imm(node)) {
    *mem = *gen_addr_imm(node);
    return true;
  }
  if (test_addr_ext(node)) {
    *mem = *gen_addr_ext(node);
    return true;
  }
  return false;
}

bool can_ldx_imm(Node *node)
{
  int64_t val;

  return is_integer_constant(node, &val) || test_addr_imm(node);
}

void gen_ldx_imm(Node *node)
{
  int64_t val;

  if (is_integer_constant(node, &val)) {
    ldx_i(val);
    return;
  }
  ldx_mem(gen_addr_imm(node));
}

void op16_x(int off, char *opb, char *opa)
{
  println("\t%s %d,x",opb,off+1);
  println("\t%s %d,x",opa,off);
}

void incdec16_mem(const MemOperand *mem, int val)
{
  assert(abs(val)<=1);
  if (val==1) {
    char *label = new_jump_label();
    println("\tinc %s",make_byte_operand(mem,1));
    println("\tbne %s",label);
    println("\tinc %s",make_byte_operand(mem,0));
    println("%s:",label);
  } else if (val==-1) {
    char *label = new_jump_label();
    println("\ttst %s",make_byte_operand(mem,1));
    println("\tbne %s",label);
    println("\tdec %s",make_byte_operand(mem,0));
    println("%s:",label);
    println("\tdec %s",make_byte_operand(mem,1));
  }
  IX_invalidate_mem(mem);
}

void gen_shl_mem(const MemOperand *mem, Type *ty, int val)
{
  assert(val > 0);
  assert(ty->size == 1 || ty->size == 2 || ty->size == 4);
  for (int i=0; i<val; i++) {
    println("\tasl %s", make_byte_operand(mem, ty->size - 1));
    for (int j=ty->size-2; j>=0; j--) {
      println("\trol %s", make_byte_operand(mem, j));
    }
  }
  IX_invalidate_mem(mem);
}

void gen_shr_mem(const MemOperand *mem, Type *ty, int val)
{
  assert(val > 0);
  assert(ty->size == 1 || ty->size == 2 || ty->size == 4);
  char *op = "asr";
  if (ty->is_unsigned) {
    op = "lsr";
  }
  for (int i=0; i<val; i++) {
    println("\t%s %s", op, make_byte_operand(mem, 0));
    for (int j=1; j<ty->size; j++) {
      println("\tror %s", make_byte_operand(mem, j));
    }
  }
  IX_invalidate_mem(mem);
}

// Preserves D and @long.
static bool gen_expr_x_sub(Node *node,bool test)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;
  int off;
  int64_t val;

  if (is_bitfield(node)) {
    return false;
  }
  if (!is_int16_or_ptr(node->ty)) {
    return false;
  }
  switch(node->kind) {
  case ND_NUM: {
    switch (node->ty->kind) {
    case TY_FLOAT:
    case TY_DOUBLE:
    case TY_LDOUBLE:
      return false;
    case TY_LONG:
      return false;
    case TY_BOOL:
    case TY_CHAR:
    case TY_SHORT:
    case TY_INT:
    case TY_PTR:
    case TY_ENUM:
      if (test) return true;
      ldx_i(node->val);
      return true;
    }
    return false;
  } // ND_NUM
  case ND_NEG:
    return false;
  case ND_VAR:
    if (is_int16_or_ptr(node->ty)) {
      if (is_global_var(node)) {
        if (test) return true;
        gen_ldx_ext(node);
        return true;
      }
      if (is_local_var(node)) {
        off = node->var->offset;
        if (off < 0 || off >= 256) return false;
        if (test) return true;
        ldx_bp_nX(off);
        return true;
      }
    }
    return false;
  case ND_MEMBER:
  case ND_DEREF: {
    if (can_ldx_ext(node)) {
      if (test) return true;
      gen_ldx_ext(node);
      return true;
    }
    if (test_addr_ix(node)) {
      if (test) return true;
      ldx_nX_mem(gen_addr_ix(node));
      return true;
    }
    if (node->kind == ND_DEREF && test_expr_x(lhs)) {
      if (test) return true;
      gen_expr_x(lhs);
      ldx_nX(0);
      return true;
    }
    return false;
  } // ND_DEREF
  case ND_POST_INCDEC:
  case ND_PRE_INCDEC:
    if (!is_int16_or_ptr(node->ty)
    ||  !is_integer_constant(rhs,&val)) {
      return false;
    }
    if (is_int16(node->ty)) {
      assert(val == 1 || val == -1);
    }
    if (is_global_var(lhs)
    &&  abs(val)<=2) {
      if (test) return true;
      gen_ldx_ext(lhs);
      inx_dex(val);
      gen_stx_ext(lhs);
    } else if (abs(val)==1
    &&  test_addr_ix(lhs)) {
      if (test) return true;
      MemOperand *mem = gen_addr_ix(lhs);
      incdec16_mem(mem,val);
      mem = ldx_nX_mem(mem);
    } else {
      return false;
    }
    if (node->kind == ND_POST_INCDEC) {
      inx_dex(-val);
    }
    return true;
  // (ND_ADDR (ND_VAR TY_FLOAT(6) f +0 ))
  // (ND_ADDR (ND_DEREF ty_uchar (ND_CAST TY_PTR(10) 63060)))
  case ND_ADDR: {
    if (can_ldx_imm(node)) {
      if (test) {
        return true;
      }
      gen_ldx_imm(node);
      return true;
    }
    if (node->lhs->kind == ND_DEREF) {
      if (test_expr_x(node->lhs->lhs)) {
        if (test) return true;
        gen_expr_x(node->lhs->lhs);
        return true;
      }
      return false;
    }
    if (is_local_var(lhs)) {
      if (abs(lhs->var->offset) > 2) return false;
      if (test) return true;
      ldx_bp();
      switch(lhs->var->offset) {
      case -2:
      case -1:
      case 1:
      case 2:
        inx_dex(lhs->var->offset);
        break;
      // case 0: // do nothing
      }
      return true;
    }
    return false;
  } // ND_ADDR;
  case ND_ASSIGN:
    return false;
  case ND_SHLEQ:
    if (is_int16_or_ptr(node->ty)
    &&  test_addr_ix(node->lhs)
    &&  is_integer_constant(node->rhs,&val)
    &&  val==1) {
      if (test) return true;
      MemOperand *mem = gen_addr_ix(node->lhs);
      gen_shl_mem(mem, node->lhs->ty, 1);
      mem = ldx_nX_mem(mem);
      return true;
    }
    return false;
//  (>>= ty_ushort (ND_VAR ty_ushort t +4 ) (ND_NUM TY_CHAR(2) 1))
  case ND_SHREQ:
    if (is_int16_or_ptr(node->ty)
    &&  test_addr_ix(node->lhs)
    &&  is_integer_constant(node->rhs,&val)
    &&  val==1) {
      if (test) return true;
      MemOperand *mem = gen_addr_ix(node->lhs);
      gen_shr_mem(mem, node->lhs->ty, 1);
      mem = ldx_nX_mem(mem);
      return true;
    }
    return false;
//case ND_STMT_EXPR:
//case ND_COMMA:
  case ND_CAST: {
    if (!is_int16_or_ptr(node->ty)) {
      return false;
    }
    // (ND_CAST TY_PTR(10) (ND_VAR TY_ARRAY(12) p +0 ))
    if (node->kind == ND_CAST
    &&  node->ty->kind == TY_PTR
    &&  is_local_array(node->lhs)
    &&  node->lhs->var->offset<=6) {
      if (test) return true;
      ldx_bp();
      inx_dex(node->lhs->var->offset);
      return true;
    }
    if (is_decay_type(lhs->ty) && can_ldx_imm(node)) {
      if (test) {
        return true;
      }
      gen_ldx_imm(node);
      return true;
    }
    if (!is_int16_or_ptr(node->lhs->ty)) {
      return false;
    }
    if (test_expr_x(lhs)) {
      if (test) return true;
      gen_expr_x(lhs);
      return true;
    }
    return false;
  } // ND_CAST:
// case ND_MEMZERO:
// case ND_COND:
// case ND_NOT:
// case ND_BITNOT:
// case ND_LOGAND:
// case ND_LOGOR:
// case ND_FUNCALL:
// case ND_LABEL_VAL:
  //; (+ ty_int (ND_VAR ty_int y +0 ) 1)
  case ND_ADD:
  case ND_SUB:
    if (can_ldx_imm(node)) {
      if (test) {
        return true;
      }
      gen_ldx_imm(node);
      return true;
    }
    if (is_int16_or_ptr(node->ty)
    &&  is_int16_or_ptr(lhs->ty)
    &&  test_expr_x(lhs)
    &&  is_integer_constant(rhs,&val)) {
      if (node->kind == ND_SUB) {
        val = -val;
      }
      switch(val) {
      case 0:
        if (test) return true;
        gen_expr_x(lhs);
        return true;
      case 1:
      case 2:
      case -1:
      case -2:
        if (test) return true;
        gen_expr_x(lhs);
        inx_dex(val);
        return true;
      }
    }
    return false;
  default:
  }
  if (test) return false;
  error_tok(node->tok, "invalid expression at %s node->kind %d",__func__,node->kind);
}

// Preserves D and @long.
void gen_expr_x(Node *node)
{
  if (!gen_expr_x_sub(node,false)) {
    error_tok(node->tok, "invalid expression at %s node->kind %d",__func__,node->kind);
  }
}

// Preserves none.
static void gen_expr_to_x(Node *node)
{
  switch (node->kind) {
  case ND_COND: {
    int c = count();
    char *L_else = new_label_count("L_else_%d",c);
    char *L_end  = new_label_count("L_end_%d",c);

    if (!gen_jump_if_false(node->cond,L_else)){
      assert(0);
    }
    gen_expr_to_x(node->then);
    println("\tjmp %s",L_end);
    println("%s:", L_else);
    IX_invalidate();
    gen_expr_to_x(node->els);
    println("%s:", L_end);
    IX_invalidate();
    return;
  }
  default:
    break;
  }
  if (test_expr_x(node)) {
    gen_expr_x(node);
    return;
  }
  if (is_int16_or_ptr(node->ty)
  &&  (node->kind == ND_VAR || node->kind == ND_DEREF
    || (node->kind == ND_MEMBER && !is_bitfield(node)))) {
    ldx_nX_mem(gen_addr_to_ix(node));
    return;
  }
  gen_expr(node);
  tfr_dx();
}

// Preserves D and @long.
static MemOperand *gen_base_x_off_sub(Node *base, int off, bool test)
{
  if (off < 0) {
    return NULL;
  }
  if (test_addr_imm(base)) {
    if (test) return TRUE_MEM;
    MemOperand *imm = gen_addr_imm(base);
    imm->off += off;
    ldx_mem(imm);
    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = 0, .gen = IX_generation()};
    return mem;
  }
  if (base->kind == ND_ADDR
  &&  (is_local_var(base->lhs) || is_local_array(base->lhs))) {
    if (base->lhs->var->offset + off > 252) {
      return NULL;
    }
    if (test) return TRUE_MEM;
    ldx_bp();
    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_IX, .base = "@bp", .off = base->lhs->var->offset + off, .gen = IX_generation()};
    return mem;
  }
  if (base->kind == ND_ADDR
  &&  base->lhs->kind == ND_VAR
  &&  base->lhs->var->ty->kind == TY_VLA) {
    if (base->lhs->var->offset > 252 || off > 252) {
      return NULL;
    }
    if (test) return TRUE_MEM;
    ldx_bp_nX(base->lhs->var->offset);
    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = off, .gen = IX_generation()};
    return mem;
  }
  if (is_int16_or_ptr(base->ty)
  &&  can_load_x(base->ty)
  &&  test_expr_x(base)) {
    if (off > 252) {
      return NULL;
    }
    if (test) return TRUE_MEM;
    gen_expr_x(base);
    MemOperand *mem = calloc(1, sizeof(MemOperand));
    *mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = off, .gen = IX_generation()};
    return mem;
  }
  return NULL;
}

static bool test_base_x_off(Node *base, int off)
{
  return gen_base_x_off_sub(base, off, true) != NULL;
}

// Preserves D and @long.
static MemOperand *gen_base_x_off(Node *base, int off)
{
  return gen_base_x_off_sub(base, off, false);
}

// Preserves D and @long.
static MemOperand *gen_expr_x_off_sub(Node *node,bool test)
{
  int64_t off = 0;
  Node *index = NULL;
  Node *base = find_addr_expr_base(node, &off, &index);

  if (base != NULL
  &&  index == NULL
  &&  test_base_x_off(base, off)) {
    if (test) return TRUE_MEM;
    return gen_base_x_off(base, off);
  }

  if (!test_expr_x(node)) {
    return NULL;
  }
  if (test) return TRUE_MEM;
  gen_expr_x(node);
  MemOperand *mem = calloc(1, sizeof(MemOperand));
  *mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = 0, .gen = IX_generation()};
  return mem;
}

// Preserves D and @long.
int gen_expr_x_off(Node *node)
{
  return gen_expr_x_off_sub(node,false)->off;
}

bool test_expr_x_off(Node *node)
{
  return gen_expr_x_off_sub(node,true) != NULL;
}

bool test_expr_x(Node *node)
{
  return  gen_expr_x_sub(node,true);
}

// Generate a value in D (B for 8-bit values).
// Preserves X and @long.
static bool gen_expr_d_sub(Node *node, bool test)
{
  if (!is_int8(node->ty) && !is_int16_or_ptr(node->ty)) {
    return false;
  }

  node = skip_empty_cast(node);
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;

  switch (node->kind) {
  case ND_NUM:
    if (test) return true;
    if (is_int8(node->ty)) {
      ldab_i(node->val);
    } else {
      ldd_i(node->val);
    }
    return true;

  case ND_ADDR:
    if (can_direct_imm(node)) {
      if (test) return true;
      gen_direct_imm(node, "ldab", "ldaa");
      return true;
    }
    return false;

  case ND_VAR:
  case ND_MEMBER:
  case ND_DEREF:
    if (is_int8(node->ty) && can_direct_8bit_ext(node)) {
      if (test) return true;

      gen_direct_8bit_ext(node, "ldab");

      return true;
    }

    if (is_int16_or_ptr(node->ty) && can_direct_ext(node)) {
      if (test) return true;

      gen_direct_ext(node, "ldab", "ldaa");

      return true;
    }

    return false;

  case ND_CAST:
    if (node->ty->kind == TY_BOOL) {
      if (test_expr_d(lhs)) {
        if (test) return true;

        gen_expr_d(lhs);

        if (is_int8(lhs->ty)) {
          println("\tnegb");
          println("\trolb");
          println("\tandb #1");
        } else {
          println("\taba");
          println("\tadca #$FF");
          println("\tldab #0");
          println("\trolb");
        }

        return true;
      }

      return false;
    }

    if (node->ty->kind == TY_CHAR) {
      if (can_direct_8bit_imm_ext(node)) {

        if (test) return true;

        gen_direct_8bit_imm_ext(node, "ldab");

        return true;
      }
      if (test_expr_d(lhs)) {
        if (test) return true;

        gen_expr_d(lhs);

        return true;
      }
      return false;
    }

    // 16-bit integer or pointer
    if (can_direct_imm_ext(node)) {
      if (test) return true;

      gen_direct_imm_ext(node, "ldab", "ldaa");

      return true;
    }
    if (test_expr_d(lhs)) {
      if (test) return true;

      gen_expr_d(lhs);

      if (is_int8(lhs->ty)) {
        if (lhs->ty->is_unsigned) {
          println("\tclra");
        } else {
          sign_extend();
        }
      }

      return true;
    }
    return false;

  case ND_ADD:
  case ND_SUB:
    if (can_direct_imm(node)) {
      if (test) return true;
      gen_direct_imm(node, "ldab", "ldaa");
      return true;
    }
    if (is_int16(node->ty)
    &&  is_int16_or_ptr(lhs->ty)
    &&  can_direct_imm_ext(rhs)
    &&  test_expr_d(lhs)) {
      if (test) return true;

      gen_expr_d(lhs);

      if (node->kind == ND_ADD) {
        gen_direct_imm_ext(rhs, "addb", "adca");
      } else {
        gen_direct_imm_ext(rhs, "subb", "sbca");
      }

      return true;
    }
    return false;

  default:
    return false;
  }
}

bool test_expr_d(Node *node)
{
  return gen_expr_d_sub(node,true);
}

// Preserves X and @long.
void gen_expr_d(Node *node)
{
  if (!gen_expr_d_sub(node,false)) {
    assert(0);
  }
}


// Preserves D and @long.
static MemOperand *gen_addr_ix_sub(Node *node,bool test)
{
//Node *rhs = node->rhs;

  if (is_bitfield(node)) {
    return NULL;
  }
  switch (node->kind) {
  case ND_VAR:
  case ND_DEREF:
  case ND_MEMBER: {
    int64_t off = 0;
    Node *index = NULL;
    Node *base = find_addr_off(node, &off, &index);

    if (base == NULL) {
      return NULL;
    }
    if (index != NULL) {
      return NULL;
    }
    if (!test_base_x_off(base, off)) {
      return NULL;
    }
    if (test) return TRUE_MEM;
    return gen_base_x_off(base, off);
  }
  case ND_COMMA:
  case ND_COMPLIT:
    return NULL;
  case ND_FUNCALL:
    return NULL;
  case ND_ASSIGN:
  case ND_COND:
    return NULL;
  case ND_VLA_PTR:
    return NULL;
  }
  if (test) return NULL;
  error_tok(node->tok, "not an lvalue at gen_addr_ix, node->kind %d",node->kind);
}

// Preserves D, X and @long.
MemOperand *gen_addr_ext(Node *node)
{
  return gen_addr_ext_sub(node, false);
}

bool test_addr_ext(Node *node)
{
  return gen_addr_ext_sub(node, true) != NULL;
}

// Preserves D, X and @long.
MemOperand *gen_addr_imm(Node *node)
{
  return gen_addr_imm_sub(node, false);
}

bool test_addr_imm(Node *node)
{
  return gen_addr_imm_sub(node, true) != NULL;
}

// Preserves D and @long.
MemOperand *gen_addr_ix(Node *node)
{
  return gen_addr_ix_sub(node,false);
}

bool test_addr_ix(Node *node)
{
  return gen_addr_ix_sub(node,true) != NULL;
}

// Preserves D and @long.
MemOperand *gen_addr_ext_ix(Node *node)
{
  if (test_addr_ext(node)) {
    return gen_addr_ext(node);
  }
  return gen_addr_ix(node);
}

bool test_addr_ext_ix(Node *node)
{
  return test_addr_ext(node) || test_addr_ix(node);
}

char *make_byte_operand(const MemOperand *mem, int k)
{
  if (mem->kind == MEM_IX) {
    IX_check(mem);
    return format("%lld,x", (long long)(mem->off + k));
  }
  if (mem->kind == MEM_IMM) {
    char *sym = (mem->off == 0) ? mem->base : format("%s%+lld", mem->base, (long long)mem->off);
    return format("#%c%s", (k == 0) ? '>' : '<', sym);
  }
  assert(mem->kind == MEM_EXT);
  if (mem->base == NULL) {
    if (k == 0) {
      return format("%lld", (long long)mem->off);
    }
    return format("%lld+%d", (long long)mem->off, k);
  }
  long long off = mem->off + k;
  if (off == 0) {
    return mem->base;
  }
  return format("%s%+lld", mem->base, off);
}

static char *make_word_operand(const MemOperand *mem)
{
  assert(mem->kind == MEM_EXT || mem->kind == MEM_IMM);
  const char *prefix = "";
  if (mem->kind == MEM_IMM) {
    prefix = "#";
  }

  if (mem->base == NULL) {
    return format("%s%lld", prefix, (long long)mem->off);
  }
  if (mem->off == 0) {
    return format("%s%s", prefix, mem->base);
  }
  return format("%s%s%+lld", prefix, mem->base, (long long)mem->off);
}

void ldx_mem(const MemOperand *mem)
{
  assert(mem->kind == MEM_EXT || mem->kind == MEM_IMM);
  assert(mem->base == NULL || strpbrk(mem->base, "+-") == NULL);
  if (mem->kind == MEM_IMM && mem->base == NULL) {
    ldx_i(mem->off);
    return;
  }
  IXState state = {
    .kind = mem->kind == MEM_IMM ? IX_IMM : IX_EXT,
    .base = mem->base,
    .off = mem->off,
  };
  if (IX_state.kind == state.kind && IX_state.off == state.off
  &&  (IX_state.base == state.base
    || (IX_state.base != NULL && state.base != NULL
      && strcmp(IX_state.base, state.base) == 0))) {
    if (opt('g','3')) {
      println("; optimize ldx %s", make_word_operand(mem));
    }
    return;
  }
  println("\tldx %s", make_word_operand(mem));
  IX_state = state;
  IX_changed();
}

void stx_mem(const MemOperand *mem)
{
  assert(mem->kind == MEM_EXT);
  assert(mem->base == NULL || strpbrk(mem->base, "+-") == NULL);
  println("\tstx %s", make_word_operand(mem));
  IX_state = (IXState){.kind = IX_EXT, .base = mem->base, .off = mem->off};
}

void cpx_mem(const MemOperand *mem)
{
  assert(mem->kind == MEM_EXT || mem->kind == MEM_IMM);
  println("\tcpx %s", make_word_operand(mem));
}

void op_mem(const MemOperand *mem, Type *ty, char *opb, char *opa)
{
  switch (ty->size) {
  case 1:
    println("\t%s %s", opb, make_byte_operand(mem, 0));
    if (opa == NULL) {
      return;
    }
    if (strcmp(opa, "ldaa") == 0) {
      println("\tclra");
    } else {
      println("\t%s #0", opa);
    }
    return;
  case 2:
    println("\t%s %s", opb, make_byte_operand(mem, 1));
    if (opa) {
      println("\t%s %s", opa, make_byte_operand(mem, 0));
    }
    return;
  default:
    assert(0);
  }
}

void op_store_mem(const MemOperand *mem, Type *ty, char *opb, char *opa)
{
  switch (ty->size) {
  case 1:
    assert(opa == NULL);
    println("\t%s %s", opb, make_byte_operand(mem, 0));
    break;
  case 2:
    println("\t%s %s", opb, make_byte_operand(mem, 1));
    if (opa) {
      println("\t%s %s", opa, make_byte_operand(mem, 0));
    }
    break;
  default:
    assert(0);
  }
  IX_invalidate_mem(mem);
}

// Preserves none.
static MemOperand *gen_addr_to_ix(Node *node)
{
  if (test_addr_ix(node)) {
    return gen_addr_ix(node);
  }

  int64_t addr_off = 0;
  Node *index = NULL;
  Node *base = find_addr_off(node, &addr_off, &index);
  if (base
  &&  index == NULL
  &&  0 <= addr_off && addr_off <= 252
  &&  base->ty->kind == TY_PTR
  &&  (base->kind == ND_DEREF || base->kind == ND_VAR || base->kind == ND_MEMBER)) {
    MemOperand *mem = ldx_nX_mem(gen_addr_to_ix(base));
    mem->off = addr_off;
    return mem;
  }

  int off = gen_addr_off(node);

  if (off < 0 || off > 252) {
    println("\taddb #<%d",off);
    println("\tadca #>%d",off);
    off = 0;
  }
  tfr_dx();
  MemOperand *mem = calloc(1, sizeof(MemOperand));
  *mem = (MemOperand){.kind = MEM_IX, .base = NULL, .off = off, .gen = IX_generation()};
  return mem;
}

// Preserves none.
MemOperand *gen_addr_to_ext_ix(Node *node)
{
  if (test_addr_ext(node)) {
    return gen_addr_ext(node);
  }
  return gen_addr_to_ix(node);
}

// Preserves none.
void gen_addr_to_x(Node *node)
{
  switch (node->kind) {
  case ND_VAR:
    if (is_global_var(node) || is_global_array(node)) {
      Node *addr = new_unary(ND_ADDR, node, node->tok);
      addr->ty = pointer_to(node->ty);
      ldx_mem(gen_addr_imm(addr));
      return;
    }
    if (is_local_var(node) && 0 <= node->var->offset && node->var->offset <= 8) {
      ldx_bp();
      inx_dex(node->var->offset);
      return;
    }
    break;
  case ND_DEREF:
    gen_expr_to_x(node->lhs);
    return;
  default:
    break;
  }
  gen_addr(node);
  tfr_dx();
}

static void load32i(uint32_t val)
{
  uint16_t hi = (uint16_t)((val>>16)&0x0ffff);
  uint16_t lo = (uint16_t)(val&0x0ffff);

  println("\tldx #%u",lo);
  println("\tstx @long+2");
  if (lo+1 == hi){
    println("\tinx");
  }else if (lo-1 == hi){
    println("\tdex");
  }else if (hi!=lo) {
    println("\tldx #%u",hi);
  }
  println("\tstx @long");
  IX_invalidate();
}

void load(Type *ty) {
  switch (ty->kind) {
  case TY_ARRAY:
  case TY_STRUCT:
  case TY_UNION:
  case TY_FUNC:
  case TY_VLA:
    return;
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    println("\tjsr __load32");		// @long = (AccAB)");
    IX_invalidate();
    return;
  }

  if (ty->size == 1){
    println("\tjsr __load8");
  }else if (ty->size == 2){
    if (opt('O','2')) {
      tfr_dx();
      println("\tldab 1,x");
      println("\tldaa 0,x");
    }else{
      println("\tjsr __load16");
    }
  }else if (ty->size == 4){
    println("\tjsr __load32");
  }else{
    fprintf(stderr,"; load error, ty->size=%d\n",ty->size);
    assert(0);
  }
  IX_invalidate();
}

bool can_load_x(Type *ty)
{
  switch(ty->kind) {
  case TY_ARRAY:
  case TY_STRUCT:
  case TY_UNION:
  case TY_FUNC:
  case TY_VLA:
    return false;
  case TY_PTR:
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    return true;
  }
  return is_integer(ty);
}

void load_x(Type *ty,int off) {
  switch (ty->kind) {
  case TY_ARRAY:
  case TY_STRUCT:
  case TY_UNION:
  case TY_FUNC:
  case TY_VLA:
    return;
  case TY_LONG:
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    load32x(off);
    return;
  }

  if (ty->size == 1){
    println("\tldab %d,x",off);
  }else if (ty->size == 2){
    op16_x(off,"ldab","ldaa");
  }else if (ty->size == 4){
    load32x(off);
  }else
    println("  mov (%%rax), %%rax");
}

void load_var(Node *node)
{
  if (!is_scalar(node->ty)) {
    gen_addr(node);
    load(node->ty);
    return;
  }

  if (test_addr_ext(node)) {
    MemOperand *mem = gen_addr_ext(node);
    if (is_int8(node->ty)) {
      op_mem(mem, node->ty, "ldab", NULL);
      return;
    }
    if (is_int16_or_ptr(node->ty)) {
      op_mem(mem, node->ty, "ldab", "ldaa");
      return;
    }
    assert(node->ty->kind == TY_LONG
        || node->ty->kind == TY_FLOAT
        || node->ty->kind == TY_DOUBLE
        || node->ty->kind == TY_LDOUBLE);
    if (opt('O','2')) {
      println("\tldx %s", make_byte_operand(mem, 2));
      println("\tstx @long+2");
      println("\tldx %s", make_byte_operand(mem, 0));
      println("\tstx @long");
      IX_invalidate();
    } else {
      MemOperand imm = {.kind = MEM_IMM, .base = mem->base, .off = mem->off};
      ldx_mem(&imm);
      println("\tjsr __load32x");
    }
    return;
  }

  if (test_addr_ix(node)) {
    int off = gen_addr_ix(node)->off;
    load_x(node->ty, off);
    return;
  }

  int64_t off = 0;
  Node *index = NULL;
  Node *base = find_addr_off(node, &off, &index);
  if (base
  &&  index == NULL
  &&  base->ty->kind == TY_PTR
  &&  (base->kind == ND_DEREF || base->kind == ND_VAR || base->kind == ND_MEMBER)
  &&  0 <= off && off <= 252) {
    ldx_nX_mem(gen_addr_to_ix(base));
    load_x(node->ty, off);
    return;
  }

  if (node->kind == ND_DEREF && test_expr_x(node->lhs)) {
    gen_expr_x(node->lhs);
    load_x(node->ty, 0);
    return;
  }

  if (is_int8(node->ty) || is_int16_or_ptr(node->ty)) {
    off = gen_addr_off(node);
    if (0 < off && off <= 252) {
      tfr_dx();
      load_x(node->ty, off);
      return;
    }
    if (off) {
      println("\taddb #<%d", (int)off);
      println("\tadca #>%d", (int)off);
    }
  } else {
    gen_addr(node);
  }
  load(node->ty);
  return;
}

static void store(Type *ty) {

  switch (ty->kind) {
  case TY_STRUCT:
  case TY_UNION:
    if (ty->size==0) {
      ins(2);
      return;
    }
    println("; store struct/union from AB to *TOS, size %d in IX",ty->size);
    ldx_i(ty->size);
    println("\tjsr  __copy_struct");	// remove tos
    depth -= 2;
    IX_invalidate();
    return;
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    popx();
    store32x(0);                      // store @long to (0-3,x)");
    return;
  }

  popx();
  if (ty->size == 1){
    println("\tstab 0,x");
  }else if (ty->size == 2){
    println("\tstab 1,x");
    println("\tstaa 0,x");
  }else if (ty->size == 4){
    store32x(0);                      // store @long to (0-3,x)");
  }else
    assert(0);
}

static void clr_x(Type *ty,int off) {
  switch (ty->kind) {
  case TY_STRUCT:
  case TY_UNION:
    assert(0);
    return;
  }
  switch (ty->size) {
  case 1:
    println("\tclr %d,x",off);
    break;
  case 2:
    op16_x(off,"clr","clr");
    break;
  case 4:
    if (opt('O','s')) {
      println("\tclr %d,x",off+3);
      println("\tclr %d,x",off+2);
      println("\tclr %d,x",off+1);
      println("\tclr %d,x",off);
    }else{
      println("\tclrb");
      println("\tstab %d,x",off+3);
      println("\tstab %d,x",off+2);
      println("\tstab %d,x",off+1);
      println("\tstab %d,x",off);
    }
    break;
  default:
    println("  mov %%rax, (%%rdi)");
    assert(0);
  }
}

void store_x(Type *ty,int off) {
  switch (ty->kind) {
  case TY_STRUCT:
  case TY_UNION:
    if (ty->size==0)
      return;
    println("; store struct/union from *TOS to IX, size %d",ty->size);
    push();
    if (off!=0) {
      ldd_i(off);
      adx();
    }
    ldd_i(ty->size);
    println("\tjsr  __copy_struct2 ; store_X");
    depth -= 2; // copy_struct2 remove *TOS
    IX_invalidate();
    return;
  }
  switch (ty->size) {
  case 1:
    println("\tstab %d,x",off);
    break;
  case 2:
    op16_x(off,"stab","staa");
    break;
  case 4:
    store32x(off);
    break;
  default:
    assert(0);
  }
}

void cmp_zero(Type *ty) {

  switch(ty->kind){
  case TY_BOOL:
  case TY_CHAR:
    println("\ttstb");
    return;
  case TY_SHORT:
  case TY_INT:
  case TY_ENUM:
  case TY_PTR:
    println("\taba");
    println("\tadca #0");
    return;
  case TY_LONG:
    println("\tjsr __iszero32");
    return;
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    println("\tjsr __f32iszero");
    return;
  }
  println("\taba");
  println("\tadca #0");
  return;
  //error("; cmp_zero ty: %d",ty->kind);
}

enum { I8, I16, I32, I64, U8, U16, U32, U64, F32, F64, F80 };

static int getTypeId(Type *ty) {
  switch (ty->kind) {
  case TY_BOOL:
  case TY_CHAR:
    return ty->is_unsigned ? U8 : I8;
  case TY_SHORT:
    return ty->is_unsigned ? U16 : I16;
  case TY_INT:
  case TY_ENUM:
    return ty->is_unsigned ? U16 : I16;
  case TY_LONG:
    return ty->is_unsigned ? U32 : I32;
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    return F32;
  }
  return U16; // TY_PTR
}

static char i8i16[]  = "clra\n\tasrb\n\trolb\n\tsbca #0";
static char i8u16[]  = "clra\n\tasrb\n\trolb\n\tsbca #0";
static char i8i32[]  = "jsr __s8to32";
static char i8u32[]  = "jsr __s8to32";
static char i8i64[]  = ";jsr __s8to64";
//static char i8u64[]  = ";jsr __s8to64";
static char i8f32[]  = "clra\n\tasrb\n\trolb\n\tsbca #0\n\tjsr __i16tof32";
static char i8f64[]  = ";jsr __u8tof64";

static char u8i16[]  = "clra";
static char u8u16[]  = "clra";
static char u8i32[]  = "jsr __u8to32";
static char u8u32[]  = "jsr __u8to32";
static char u8i64[]  = ";jsr __u8to64";
//static char u8u64[]  = ";jsr __u8to64";
static char u8f32[]  = "clra\n\tjsr __u16tof32";
static char u8f64[]  = ";jsr __u8tof64";

static char i16i32[] = "jsr __s16to32";
static char i16u32[] = "jsr __s16to32";
static char i16i64[] = ";jsr __i16i64 " __FILE__;
static char i16f32[] = "jsr __i16tof32";
static char i16f64[] = "; jsr __i16f64 " __FILE__;

static char u16i32[] = "jsr __u16to32";
static char u16i64[] = ";jsr __u16i64 " __FILE__;
//static char u16u32[] = "jsr __u16to32";
static char u16f32[] = "jsr __u16tof32";
static char u16f64[] = ";jsr __u16tof32" __FILE__;

static char i32i8[] = "ldab @long+3";
static char i32u8[] = "ldab @long+3";
static char i32i16[] = "ldab @long+3\n\tldaa @long+2";
static char i32u16[] = "ldab @long+3\n\tldaa @long+2";
static char i32f32[] = "jsr __i32tof32";
static char i32i64[] = "; movsxd %eax, %rax";
static char i32f64[] = "; cvtsi2sdl %eax, %xmm0";

static char u32f32[] = "jsr __u32tof32";
static char u32i64[] = "; mov %eax, %eax";
static char u32f64[] = "; mov %eax, %eax; cvtsi2sdq %rax, %xmm0";

static char f32i8[] = "jsr __f32toi8";
static char f32u8[] = "jsr __f32tou8";
static char f32i16[] = "jsr __f32toi16";
static char f32u16[] = "jsr __f32tou16";
static char f32i32[] = "jsr __f32toi32";
static char f32u32[] = "jsr __f32tou32";
static char f32i64[] = "; cvttss2siq %xmm0, %rax";
static char f32u64[] = "; cvttss2siq %xmm0, %rax";
static char f32f64[] = "; cvtss2sd %xmm0, %xmm0";

static char i64i32[] = "; i64i32 " __FILE__;
static char i64u32[] = "; i64u32 " __FILE__;
static char i64f32[] = "; cvtsi2ssq %rax, %xmm0";
static char i64f64[] = "; cvtsi2sdq %rax, %xmm0";
static char u64f32[] = "; cvtsi2ssq %rax, %xmm0";
static char u64f64[] =
  "; test %rax,%rax; js 1f; pxor %xmm0,%xmm0; cvtsi2sd %rax,%xmm0; jmp 2f; "
  "1: mov %rax,%rdi; and $1,%eax; pxor %xmm0,%xmm0; shr %rdi; "
  "or %rax,%rdi; cvtsi2sd %rdi,%xmm0; addsd %xmm0,%xmm0; 2:";

static char f64i8[] = "; cvttsd2sil %xmm0, %eax; movsbl %al, %eax";
static char f64u8[] = "; cvttsd2sil %xmm0, %eax; movzbl %al, %eax";
static char f64i16[] = "; cvttsd2sil %xmm0, %eax; movswl %ax, %eax";
static char f64u16[] = "; cvttsd2sil %xmm0, %eax; movzwl %ax, %eax";
static char f64i32[] = "; cvttsd2sil %xmm0, %eax";
static char f64u32[] = "; cvttsd2siq %xmm0, %rax";
static char f64i64[] = "; cvttsd2siq %xmm0, %rax";
static char f64u64[] = "; cvttsd2siq %xmm0, %rax";
static char f64f32[] = "; cvtsd2ss %xmm0, %xmm0";

// ex. i32i16: i32->i16
static char *cast_table[][11] = {
  // i8   i16     i32     i64     u8     u16     u32     u64     f32     f64     f80
  {NULL,  i8i16,   i8i32,  i16i64, NULL,  i8u16,   i8u32,  i8i64, i8f32, i8f64, NULL}, // i8
  {NULL,  NULL,   i16i32, i16i64, NULL,  NULL,   i16u32, i16i64, i16f32, i16f64, NULL}, // i16
  {i32i8, i32i16, NULL,   i32i64, i32u8, i32u16, NULL,   i32i64, i32f32, i32f64, NULL}, // i32
  {i32i8, i32i16, i64i32, NULL,   i32u8, i32u16, i64u32, NULL,   i64f32, i64f64, NULL}, // i64

  {NULL,  u8i16,   u8i32,  i16i64, NULL,  u8u16,   u8u32,  u8i64, u8f32, u8f64, NULL}, // u8
  {NULL,  NULL,   u16i32, i16i64, NULL,  NULL,   u16i32, u16i64, u16f32, u16f64, NULL}, // u16
  {i32i8, i32i16, NULL,   u32i64, i32u8, i32u16, NULL,   u32i64, u32f32, u32f64, NULL}, // u32
  {i32i8, i32i16, i64i32, NULL,   i32u8, i32u16, i64u32, NULL,   u64f32, u64f64, NULL}, // u64

  {f32i8, f32i16, f32i32, f32i64, f32u8, f32u16, f32u32, f32u64, NULL,   f32f64, NULL}, // f32
  {f64i8, f64i16, f64i32, f64i64, f64u8, f64u16, f64u32, f64u64, f64f32, NULL,   NULL}, // f64
  {NULL,  NULL,   NULL,   NULL,   NULL,  NULL,   NULL,   NULL,   NULL,   NULL,   NULL}, // f80
};

static void cast(Type *from, Type *to) {
  if (to->kind == TY_VOID)
    return;

  if (to->kind == TY_BOOL) {
    if (from->kind == TY_BOOL)
      return;
    if (from->kind == TY_CHAR) {
      println("\tnegb");    // if AccB==0 then C=0 else C=1
      println("\trolb");
      println("\tandb #1");
      return;
    }
    if (is_int16_or_ptr(from)) {
      println("\taba");
      println("\tadca #$FF");
      println("\tldab #0");
      println("\trolb");
      return;
    }
    cmp_zero(from);         // if zero, Z=1 AccB=0 else Z=0 AccB!=0
    println("\tnegb");      // if AccB==0 then C=0 else C=1
    println("\tldab #0");
    println("\trolb");
    return;
  }

  int t1 = getTypeId(from);
  int t2 = getTypeId(to);

  if (cast_table[t1][t2]){
    char *op = cast_table[t1][t2];
    println("\t%s", op);
    if(op[0]!=';' && strstr(op, "jsr"))
      if (!strstr(op, "__u8to32")
      &&  !strstr(op, "__s8to32")
      &&  !strstr(op, "__u16to32")
      &&  !strstr(op, "__s16to32")) {
        IX_invalidate();
      }
  }
}

Node *skip_empty_cast(Node *node)
{
  if (node->kind != ND_CAST) return node;

  Type *from = node->lhs->ty;
  Type *to = node->ty;

  if (from->size != to->size) return node;

  if (to->kind   == TY_BOOL
  &&  from->kind != TY_BOOL) {
    return node;
  }

  if (is_integer(from) && is_integer(to)) { // same size
    return skip_empty_cast(node->lhs);
  }

  if (is_flonum(from) && is_flonum(to)) {   // allow float <=> double
    return skip_empty_cast(node->lhs);
  }

  return node;
}

static void push_struct(Type *ty) {
  if (opt('g','3')) {
    println("; %s %s %d",__func__,__FILE__,__LINE__);
    println("; stack depth = %d",depth);
  }
  int sz = ty->size;
  if (sz == 0)
    return;

  tfr_dx();
  if (ty->size<=8) {
    for (int i = ty->size-1; i >=0; i-- ){
      println("\tldab %d,x",i);
      println("\tpshb");
    }
  }else{
    ldd_i(sz);
    println("\tjsr __push_struct_x");
  }
  depth += sz;
  if (opt('g','3')) {
    println("; stack depth = %d",depth);
  }
}


void
gen_direct_pushl_sub(int val)
{
  static int a,b;

  if(val==-1){
    a = -1;
    b = -1;
    return;
  }
  if (a==val){
    println("\tpsha");
  }else if (b==val){
    println("\tpshb");
  }else if (b==-1 || a!=-1){
    ldab_i(val);
    println("\tpshb");
    b = val;
  }else{
    ldaa_i(val);
    println("\tpsha");
    a = val;
  }
}

void
gen_direct_pushl(int64_t val)
{
  int v0 = (int)(val & 0x000000FF);
  int v1 = (int)((val & 0x0000FF00)>>8);
  int v2 = (int)((val & 0x00FF0000)>>16);
  int v3 = (int)((val & 0xFF000000)>>24);
  gen_direct_pushl_sub(-1);
  gen_direct_pushl_sub(v0);
  gen_direct_pushl_sub(v1);
  gen_direct_pushl_sub(v2);
  gen_direct_pushl_sub(v3);
  depth+=4;
}

void
pushlx(int off)
{
  if (opt('O','2')) {
    if (off==0) {
      println("\tldab 3,x");
      println("\tpshb");
      println("\tldab 2,x");
      println("\tpshb");
      println("\tldab 1,x");
      println("\tpshb");
      println("\tldab 0,x");
      println("\tpshb");
      depth+=4;
      return;
    }else if (1<=off && off<=252) {
      println("\tldab %d,x",off+3);
      println("\tpshb");
      println("\tldab %d,x",off+2);
      println("\tpshb");
      println("\tldab %d,x",off+1);
      println("\tpshb");
      println("\tldab %d,x",off);
      println("\tpshb");
      depth+=4;
      return;
    }
  }

  if (off==0) {
    println("\tjsr __push32x");
  }else if (1<=off && off<=255) {
    ldab_i(off);
    println("\tjsr __push32bx");
  }else{
    ldd_i(off);
    println("\tjsr __push32dx");
  }
  IX_invalidate();
  depth+=4;
}

static void push_args2(Node *args,Type *param_ty,bool is_variadic)
{
  if (!args)
    return;
  push_args2(args->next,param_ty? param_ty->next: NULL,is_variadic);
  if (opt('g','3')) {
    println("; push_args2");
    ast_node_dump(args);
  }
  switch (args->ty->kind) {
  case TY_STRUCT:
  case TY_UNION:
    gen_expr(args);
    push_struct(args->ty);
    break;
  case TY_BOOL:
  case TY_CHAR: {
#if 0
    if (args->kind       == ND_CAST
    &&  args->lhs->kind  == ND_NUM
    &&  is_integer(args->lhs->ty)) {
      println("\tldab #<%ld",args->lhs->val);
#endif
    int64_t val;
    if (is_integer_constant(args, &val)) {
      ldab_i(val);
    }else{
      gen_expr(args);
    }
    if (args->pass_by_stack){
      if (is_variadic && !param_ty) {
        cast(args->ty, ty_int);
        push();
      }else{
        push1();
      }
    }
    break;
  } // TY_CHAR,TY_BOOL
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    if (args->pass_by_stack && args->kind==ND_NUM) {
      union { float f32; uint32_t u32; } u = { args->fval };
      println("; push float %e, 0x%08x",u.f32,u.u32);
      gen_direct_pushl(u.u32);
    }else if (args->pass_by_stack
          &&  args->ty->kind == TY_FLOAT
          &&  test_addr_ix(args)){
      int off = gen_addr_ix(args)->off;
      pushlx(off);
    }else{
      gen_expr(args);
      if (args->pass_by_stack){
        pushf();
      }
    }
    break;
  case TY_LONG: {
    if (!args->pass_by_stack){
      gen_expr(args);
      break;
    }
    int64_t val;
    if (is_long_constant(args,&val)) {
      gen_direct_pushl(val);
    }else if (test_addr_ix(skip_empty_cast(args))){
      int off = gen_addr_ix(skip_empty_cast(args))->off;
      pushlx(off);
    }else{
      gen_expr(args);
      pushl();
    }
    break;
  } // TY_LONG
  default:
    gen_expr(args);
    if (args->pass_by_stack){
      push();
    }
    break;
  }
}

static int push_args(Node *node)
{
  int reg_passable = !node->ret_buffer;
  int stack = 0;
  Type *param_ty = node->func_ty->params;
  for (Node *arg = node->args; arg; arg = arg->next) {
    bool is_va_arg = !param_ty && node->func_ty->is_variadic;
    if (param_ty)
      param_ty = param_ty->next;
    // check first parameter
    switch (arg->ty->kind) {
    case TY_VOID:
      assert(0);
    case TY_STRUCT:
    case TY_UNION:
      reg_passable = 0;
      arg->pass_by_stack = 1;
      stack += arg->ty->size;
      break;
    default: // TY_BOOL,CHAR,SHORT,INT,LONG,FLOAT,ENUM,PTR,FUNC,TY_ARRAY,TY_VLA
      if (reg_passable) {
        reg_passable = 0;
        arg->pass_by_stack = 0;
      }else if (is_va_arg) {
        arg->pass_by_stack = 1;
        stack += ((arg->ty->kind==TY_ARRAY||arg->ty->kind==TY_VLA))?
		2: (arg->ty->size==1? 2: arg->ty->size);
      }else{
        arg->pass_by_stack = 1;
        stack += ((arg->ty->kind==TY_ARRAY||arg->ty->kind==TY_VLA))?
		2: arg->ty->size;
      }
      break;
    }
  }
  push_args2(node->args,node->func_ty->params,node->func_ty->is_variadic);

  if (node->ret_buffer) { // && node->ty->size > 16)
    println("; return type is struct/union, the caller passes a pointer");
    println("\tldab @bp+1	; %d",node->ret_buffer->offset);
    println("\tldaa @bp");
    if (node->ret_buffer->offset) {
      println("\taddb #<%d",node->ret_buffer->offset);
      println("\tadca #>%d",node->ret_buffer->offset);
    }
  }

  return stack;
}

//
// return struct from local area to *first_arg
//   AccA,B: point to return struct addr
//   var: first arg area
//
static void copy_struct_mem(void) {
  Type *ty = current_fn->ty->return_ty;
//Obj *var = current_fn->params;

// TODO: memcpy
//       copy_struct2:
//         AccAB:size
//         IX:   dest
//         TOS:  src
  if (ty->size) {
    push();
    if (current_fn->stack_size<255) {
      ldx_bp();
      ldx_nX(current_fn->stack_size);
    }else{
      ldd_i(current_fn->stack_size);
      ldx_bp();
      adx();
      ldx_nX(0);
    }
    ldd_i(ty->size);
    println("\tjsr __copy_struct2 ; copy_struct_mem");
    depth -= 2; // copy_struct2 remove *TOS
    IX_invalidate();
  }
  if (current_fn->stack_size<255) {
    ldx_bp();
    println("\tldab %d+1,x",current_fn->stack_size);
    println("\tldaa %d,x",  current_fn->stack_size);
  }else{
    ldd_i(current_fn->stack_size);
    ldx_bp();
    adx();
    println("\tldab 1,x");
    println("\tldaa 0,x");
  }
}

static void builtin_alloca(void) {
  assert(current_fn->alloca_bottom);

  println("\tstab @tmp4+1	; alloca size");
  println("\tstaa @tmp4");

  if (current_fn->alloca_bottom->offset) {
    println("\tldab @bp+1	; IX =  &__alloca_bottom");
    println("\tldaa @bp");
    println("\taddb #<%d",current_fn->alloca_bottom->offset);
    println("\tadca #>%d",current_fn->alloca_bottom->offset);
    tfr_dx();	// tfr_dx uses @tmp1
  }else{
    ldx_bp();
    println("\tstx @tmp1	; save __alloca_bottom address");
  }
  println("\tsts @tmp2	; save old SP");	// sp -= alloca size
  println("\tldab @tmp2+1");
  println("\tldaa @tmp2");
  println("\tsubb @tmp4+1");	// alloca size
  println("\tsbca @tmp4");
  println("\tstab @tmp3+1");
  println("\tstaa @tmp3");
  println("\tlds @tmp3	; get new SP");
  char *loop = new_jump_label();
  char *skip = new_jump_label();

  println("\tldx 0,x");		// get old alloca bottom
  println("%s:",loop);
  println("\tdex");
  println("\tcpx @tmp2");
  println("\tbeq %s",skip);
  println("\tldab 0,x");
  println("\tpshb");
  println("\tbra %s",loop);
  println("%s:",skip);

  println("; Move alloca_bottom pointer.");
  println("\tldx @tmp1");
  IX_invalidate();
  println("\tldab 1,x	; make new __alloca_bottom__");
  println("\tldaa 0,x");
  println("\tsubb @tmp4+1	; alloca size");
  println("\tsbca @tmp4");
  println("\tstab 1,x");  // update alloca_bottom
  println("\tstaa 0,x");
  println(";");	          // return alloca(size);
}



static void gen_opeq32_addsub(Node *node, int off, int64_t val)
{
  char *opb;
  char *opa;
  bool emitted = false;

  switch (node->kind) {
  case ND_ADDEQ: opb="addb"; opa="adca"; break;
  case ND_SUBEQ: opb="subb"; opa="sbca"; break;
  default: assert(0);
  }

  for (int nth = 3; nth >= 0; nth--) {
    uint8_t imm = (val >> ((3-nth)*8)) & 0xFF;

    if (!emitted && imm == 0) {
      continue;
    }
    if (!emitted) {
      println("\tldab %d,x", off+nth);
      println("\t%s #%u", opb, imm);
      println("\tstab %d,x", off+nth);
      emitted = true;
    } else {
      println("\tldaa %d,x", off+nth);
      println("\t%s #%u", opa, imm);
      println("\tstaa %d,x", off+nth);
    }
  }
}

static void gen_opeq32_bitop(NodeKind kind, int off, int64_t val)
{
  char *opb;
  char *fmt;
  uint8_t keep;
  uint8_t whole;

  switch (kind) {
  case ND_ANDEQ: opb="andb"; keep=0xFF; whole=0x00; fmt="\tclr %d,x"; break;
  case ND_OREQ:  opb="orab"; keep=0x00; whole=0xFF; fmt="\tldab #$FF\n\tstab %d,x"; break;
  case ND_XOREQ: opb="eorb"; keep=0x00; whole=0xFF; fmt="\tcom %d,x"; break;
  default: assert(0);
  }

  for (int nth = 3; nth >= 0; nth--) {
    uint8_t imm = (val >> ((3-nth)*8)) & 0xFF;

    if (imm == keep)
      continue;
    if (imm == whole) {
      println(fmt, off+nth);
      continue;
    }
    println("\tldab %d,x", off+nth);
    println("\t%s #%u", opb, imm);
    println("\tstab %d,x", off+nth);
  }
}

void op32x_jsr(int off, char *x, char *bx, char *dx)
{
  if (off == 0) {
    println("\tjsr %s", x);
    return;
  }
  if (off <= 255) {
    ldab_i(off);
    println("\tjsr %s", bx);
  } else {
    ldd_i(off);
    println("\tjsr %s", dx);
  }
  IX_invalidate();
}

static void gen_opeq32(Node *node)
{
  int off = 0;

  if (test_addr_ix(node->lhs)) {
    gen_expr(node->rhs);
    off = gen_addr_ix(node->lhs)->off;
  } else {
    gen_addr(node->lhs);
    push();
    gen_expr(node->rhs);
    popx();
  }

  switch (node->kind) {
  case ND_ADDEQ:
    op32x_jsr(off, "__add32x_store32x", "__add32bx_store32x", "__add32dx_store32x");
    break;
  case ND_SUBEQ:
    op32x_jsr(off, "__rsub32x_store32x", "__rsub32bx_store32x", "__rsub32dx_store32x");
    break;
  case ND_ANDEQ:
    op32x_jsr(off, "__and32x_store32x", "__and32bx_store32x", "__and32dx_store32x");
    break;
  case ND_OREQ:
    op32x_jsr(off, "__or32x_store32x", "__or32bx_store32x", "__or32dx_store32x");
    break;
  case ND_XOREQ:
    op32x_jsr(off, "__xor32x_store32x", "__xor32bx_store32x", "__xor32dx_store32x");
    break;
  default: assert(0);
  }
}

static void gen_long_tos(Node *node)
{
  gen_expr(node->lhs);
  pushl();
  gen_expr(node->rhs);
  switch (node->kind) {
  case ND_ADD:    println("\tjsr __add32tos"); break;
  case ND_SUB:    println("\tjsr __sub32tos"); break;
  case ND_BITAND: println("\tjsr __and32tos"); break;
  case ND_BITOR:  println("\tjsr __or32tos"); break;
  case ND_BITXOR: println("\tjsr __xor32tos"); break;
  default: assert(0);
  }
  IX_invalidate();
  depth -= 4;
}

static void gen_funcall(Node *node)
{
  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "alloca")) {
    gen_expr(node->args);
    println("; ND_FUNCALL: call builtin_alloca()  %s %d",__FILE__,__LINE__);
    builtin_alloca();
    return;
  }
  if (opt_fbuiltin_memcpy && builtin_memcpy(node)) {
    return;
  }
  if (opt_fbuiltin_memset && builtin_memset(node)) {
    return;
  }
  if (opt_fbuiltin_strcpy && builtin_strcpy(node)) {
    return;
  }
  if (opt_fbuiltin_signbit && builtin_signbit(node)) {
    return;
  }
  if (opt_fbuiltin_isnan && builtin_isnan(node)) {
    return;
  }
  if (opt_fbuiltin_isinf && builtin_isinf(node)) {
    return;
  }
  if (opt_fbuiltin_isfinite && builtin_isfinite(node)) {
    return;
  }
  if (opt_fbuiltin_isnormal && builtin_isnormal(node)) {
    return;
  }
  if (opt_fbuiltin_fpclassify && builtin_fpclassify(node)) {
    return;
  }
  if (opt_fbuiltin_ilogbf && builtin_ilogbf(node)) {
    return;
  }
  if (opt_fbuiltin_fabsf && builtin_fabsf(node)) {
    return;
  }
  if (opt_fbuiltin_copysignf && builtin_copysignf(node)) {
    return;
  }

  if (node->lhs->kind == ND_VAR
  && !strcmp(node->lhs->var->name, "__builtin_va_start_addr")) {
    println("; __builtin_va_start_addr: current_fn->params");
    for (Obj *var = current_fn->params; var; var = var->next) {
      println("; '%s', kind:%d",var->name, var->ty->kind);
    }
    println(";__builtin_va_start_addr(var)");
    for (Node *arg = node->args; arg && arg->var; arg = arg->next) {
      println("; '%s', kind:%d",arg->var->name, arg->ty->kind);
    }
    if (!current_fn->ty->is_variadic) {
      error_tok(node->tok, "__builtin_va_start_addr: not variadic function");
    }

    Obj *last = current_fn->params;
    while (last && last->next)
      last = last->next;
    if (node->args->kind != ND_VAR
    ||  !last
    ||  node->args->var != last) {
      error_tok(node->tok, "_builtin_va_start_addr: not the last named parameter");
    }

    int passed_by_reg = 0;
    if (!strcmp(current_fn->params->name,node->args->var->name)) {
      passed_by_reg = 1;
      switch (current_fn->params->ty->kind) {
      case TY_STRUCT:
      case TY_UNION:
        passed_by_reg = 0;
      }
      if (current_fn->ty->return_ty->kind == TY_STRUCT
      ||  current_fn->ty->return_ty->kind == TY_UNION  ){
        passed_by_reg = 0;
      }
    }
    int next_offset = node->args->var->offset
	            + node->args->var->ty->size
		    + (passed_by_reg? 4: 0);	// skip @bp and return address
    println("\tldab @bp+1");
    println("\tldaa @bp");
    println("\taddb #<%d",next_offset);
    println("\tadca #>%d",next_offset);
    return;
  }

  int stack_args = 0;

  if (node->lhs->kind == ND_VAR && node->lhs->ty->kind == TY_FUNC){
    stack_args = push_args(node);
    println("\tjsr _%s",node->lhs->var->name);
  }else if (test_expr_x_off(node->lhs)) {
    stack_args = push_args(node);
    println("\tjsr %d,x",gen_expr_x_off(node->lhs));
  }else if (!node->args && !node->ret_buffer) {
    gen_expr_to_x(node->lhs);
    println("\tjsr 0,x");
  }else{
    gen_expr(node->lhs);
    push();
    stack_args = push_args(node);

    if (stack_args <= 255) {
      println("\ttsx");
      println("\tldx %d,x",stack_args);
    }else{
      // Function pointer at SP + 1 + stack_args
      println("\tsts @tmp1");
      println("\tpsha");
      println("\tldaa @tmp1");
      println("\tadda #>%d",stack_args+1);
      println("\tstaa @tmp1");
      println("\tpula");
      println("\tldx @tmp1");
      println("\tldx %d,x",(stack_args+1)&255);
    }
    println("\tjsr 0,x");
    stack_args += 2;
  }
  IX_invalidate();
  
  remove_args(stack_args);

  return;
}

static void opeq_setup_operands(Node *node)
{
  gen_addr(node->lhs);
  push();
  gen_expr(node->rhs);
  int rhs_size = node->rhs->ty->size;
  switch (rhs_size) {
  case 1: push1(); break;
  case 2: push();  break;
  case 4:
    if (is_flonum(node->rhs->ty)) {
      pushf();
    } else {
      pushl();
    }
    break;
  default: assert(0);
  }
  println("\ttsx");
  println("\tldx %d,x",rhs_size);
  IX_invalidate();
  switch (node->ty->kind) {
  case TY_BOOL:
  case TY_CHAR:
    println("\tldab 0,x");
    break;
  case TY_SHORT:
  case TY_INT:
  case TY_ENUM:
    println("\tldab 1,x");
    println("\tldaa 0,x");
    break;
  case TY_LONG:
  case TY_FLOAT:
  case TY_DOUBLE:
    load32x(0);
    break;
  case TY_PTR:
  default: assert(0);
  }
}

static void opeq_cleanup_operands(Node *node)
{
  IX_invalidate();
  switch (node->rhs->ty->size) {
  case 1:
    ins(1);
    break;
  case 2:
    ins(2);
    break;
  case 4:
    depth -= 4;
    break;
  default: assert(0);
  }
  switch (node->kind) {
  case ND_SHLEQ:
  case ND_SHREQ:
    break;
  default:
    cast(node->rhs->ty,node->ty);
  }
  IX_invalidate();
  store(node->ty);
}

static void opeq_float(Node *node)
{
  char *op;

  switch (node->kind) {
  case ND_ADDEQ: op="__addf32tos"; break;
  case ND_SUBEQ: op="__subf32tos"; break;
  case ND_MULEQ: op="__mulf32tos"; break;
  case ND_DIVEQ: op="__divf32tos"; break;
  default: assert(0);
  }

  if (node->kind==ND_ADDEQ || node->kind==ND_MULEQ) {
    gen_addr(node->lhs);
    push();
    println("\ttsx");
    println("\tldx 0,x");
    println("\tjsr __push32x");
    IX_invalidate();
    depth += 4;
    gen_expr(node->rhs);
  }else{
    opeq_setup_operands(node);
  }
  println("\tjsr %s",op);
  opeq_cleanup_operands(node);
}

static void opeq(Node *node)
{
  int64_t val;
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;

  if (is_flonum(node->ty)) {
    opeq_float(node);
    return;
  }

  if (node->ty->kind == TY_LONG && gen_long_opeq(node)) {
    return;
  }

  switch(node->kind){
  case ND_ADDEQ: {
    switch(node->ty->kind) {
    case TY_LONG:
      if (test_addr_ix(lhs)) {
        int64_t v;

        if (node->retval_unused
        &&  is_long_constant(rhs,&v)) {
          if (v == 1) {
            op32x_jsr(gen_addr_ix(lhs)->off, "__inc32x", "__inc32bx", "__inc32dx");
            return;
          }
          if (v == -1) {
            op32x_jsr(gen_addr_ix(lhs)->off, "__dec32x", "__dec32bx", "__dec32dx");
            return;
          }
          if (!opt('O','s')) {
            gen_opeq32_addsub(node, gen_addr_ix(lhs)->off, v);
            return;
          }
        }
      }
      gen_opeq32(node);
      return;

    case TY_BOOL:
      if (rhs->ty->kind == TY_LONG) {
        char *L_end = new_jump_label();
        if (test_addr_ext_ix(lhs)) {
          gen_expr(rhs);
          MemOperand *mem = gen_addr_ext_ix(lhs);
          op_mem(mem, lhs->ty, "ldab", NULL);
          println("\tbeq %s", L_end);
          println("\tjsr __inc32");
          println("%s:", L_end);
          cast(rhs->ty,ty_bool);
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        gen_addr(lhs);
        push();
        gen_expr(rhs);
        popx();
        println("\tldab 0,x");
        println("\tbeq %s", L_end);
        println("\tjsr __inc32");
        println("%s:", L_end);
        cast(rhs->ty,ty_bool);
        println("\tstab 0,x");
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        cast(rhs->ty,ty_int);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        op_mem(mem, lhs->ty, "addb", NULL);
        println("\tadca #0");
        cast(ty_int,ty_bool);
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      cast(rhs->ty,ty_int);
      popx();
      println("\taddb 0,x");
      println("\tadca #0");
      cast(ty_int,ty_bool);
      println("\tstab 0,x");
      return;

    case TY_CHAR: {
      Node *new = new_cast_if_needed(new_copy(rhs), lhs->ty);
      if (can_direct_8bit_imm_ext(new)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        op_mem(mem, lhs->ty, "ldab", NULL);
        gen_direct_8bit_imm_ext(new,"addb");
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        cast(rhs->ty,ty_uchar);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        op_mem(mem, lhs->ty, "addb", NULL);
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      cast(rhs->ty,ty_uchar);
      popx();
      println("\taddb 0,x");
      println("\tstab 0,x");
      return;
    } // TY_CHAR

    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
      if (can_direct_imm_ext(rhs)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        op_mem(mem, lhs->ty, "ldab", "ldaa");
        gen_direct_imm_ext(rhs,"addb","adca");
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        cast(rhs->ty,ty_int);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        op_mem(mem, lhs->ty, "addb", "adca");
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      cast(rhs->ty,ty_int);
      popx();
      println("\taddb 1,x");
      println("\tadca 0,x");
      println("\tstab 1,x");
      println("\tstaa 0,x");
      return;
    default:
      assert(0);
    }
    assert(0);
  } // ND_ADDEQ

  case ND_SUBEQ: {
    switch(node->ty->kind) {
    case TY_LONG:
      if (test_addr_ix(lhs)) {
        int64_t v;

        if (node->retval_unused
        && is_long_constant(rhs,&v)) {
          if (v == 1) {
            op32x_jsr(gen_addr_ix(lhs)->off, "__dec32x", "__dec32bx", "__dec32dx");
            return;
          }
          if (v == -1) {
            op32x_jsr(gen_addr_ix(lhs)->off, "__inc32x", "__inc32bx", "__inc32dx");
            return;
          }
          if (!opt('O','s')) {
            gen_opeq32_addsub(node, gen_addr_ix(lhs)->off, v);
            return;
          }
        }
      }
      gen_opeq32(node);
      return;

    case TY_BOOL:
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        switch(rhs->ty->kind) {
        case TY_BOOL:
        case TY_CHAR:
        case TY_SHORT:
        case TY_INT:
        case TY_ENUM:
          op_mem(mem, lhs->ty, "eorb", NULL);
          break;
        case TY_LONG:
          println("\tldab @long+3");
          op_mem(mem, lhs->ty, "eorb", NULL);
          println("\tstab @long+3");
          break;
        default:
          assert(0);
        }
        cast(rhs->ty,ty_bool);
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      popx();
      switch(rhs->ty->kind) {
      case TY_BOOL:
      case TY_CHAR:
      case TY_SHORT:
      case TY_INT:
      case TY_ENUM:
        println("\teorb 0,x");
        break;
      case TY_LONG:
        println("\tldab @long+3");
        println("\teorb 0,x");
        println("\tstab @long+3");
        break;
      default:
        assert(0);
      }
      cast(rhs->ty,ty_bool);
      println("\tstab 0,x");
      return;

    case TY_CHAR: {
        Node *new = new_cast_if_needed(new_copy(rhs), lhs->ty);
        if (can_direct_8bit_imm_ext(new)) {
          MemOperand *mem = gen_addr_to_ext_ix(lhs);
          if (node->retval_unused && is_integer_constant(rhs,&val)) {
            switch(val) {
            case 1:   // -= 1;
              op_store_mem(mem, lhs->ty, "dec", NULL);
              return;
            case -1:  // -= -1;
              op_store_mem(mem, lhs->ty, "inc", NULL);
              return;
            case 2:   // -= 2;
              if (opt('O','s')) {
                op_store_mem(mem, lhs->ty, "dec", NULL);
                op_store_mem(mem, lhs->ty, "dec", NULL);
                return;
              }
            }
          }
          op_mem(mem, lhs->ty, "ldab", NULL);
          gen_direct_8bit_imm_ext(new,"subb");
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        if (test_addr_ext_ix(lhs)) {
          gen_expr(rhs);
          cast(rhs->ty,ty_uchar);
          println("\tnegb");
          MemOperand *mem = gen_addr_ext_ix(lhs);
          op_mem(mem, lhs->ty, "addb", NULL);
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        gen_addr(lhs);
        push();
        gen_expr(rhs);
        cast(rhs->ty,ty_uchar);
        println("\tnegb");
        popx();
        println("\taddb 0,x");
        println("\tstab 0,x");
        return;
      } // TY_CHAR

    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
      if (can_direct_imm_ext(rhs)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        op_mem(mem, lhs->ty, "ldab", "ldaa");
        gen_direct_imm_ext(rhs,"subb","sbca");
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        cast(rhs->ty,ty_int);
        negd();
        MemOperand *mem = gen_addr_ext_ix(lhs);
        op_mem(mem, lhs->ty, "addb", "adca");
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      cast(rhs->ty,ty_int);
      negd();
      popx();
      println("\taddb 1,x");
      println("\tadca 0,x");
      println("\tstab 1,x");
      println("\tstaa 0,x");
      return;
    default:
      assert(0);
    }
    assert(0);
  } // ND_ADDEQ
  case ND_MULEQ: {
    switch(node->ty->kind) {
    case TY_LONG:
      gen_addr(lhs);
      push();
      gen_expr(node->rhs);
      println("\ttsx");
      println("\tldx 0,x");
      println("\tjsr __mul32x32x");
      IX_invalidate();
      store(node->ty);
      return;
    case TY_BOOL:
    case TY_CHAR: 
      gen_addr(lhs);
      push();
      println("\ttsx");
      println("\tldx 0,x");
      println("\tldab 0,x");
      cast(lhs->ty,ty_int);
      IX_invalidate();
      push();
      gen_expr(rhs);
      if (node->ty->kind==TY_BOOL) {
        cast(rhs->ty,ty_bool);
        cast(ty_bool,ty_int);
      } else {
        cast(rhs->ty,ty_int);
      }
      println("\tjsr __mul16x16");
      ins(2);
      IX_invalidate();
      if (node->ty->kind==TY_BOOL) {
        cast(ty_int,ty_bool);
      }
      store(node->lhs->ty);
      return;
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      gen_addr(lhs);
      push();
      println("\ttsx");
      println("\tldx 0,x");
      println("\tldab 1,x");
      println("\tldaa 0,x");
      IX_invalidate();
      push();
      gen_expr(node->rhs);
      cast(node->rhs->ty,ty_int);
      println("\tjsr __mul16x16");
      IX_invalidate();
      ins(2);
      store(node->lhs->ty);
      return;
    default:
      assert(0);
    }
    assert(0);
  }
  case ND_DIVEQ: {
    switch(node->ty->kind) {
    case TY_LONG:
      if (is_long_constant(rhs,&val)) {
        gen_addr(lhs);
        push();
        println("\ttsx");
        println("\tldx 0,x");
        IX_invalidate();
        load32x(0);
        ldx_label(long_literal_label(val));
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div32x32ux");
        }else{
          println("\tjsr __div32x32sx");
        }
        IX_invalidate();
        cast(node->rhs->ty,node->ty);
        IX_invalidate();
        store(node->ty);
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_addr(lhs);
        push();
        println("\ttsx");
        println("\tldx 0,x");
        IX_invalidate();
        load32x(0);
        int off = gen_addr_ix(rhs)->off;
        if (off == 0) {
          if (rhs->ty->is_unsigned) {
            println("\tjsr __div32x32ux");
          }else{
            println("\tjsr __div32x32sx");
          }
        }else if (off <= 255) {
          ldab_i(off);
          if (rhs->ty->is_unsigned) {
            println("\tjsr __div32x32ubx");
          }else{
            println("\tjsr __div32x32sbx");
          }
        }else{
          ldd_i(off);
          if (rhs->ty->is_unsigned) {
            println("\tjsr __div32x32udx");
          }else{
            println("\tjsr __div32x32sdx");
          }
        }
        IX_invalidate();
        cast(node->rhs->ty,node->ty);
        IX_invalidate();
        store(node->ty);
        return;
      }
      opeq_setup_operands(node);
      if (rhs->ty->is_unsigned) {
        println("\tjsr __div32x32u");
      }else{
        println("\tjsr __div32x32s");
      }
      opeq_cleanup_operands(node);
      break;
    case TY_BOOL:
    case TY_CHAR: 
      switch (rhs->ty->kind) {
      case TY_BOOL:
      case TY_CHAR:
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div8x8u");
        }else{
          println("\tjsr __div8x8s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_SHORT:
      case TY_INT:
      case TY_ENUM:
        opeq_setup_operands(node);
        cast(node->ty,ty_int);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div16x16u");
        }else{
          println("\tjsr __div16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_LONG:
        opeq_setup_operands(node);
        cast(node->ty,ty_long);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div32x32u");
        }else{
          println("\tjsr __div32x32s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_PTR:
      default:assert(0);
      }
      break;
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      if (node->lhs->ty->is_unsigned
      || (is_int16(rhs->ty) && rhs->ty->is_unsigned)) {
        if (is_integer_constant(node->rhs, &val)){
          switch(val) {
          case 8:
          case 4:
          case 2: {
            int n = exact_log2(val);

            MemOperand *mem = gen_addr_to_ext_ix(lhs);
            if (node->retval_unused) {
              gen_shr_mem(mem, ty_uint, n);
              return;
            }
            op_mem(mem, lhs->ty, "ldab", "ldaa");
            gen_shr(ty_uint,n);
            op_store_mem(mem, lhs->ty, "stab", "staa");
            return;
          }
          }
        }
      }else if (!rhs->ty->is_unsigned
            &&  is_integer_constant(node->rhs, &val)){
        switch(val){
        case 2: {
          MemOperand *mem = gen_addr_to_ext_ix(lhs);
          op_mem(mem, lhs->ty, "ldab", "ldaa");
          println("\tasra");
          println("\trola");
          println("\tadcb #0");
          println("\tadca #0");
          println("\tasra");
          println("\trorb");
          op_store_mem(mem, lhs->ty, "stab", "staa");
          return;
        }
        }
      }
      switch (rhs->ty->kind) {
      case TY_BOOL:
      case TY_CHAR:
        node->rhs = new_cast_if_needed(node->rhs,node->ty);
        rhs = node->rhs;
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div16x16u");
        }else{
          println("\tjsr __div16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_SHORT:
      case TY_INT:
      case TY_ENUM:
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div16x16u");
        }else{
          println("\tjsr __div16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_LONG:
        opeq_setup_operands(node);
        cast(node->ty,ty_long);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __div32x32u");
        }else{
          println("\tjsr __div32x32s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_PTR:
      default:assert(0);
      }
      break;
    case TY_PTR:
    default:
      assert(0);
    }
    return;
  }
  case ND_MODEQ: {
    switch(node->ty->kind) {
    case TY_LONG:
      if (is_long_constant(rhs,&val)) {
        gen_addr(lhs);
        push();
        println("\ttsx");
        println("\tldx 0,x");
        IX_invalidate();
        load32x(0);
        ldx_label(long_literal_label(val));
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem32x32ux");
        }else{
          println("\tjsr __rem32x32sx");
        }
        IX_invalidate();
        cast(node->rhs->ty,node->ty);
        IX_invalidate();
        store(node->ty);
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_addr(lhs);
        push();
        println("\ttsx");
        println("\tldx 0,x");
        IX_invalidate();
        load32x(0);
        int off = gen_addr_ix(rhs)->off;
        if (off == 0) {
          if (rhs->ty->is_unsigned) {
            println("\tjsr __rem32x32ux");
          }else{
            println("\tjsr __rem32x32sx");
          }
        }else if (off <= 255) {
          ldab_i(off);
          if (rhs->ty->is_unsigned) {
            println("\tjsr __rem32x32ubx");
          }else{
            println("\tjsr __rem32x32sbx");
          }
        }else{
          ldd_i(off);
          if (rhs->ty->is_unsigned) {
            println("\tjsr __rem32x32udx");
          }else{
            println("\tjsr __rem32x32sdx");
          }
        }
        IX_invalidate();
        cast(node->rhs->ty,node->ty);
        IX_invalidate();
        store(node->ty);
        return;
      }
      opeq_setup_operands(node);
      if (rhs->ty->is_unsigned) {
        println("\tjsr __rem32x32u");
      }else{
        println("\tjsr __rem32x32s");
      }
      opeq_cleanup_operands(node);
      break;
    case TY_BOOL:
    case TY_CHAR: 
      switch (rhs->ty->kind) {
      case TY_BOOL:
      case TY_CHAR:
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __mod8x8u");
        }else{
          println("\tjsr __mod8x8s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_SHORT:
      case TY_INT:
      case TY_ENUM:
        opeq_setup_operands(node);
        cast(node->ty,ty_int);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem16x16u");
        }else{
          println("\tjsr __rem16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_LONG:
        opeq_setup_operands(node);
        cast(node->ty,ty_long);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem32x32u");
        }else{
          println("\tjsr __rem32x32s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_PTR:
      default:assert(0);
      }
      break;
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      switch (rhs->ty->kind) {
      case TY_BOOL:
      case TY_CHAR:
        node->rhs = new_cast_if_needed(node->rhs,node->ty);
        rhs = node->rhs;
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem16x16u");
        }else{
          println("\tjsr __rem16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_SHORT:
      case TY_INT:
      case TY_ENUM:
        opeq_setup_operands(node);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem16x16u");
        }else{
          println("\tjsr __rem16x16s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_LONG:
        opeq_setup_operands(node);
        cast(node->ty,ty_long);
        if (rhs->ty->is_unsigned) {
          println("\tjsr __rem32x32u");
        }else{
          println("\tjsr __rem32x32s");
        }
        opeq_cleanup_operands(node);
        break;
      case TY_PTR:
      default:assert(0);
      }
      break;
    case TY_PTR:
    default:
      assert(0);
    }
    return;
  }
  case ND_ANDEQ:
  case ND_OREQ:
  case ND_XOREQ: {
    switch(node->ty->kind) {
    case TY_LONG: // long op= rhs
      if (test_addr_ix(lhs)) {
        int64_t v;
        if (!opt('O','s')
        &&  node->retval_unused
        &&  is_long_constant(rhs,&v)) {
          gen_opeq32_bitop(node->kind, gen_addr_ix(lhs)->off, v);
          return;
        }
      }
      gen_opeq32(node); // @long = lhs opeq rhs
      return;
    case TY_BOOL:
      switch (node->kind) {
      case ND_ANDEQ:  // bool &= rhs
        if (test_addr_ext_ix(lhs)) {
          gen_expr(node->rhs);
          cast(node->rhs->ty,ty_uchar);
          MemOperand *mem = gen_addr_ext_ix(lhs);
          op_mem(mem, lhs->ty, "andb", NULL);
//        cast(ty_uchar,ty_bool);
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        gen_addr(node->lhs);
        push();
        gen_expr(node->rhs);
        cast(node->rhs->ty,ty_uchar);
        popx();
        println("\tandb 0,x");
//      cast(ty_uchar,ty_bool);
        println("\tstab 0,x");
        return;
      case ND_OREQ: // bool |= rhs
        if (test_addr_ext_ix(lhs)) {
          gen_expr(node->rhs);
          cast(node->rhs->ty,ty_bool);
          MemOperand *mem = gen_addr_ext_ix(lhs);
          op_mem(mem, lhs->ty, "orab", NULL);
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        gen_addr(node->lhs);
        push();
        gen_expr(node->rhs);
        cast(node->rhs->ty,ty_bool);
        popx();
        println("\torab 0,x");
        println("\tstab 0,x");
        return;
      case ND_XOREQ:  // bool ^= rhs
        if (test_addr_ext_ix(lhs)) {
          gen_expr(node->rhs);
          MemOperand *mem = gen_addr_ext_ix(lhs);
          switch(node->rhs->ty->kind) {
          case TY_BOOL:
          case TY_CHAR:
          case TY_SHORT:
          case TY_INT:
          case TY_ENUM:
            op_mem(mem, lhs->ty, "eorb", NULL);
            break;
          case TY_LONG:
            println("\tldab @long+3");
            op_mem(mem, lhs->ty, "eorb", NULL);
            println("\tstab @long+3");
            break;
          default:
            assert(0);
          }
          cast(node->rhs->ty,ty_bool);
          op_store_mem(mem, lhs->ty, "stab", NULL);
          return;
        }
        gen_addr(node->lhs);
        push();
        gen_expr(node->rhs);
        popx();
        switch(node->rhs->ty->kind) {
        case TY_BOOL:
        case TY_CHAR:
        case TY_SHORT:
        case TY_INT:
        case TY_ENUM:
          println("\teorb 0,x");
          break;
        case TY_LONG:
          println("\tldab @long+3");
          println("\teorb 0,x");
          println("\tstab @long+3");
          break;
        default:
          assert(0);
        }
        cast(node->rhs->ty,ty_bool);
        println("\tstab 0,x");
        return;
      } // bool ^= rhs
    case TY_CHAR: {
      Node *new = new_cast_if_needed(new_copy(node->rhs), lhs->ty);
      if (can_direct_8bit_imm_ext(new)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        op_mem(mem, lhs->ty, "ldab", NULL);
        switch (node->kind) {
        case ND_ANDEQ:
          gen_direct_8bit_imm_ext(new,"andb");
          break;
        case ND_OREQ:
          gen_direct_8bit_imm_ext(new,"orab");
          break;
        case ND_XOREQ:
          gen_direct_8bit_imm_ext(new,"eorb");
          break;
        }
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(node->rhs);
        cast(node->rhs->ty,ty_uchar);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        switch(node->kind) {
        case ND_ANDEQ:
          op_mem(mem, lhs->ty, "andb", NULL);
          break;
        case ND_OREQ:
          op_mem(mem, lhs->ty, "orab", NULL);
          break;
        case ND_XOREQ:
          op_mem(mem, lhs->ty, "eorb", NULL);
          break;
        default:
          assert(0);
        }
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_addr(node->lhs);
      push();
      gen_expr(node->rhs);
      cast(node->rhs->ty,ty_uchar);
      println("\ttsx");
      println("\tldx 0,x");
      IX_invalidate();
      switch (node->kind) {
      case ND_ANDEQ:
        println("\tandb 0,x");
        break;
      case ND_OREQ:
        println("\torab 0,x");
        break;
      case ND_XOREQ:
        println("\teorb 0,x");
        break;
      }
      println("\tstab 0,x");
      ins(2);
      return;
    }
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      if (can_direct_imm_ext(node->rhs)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        op_mem(mem, lhs->ty, "ldab", "ldaa");
        switch (node->kind) {
        case ND_ANDEQ:
          gen_direct_imm_ext(node->rhs,"andb","anda");
          break;
        case ND_OREQ:
          gen_direct_imm_ext(node->rhs,"orab","oraa");
          break;
        case ND_XOREQ:
          gen_direct_imm_ext(node->rhs,"eorb","eora");
          break;
        }
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(node->rhs);
        cast(node->rhs->ty,ty_int);
        MemOperand *mem = gen_addr_ext_ix(lhs);
        switch(node->kind) {
        case ND_ANDEQ:
          op_mem(mem, lhs->ty, "andb", "anda");
          break;
        case ND_OREQ:
          op_mem(mem, lhs->ty, "orab", "oraa");
          break;
        case ND_XOREQ:
          op_mem(mem, lhs->ty, "eorb", "eora");
          break;
        default:
          assert(0);
        }
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      gen_addr(node->lhs);
      push();
      gen_expr(node->rhs);
      cast(node->rhs->ty,ty_int);
      println("\ttsx");
      println("\tldx 0,x");
      IX_invalidate();
      switch (node->kind) {
      case ND_ANDEQ:
        println("\tandb 1,x");
        println("\tanda 0,x");
        break;
      case ND_OREQ:
        println("\torab 1,x");
        println("\toraa 0,x");
        break;
      case ND_XOREQ:
        println("\teorb 1,x");
        println("\teora 0,x");
        break;
      }
      println("\tstab 1,x");
      println("\tstaa 0,x");
      ins(2);
      return;
    default:
      error_tok(node->tok,"invalid operand &,|,^");
      assert(0);
    }
    assert(0);
  }
  case ND_SHREQ:
  case ND_SHLEQ: {
    int64_t val;

    switch(node->lhs->ty->kind) {
    case TY_LONG:
      gen_expr(rhs);
      push1();
      gen_addr_to_x(lhs);
      load32x(0);
      pop1();
      gen_jsr_shift(node->kind, lhs->ty);
      store32x(0);
      return;
    case TY_BOOL:
      if (node->kind == ND_SHLEQ) {
        if (!is_integer_constant(rhs, &val)) {
          gen_expr(rhs);
        }
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        if (!node->retval_unused) {
          op_mem(mem, lhs->ty, "ldab", NULL);
        }
        return;
      }
      if (test_addr_ext_ix(lhs)) {
        gen_expr(rhs);
        cast(rhs->ty, ty_bool);
        println("\teorb #1");
        MemOperand *mem = gen_addr_ext_ix(lhs);
        op_mem(mem, lhs->ty, "andb", NULL);
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      cast(rhs->ty, ty_bool);
      popx();
      println("\teorb #1");
      println("\tandb 0,x");
      println("\tstab 0,x");
      return;
    case TY_CHAR: {
      if (is_integer_constant(rhs, &val)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        if (val == 0) {
          if (!node->retval_unused) {
            op_mem(mem, lhs->ty, "ldab", NULL);
          }
          return;
        }
        int cost_mem = 6 * val;         // asl ext
        int cost_reg = 4 + 2 * val + 5; // ldab / aslb / stab

        if (!node->retval_unused) {
          cost_mem += 4;                // ldab (reload)
        }
        if (cost_mem < cost_reg) {
          if (node->kind == ND_SHLEQ) {
            gen_shl_mem(mem, lhs->ty, val);
          } else {
            gen_shr_mem(mem, lhs->ty, val);
          }
          if (!node->retval_unused) {
            op_mem(mem, lhs->ty, "ldab", NULL);
          }
        } else {
          op_mem(mem, lhs->ty, "ldab", NULL);
          if (node->kind == ND_SHLEQ) {
            gen_shl(lhs->ty, val);
          } else {
            gen_shr(lhs->ty, val);
          }
          op_store_mem(mem, lhs->ty, "stab", NULL);
        }
        return;
      }
      gen_expr(rhs);
      push1();
      MemOperand *mem = gen_addr_to_ext_ix(lhs);
      op_mem(mem, lhs->ty, "ldab", NULL);
      gen_jsr_shift(node->kind, lhs->ty);
      op_store_mem(mem, lhs->ty, "stab", NULL);
      ins(1);
      return;
    } // TY_CHAR
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      if (is_integer_constant(rhs, &val)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        if (val == 0) {
          if (!node->retval_unused) {
            op_mem(mem, lhs->ty, "ldab", "ldaa");
          }
          return;
        }
        int cost_mem = 6 * val;         // asl ext
        int cost_reg = 4 + 2 * val + 5; // ldab / aslb / stab

        if (!node->retval_unused) {
          cost_mem += 4;                // ldab (reload)
        }
        if (cost_mem < cost_reg) {
          if (node->kind == ND_SHLEQ) {
            gen_shl_mem(mem, lhs->ty, val);
          } else {
            gen_shr_mem(mem, lhs->ty, val);
          }
          if (!node->retval_unused) {
            op_mem(mem, lhs->ty, "ldab", "ldaa");
          }
        } else {
          op_mem(mem, lhs->ty, "ldab", "ldaa");
          if (node->kind == ND_SHLEQ) {
            gen_shl(lhs->ty, val);
          } else {
            gen_shr(lhs->ty, val);
          }
          op_store_mem(mem, lhs->ty, "stab", "staa");
        }
        return;
      }
      gen_expr(rhs);
      push1();
      MemOperand *mem = gen_addr_to_ext_ix(lhs);
      op_mem(mem, lhs->ty, "ldab", "ldaa");
      gen_jsr_shift(node->kind, lhs->ty);
      op_store_mem(mem, lhs->ty, "stab", "staa");
      ins(1);
      return;
    default:
      assert(0);
    }
    assert(0);
    return;
  }
  default:
    assert(0);
  }
}

static int gen_memfill(Node *dst, int value, bool test)
{
  int size = dst->ty->size;
  if (!size) return 0;

  if (test_addr_ext(dst)) {
    if (test) return 9 + (value != 0);
    MemOperand *mem = gen_addr_ext(dst);
    MemOperand imm = {.kind = MEM_IMM, .base = mem->base, .off = mem->off};
    ldx_mem(&imm);
    ldab_i(value);
    int c = count();
    println("L_memzero_%d:", c);
    println("\tstab 0,x");
    println("\tinx");
    imm.off += size;
    cpx_mem(&imm);
    println("\tbne L_memzero_%d", c);
    IX_invalidate();
  } else if (size <= 6) {
    if (test) return 1 + (value != 0) + 2 * size;
    MemOperand *mem = gen_addr_to_ix(dst);
    int off = mem->off;
    if (off + size > 256) {
      ldab_i(off);
      abx();
      off = 0;
    }
    ldab_i(value);
    for (int i = 0; i < size; i++) {
      println("\tstab %lld,x", (long long)(off+i));
    }
  } else if (size / 2 > 255) {
    if (test) return 16;
    ldd_i(size);
    push();
    ldd_i(value);
    push();
    gen_addr(dst);
    println("\tjsr _memset");
    IX_invalidate();
    remove_args(4);
  } else {
    if (test) return 12 + (value != 0) + 2 * (size & 1);
    MemOperand *mem = gen_addr_to_ix(dst);
    ldaa_i(value);
    if (size >= 2) {
      ldab_i(size / 2);
      int c = count();
      println("L_memzero_%d:", c);
      println("\tstaa %lld,x", (long long)mem->off);
      println("\tstaa %lld,x", (long long)(mem->off+1));
      println("\tinx");
      println("\tinx");
      println("\tdecb");
      println("\tbne L_memzero_%d", c);
    }
    if (size % 2) {
      println("\tstaa %lld,x", (long long)mem->off);
    }
    IX_invalidate();
  }
  return 0;
}

static int gen_bulk_stores(Node *dst, Obj *literal,
                           const int *count, bool fill, int value, bool test)
{
  const unsigned char *data = literal->init_data;
  int size = dst->ty->size;
  int end = size;
  int nrel = 0;
  int reloc_end = 0;
  for (Relocation *rel = literal->rel; rel; rel = rel->next) {
    nrel++;
    reloc_end = rel->offset + 2;
  }
  if (fill) {
    while (end > reloc_end && data[end-1] == value) {
      end--;
    }
  }
  if (end > 256) return INT_MAX;

  int cost = fill ? gen_memfill(dst, value, test) : 0;
  if (!end) return cost;

  int off = 0;
  if (!test) {
    MemOperand *mem = gen_addr_to_ext_ix(dst);
    if (mem->kind == MEM_EXT) {
      gen_addr_to_x(dst);
    } else {
      assert(mem->kind == MEM_IX);
      off = mem->off;
      if (off + end > 256) {
        ldab_i(off);
        abx();
        off = 0;
      }
    }
  }

  cost += 8 * nrel + 2 * (size - 2*nrel - (fill ? count[value] : 0))
        + (fill ? 2 : 0);
  int prev = -1;
  for (int c = 0; c < 256; c++) {
    if (count[c] && (!fill || c != value)) {
      if (prev >= 0 && c == prev + 1) {
        cost++;
        if (!test) {
          println("\tinca");
        }
      } else {
        cost += c ? 2 : 1;
        if (!test) {
          ldaa_i(c);
        }
      }
      if (!test) {
        Relocation *rel = literal->rel;
        for (int i = 0; i < end;) {
          if (rel && rel->offset == i) {
            i += 2;
            rel = rel->next;
          } else {
            if (data[i] == c) {
              println("\tstaa %d,x", off+i);
            }
            i++;
          }
        }
      }
      prev = c;
    }
  }
  if (!test) {
    for (Relocation *rel = literal->rel; rel; rel = rel->next) {
      MemOperand imm = {
        .kind = MEM_IMM,
        .base = format("_%s", *rel->label),
        .off = rel->addend,
      };
      op_mem(&imm, ty_uint, "ldab", "ldaa");
      store_x(ty_uint, off + rel->offset);
    }
  }
  return cost;
}

static int gen_bulkcopy(Node *dst, Obj *literal, bool test)
{
  int size = dst->ty->size;
  if (test) return 20 + (literal->is_definition ? 0 : size);
  literal->is_definition = true;
  Node src = {
    .kind = ND_VAR, .var = literal,
    .ty = literal->ty, .tok = dst->tok,
  };
  ldd_i(size);
  push();
  gen_addr(&src);
  push();
  gen_addr(dst);
  println("\tjsr _memcpy");
  IX_invalidate();
  remove_args(4);
  return 0;
}

static void gen_bulkinit(Node *node)
{
  Obj *literal = node->bulk_data;
  const unsigned char *data = literal->init_data;
  Node *dst = node->lhs;

  if (!opt_foptimize || opt('O','0')) {
    goto copy;
  }

  int count[256] = {};
  for (int i = 0; i < dst->ty->size; i++) {
    count[data[i]]++;
  }
  for (Relocation *rel = literal->rel; rel; rel = rel->next) {
    count[data[rel->offset]]--;
    count[data[rel->offset+1]]--;
  }
  int value = 0;
  for (int c = 1; c < 256; c++) {
    if (count[c] > count[value]) {
      value = c;
    }
  }

  // Approximate size, excluding destination address generation.
  int direct = gen_bulk_stores(dst, literal, count, false, 0, true);
  int fill = gen_bulk_stores(dst, literal, count, true, value, true);
  int copy = gen_bulkcopy(dst, literal, true);
  // -O2/-O3: prioritize stores.
  int limit = opt('O','2') ? 128 : MIN(128, copy + 16);

  if (direct <= limit && (!opt('O','s') || direct <= fill)) {
    gen_bulk_stores(dst, literal, count, false, 0, false);
    return;
  }
  if (fill <= limit) {
    gen_bulk_stores(dst, literal, count, true, value, false);
    return;
  }
copy:
  gen_bulkcopy(dst, literal, false);
}

// Generate code for a given node.
// Preserves none.
void gen_expr(Node *node)
{
  Node *lhs = node->lhs;
  Node *rhs = node->rhs;
  int off;
  int64_t val;

  switch (node->kind) {
  case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV:
  case ND_EQ:  case ND_NE:  case ND_LT:  case ND_LE:
  case ND_GT:  case ND_GE:  case ND_NEG:
    if (is_flonum(node->lhs->ty)) {
      gen_expr_float(node);
      return;
    }
    break;
  }

  switch (node->kind) {
  case ND_NULL_EXPR:
    return;
  case ND_NUM: {
    switch (node->ty->kind) {
    case TY_FLOAT:
    case TY_DOUBLE:
    case TY_LDOUBLE: {
      union { float f32; uint32_t u32; } u = { node->fval };
      println("; load float %e, %08x",u.f32,u.u32);
      load32i(u.u32);
      return;
    }
    case TY_BOOL:
    case TY_CHAR:
      if(node->val==0){
        println("\tclrb");
      }else{
        ldab_i((uint16_t)node->val);
      }
      return;
    case TY_INT:
    case TY_SHORT:
    case TY_PTR:
    case TY_ENUM:
      ldd_i((uint16_t)node->val);
      return;
    case TY_LONG:
      load32i(node->val);
      return;
    case TY_VOID:
      return;
    }
    error_tok(node->tok, "gen_expr: not implemented yet token");
    return;
  }
  case ND_POST_INCDEC: {
    if (lhs->ty->kind == TY_PTR && lhs->ty->base->kind == TY_VLA) {
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      popx();

      // Save the signed byte offset to recover the old pointer.
      if (!node->retval_unused) {
        push();
      }
      println("\taddb 1,x");
      println("\tadca 0,x");
      println("\tstab 1,x");
      println("\tstaa 0,x");
      if (!node->retval_unused) {
        println("\ttsx");
        IX_invalidate();
        println("\tsubb 1,x");
        println("\tsbca 0,x");
        ins(2);
      }
      return;
    }

    assert(rhs->kind == ND_NUM);
    int val = rhs->val;

    if (is_bitfield(lhs)) {
      post_inc_dec_bitfield(node);
      return;
    }

    if (is_flonum(lhs->ty)) {
      assert(val == 1 || val == -1);
      gen_addr(lhs);
      push();
      load(lhs->ty);
      if (!node->retval_unused) {
        pushf();
      }

      ldx_label(float_literal_label(1.0));
      if (val == 1) {
        println("\tjsr __addf32x");
      } else {
        println("\tjsr __subf32x");
      }
      IX_invalidate();

      if (node->retval_unused) {
        store(lhs->ty);
        return;
      }

      // The address is below the old float value on the stack.
      println("\ttsx");
      println("\tldx 4,x");
      IX_invalidate();
      store32x(0);
      popf();
      ins(2);
      return;
    }

    if (node->lhs->ty->kind == TY_LONG) {
      assert(val==1 || val==-1);
      gen_addr_to_x(node->lhs);
      if (!node->retval_unused) {
        load32x(0);
      }
      if (val==1) {
        println("\tjsr __inc32x");
      } else {
        println("\tjsr __dec32x");
      }
      return;
    }
    if (is_int16(lhs->ty)) {
      assert(val == 1 || val == -1);
    }
    if (is_int16_or_ptr(node->lhs->ty)
    &&  node->retval_unused
    &&  can_ldx_ext(node->lhs)
    &&  (abs(val)==2 || val==-1 || (val==1 && opt('O','s')))) {
      gen_ldx_ext(node->lhs);
      inx_dex(val);
      gen_stx_ext(node->lhs);
      return;
    }
    MemOperand *mem = gen_addr_to_ext_ix(node->lhs);
    switch (node->lhs->ty->kind) {
    case TY_BOOL:
      assert(val == 1 || val == -1);
      if (node->retval_unused) {
        if (val == 1) {
          ldab_i(1);
        } else {
          op_mem(mem, lhs->ty, "ldab", NULL);
          eorb_i(1);
        }
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }

      // Keep the old value in B.
      op_mem(mem, lhs->ty, "ldab", NULL);
      if (val == 1) {
        ldaa_i(1);
      } else {
        println("\ttba");
        println("\teora #1");
      }
      op_store_mem(mem, lhs->ty, "staa", NULL);
      return;
    case TY_CHAR:
      assert(val == 1 || val == -1);
      switch(val){
        case 1:
          if (!node->retval_unused)
            op_mem(mem, node->lhs->ty, "ldab", NULL);
          op_store_mem(mem, node->lhs->ty, "inc", NULL);
          break;
        case -1:
          if (!node->retval_unused)
            op_mem(mem, node->lhs->ty, "ldab", NULL);
          op_store_mem(mem, node->lhs->ty, "dec", NULL);
          break;
        default:
          op_mem(mem, node->lhs->ty, "ldab", NULL);
          println("\taddb #%d",val);
          op_store_mem(mem, node->lhs->ty, "stab", NULL);
          if (!node->retval_unused)
            println("\tsubb #%d",val);
          break;
      }
      break;
      // TY_CHAR
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
      if (node->retval_unused && val==1) {
        incdec16_mem(mem,val);
      }else if (val>0) {
        op_mem(mem, node->lhs->ty, "ldab", "ldaa");
        println("\taddb #<%d",val);
        println("\tadca #>%d",val);
        op_store_mem(mem, node->lhs->ty, "stab", "staa");
        if (!node->retval_unused) {
          println("\tsubb #<%d",val);
          println("\tsbca #>%d",val);
        }
      }else if (node->retval_unused && val==-1) {
        incdec16_mem(mem,val);
      } else { // val<0
        val = abs(val);
        op_mem(mem, node->lhs->ty, "ldab", "ldaa");
        println("\tsubb #<%d",val);   // 2 2
        println("\tsbca #>%d",val);   // 2 2
        op_store_mem(mem, node->lhs->ty, "stab", "staa");
        if (!node->retval_unused) {
          println("\taddb #<%d",val);
          println("\tadca #>%d",val);
        }
      }
      break;
    default:
      assert(0);
    }
    return;
  } // ND_POST_INCDEC
  case ND_PRE_INCDEC: {
    if (lhs->ty->kind == TY_PTR && lhs->ty->base->kind == TY_VLA) {
      gen_addr(lhs);
      push();
      gen_expr(rhs);
      popx();
      println("\taddb 1,x");
      println("\tadca 0,x");
      println("\tstab 1,x");
      println("\tstaa 0,x");
      return;
    }

    assert(rhs->kind == ND_NUM);
    int val = rhs->val;

    if (is_bitfield(lhs)) {
      pre_inc_dec_bitfield(node);
      return;
    }

    if (is_flonum(lhs->ty)) {
      assert(val == 1 || val == -1);
      gen_addr(lhs);
      push();
      load(lhs->ty);
      ldx_label(float_literal_label(1.0));
      if (val == 1) {
        println("\tjsr __addf32x");
      } else {
        println("\tjsr __subf32x");
      }
      IX_invalidate();
      store(lhs->ty);
      return;
    }

    if (node->lhs->ty->kind == TY_LONG) {
      assert(val==1 || val==-1);
      gen_addr_to_x(node->lhs);
      if (val==1) {
        println("\tjsr __inc32x");
      } else {
        println("\tjsr __dec32x");
      }
      if (!node->retval_unused) {
        load32x(0);
      }
      return;
    }
    if (is_int16(lhs->ty)) {
      assert(val == 1 || val == -1);
    }
    if (is_int16_or_ptr(node->lhs->ty)
    &&  node->retval_unused
    &&  can_ldx_ext(node->lhs)
    &&  (abs(val)==2 || val==-1 || (val==1 && opt('O','s')))) {
      gen_ldx_ext(node->lhs);
      inx_dex(val);
      gen_stx_ext(node->lhs);
      return;
    }
    MemOperand *mem = gen_addr_to_ext_ix(node->lhs);
    switch (node->lhs->ty->kind) {
    case TY_BOOL:
      assert(val == 1 || val == -1);
      if (val == 1) {
        ldab_i(1);
      } else {
        op_mem(mem, lhs->ty, "ldab", NULL);
        eorb_i(1);
      }
      op_store_mem(mem, lhs->ty, "stab", NULL);
      return;
    case TY_CHAR:
      assert(val == 1 || val == -1);
      switch(val){
      case 1:
        op_store_mem(mem, node->lhs->ty, "inc", NULL);
        if (!node->retval_unused)
          op_mem(mem, node->lhs->ty, "ldab", NULL);
        break;
      case -1:
        op_store_mem(mem, node->lhs->ty, "dec", NULL);
        if (!node->retval_unused)
          op_mem(mem, node->lhs->ty, "ldab", NULL);
        break;
      default:
        op_mem(mem, node->lhs->ty, "ldab", NULL);
        println("\taddb #%d",val);
        op_store_mem(mem, node->lhs->ty, "stab", NULL);
        break;
      }
      break;
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
      if (node->retval_unused && val==1) {
        incdec16_mem(mem,val);
      }else if (val>0) {
        op_mem(mem, node->lhs->ty, "ldab", "ldaa");
        println("\taddb #<%d",val);
        println("\tadca #>%d",val);
        op_store_mem(mem, node->lhs->ty, "stab", "staa");
      }else if (node->retval_unused && val==-1) {
        incdec16_mem(mem,val);
      }else{ // val<0
        val = abs(val);
        op_mem(mem, node->lhs->ty, "ldab", "ldaa");
        println("\tsubb #<%d",val);
        println("\tsbca #>%d",val);
        op_store_mem(mem, node->lhs->ty, "stab", "staa");
      }
      break;
    default:
      assert(0);
    }
    return;
  } // ND_PRE_INCDEC
  case ND_NEG:
    if (is_int16(node->ty) && can_direct(node->lhs)) {
      println("\tclrb");
      println("\tclra");
      gen_direct(node->lhs,"subb","sbca");
      return;
    }
    gen_expr(node->lhs);

    switch (node->ty->kind) {
    case TY_LONG:
      println("\tjsr __neg32");
      IX_invalidate();
      return;
    case TY_CHAR:
      println("\tnegb");
      return;
    }
    negd();
    return;
  //   ND_NEG end
  case ND_VAR:
    load_var(node);
    return;
  case ND_MEMBER:
    if (is_bitfield(node)) {
      load_bitfield(node);
      return;
    }
    load_var(node);
    return;
  case ND_DEREF: {
    Node *lhs = node->lhs;
    if (opt('O','3')) {
      if (node->ty->kind == TY_CHAR
      &&  lhs->kind == ND_ADD
      &&  is_global_array(lhs->rhs)
      &&  lhs->rhs->ty->array_len<=256
      &&  !is_integer_constant(lhs->lhs,&val)) {
        char *offset = new_label("L_%d");
        gen_expr(optimize_expr(new_cast_if_needed(skip_integral_promotion(lhs->lhs),ty_uchar)));
        gen_ldx_imm(lhs->rhs);
        println("\tstab %s+1    ; XXX !",offset);
        println("%s:",offset);
        println("\tldab 0,x");
        return;
      }
      if (node->ty->kind == TY_CHAR
      &&  lhs->kind == ND_ADD
      &&  is_global_array(lhs->lhs)
      &&  lhs->lhs->ty->array_len<=256
      &&  !is_integer_constant(lhs->rhs,&val)) {
        char *offset = new_label("L_%d");
        gen_expr(optimize_expr(new_cast_if_needed(skip_integral_promotion(lhs->rhs),ty_uchar)));
        gen_ldx_imm(lhs->lhs);
        println("\tstab %s+1    ; XXX !",offset);
        println("%s:",offset);
        println("\tldab 0,x");
        return;
      }
    }
    // (ND_DEREF ty_uchar (ND_POST_INCDEC (ND_VAR TY_PTR(10) src +8 ) 1)))
    if (node->lhs->kind == ND_POST_INCDEC
    &&  (is_int8(node->ty) || is_int16_or_ptr(node->ty))
    &&  node->lhs->lhs->ty->kind == TY_PTR
    &&  is_integer_constant(node->lhs->rhs,&val)) {
      if (is_global_var(node->lhs->lhs) && abs(val)<=2) {
        gen_ldx_ext(node->lhs->lhs);
        if (is_int8(node->ty)) {
          println("\tldab 0,x");
        }else if (is_int16_or_ptr(node->ty)) {
          println("\tldab 1,x");
          println("\tldaa 0,x");
        }else{
          assert(0);  // what?
        }
        switch(val){
        case -2: println("\tdex");
        case -1: println("\tdex");
                 break;
        case  2: println("\tinx");
        case  1: println("\tinx");
                 break;
        default: assert(0);
        }
        gen_stx_ext(node->lhs->lhs);
        return;
      }
    }
    // (ND_DEREF ty_int (ND_POST_INCDEC TY_PTR(10):u (ND_VAR TY_PTR(10):u p +0 ) -2))
    if ((lhs->kind == ND_POST_INCDEC || lhs->kind == ND_PRE_INCDEC)
    &&  (is_int8(node->ty) || is_int16_or_ptr(node->ty))
    &&  lhs->lhs->ty->kind == TY_PTR
    && !is_global_var(lhs->lhs)
    &&  test_addr_ix(lhs->lhs)
    &&  is_integer_constant(lhs->rhs,&val)
    &&  abs(val)<=2) {
      MemOperand *mem = gen_addr_ix(lhs->lhs);
      if (abs(val)==1) {
        incdec16_mem(mem,val);
      } else if (val>0) {
        op_mem(mem,lhs->lhs->ty,"ldab","ldaa");
        println("\taddb #<%ld",val);
        println("\tadca #>%ld",val);
        op_store_mem(mem,lhs->lhs->ty,"stab","staa");
      } else {
        op_mem(mem,lhs->lhs->ty,"ldab","ldaa");
        println("\tsubb #<%ld",-val);
        println("\tsbca #>%ld",-val);
        op_store_mem(mem,lhs->lhs->ty,"stab","staa");
      }
      mem = ldx_nX_mem(mem);
      if (lhs->kind == ND_PRE_INCDEC) {         // *++p, *--p
        load_x(node->ty,0);
      } else if (val<0) {                       // *p--
        load_x(node->ty,-val);
      } else {                                  // *p++
        inx_dex(-val);
        load_x(node->ty,0);
      }
      return;
    }
    // (ND_DEREF ty_char (= TY_PTR(10):u (ND_VAR TY_PTR(10):u p +0 ) (ND_CAST TY_PTR(10):u (ND_VAR TY_PTR(10):u q +6 ))))
    if (lhs->kind == ND_ASSIGN
    &&  (is_int8(node->ty) || is_int16_or_ptr(node->ty))
    &&  test_expr_x(lhs->lhs)) {
      if (is_global_var(lhs->lhs)
      &&  test_expr_x(lhs->rhs)) {
        gen_expr_x(lhs->rhs);
        gen_stx_ext(lhs->lhs);
      } else {
        gen_expr(lhs);
        gen_expr_x(lhs->lhs);
      }
      load_x(node->ty,0);
      return;
    }
    load_var(node);
    return;
  } // ND_DEREF:
  case ND_ADDR:
    gen_addr(node->lhs);
    return;
  case ND_ASSIGN: {
    int64_t val;

    Node *lhs = node->lhs;
    Node *rhs = node->rhs;

    if (node->lhs->ty->kind == TY_STRUCT || node->lhs->ty->kind == TY_UNION) {
      if (test_addr_ix(node->lhs)) {
        gen_addr(node->rhs);
        if (!node->retval_unused) {
          push();
        }
        int off = gen_addr_ix(node->lhs)->off;
        store_x(node->ty, off);
        if (!node->retval_unused) {
          pop();
        }
        return;
      }
      if (node->retval_unused) {
        gen_addr(node->lhs);
        push();
        gen_expr(node->rhs);
        store(node->ty);
        return;
      }
      gen_expr(node->rhs);
      push();
      gen_addr(node->lhs);
      push();
      println("\ttsx");
      println("\tldab 3,x");
      println("\tldaa 2,x");
      store(node->ty);
      pop();
      return;

    }
    // bit-field
    if (is_bitfield(node->lhs)) {
      assign_to_bitfield(node);
      return;
    } // ND_MEMBER, bit-field

    if (node->ty->kind == TY_LONG && gen_long_assign(node)) {
      return;
    }

    if (node->ty->kind == TY_LONG
    ||  node->ty->kind == TY_FLOAT
    ||  node->ty->kind == TY_DOUBLE
    ||  node->ty->kind == TY_LDOUBLE) {
      if (test_addr_ext(node->lhs)) {
        MemOperand *mem = gen_addr_ext(node->lhs);
        if (is_flonum(node->ty)
        &&  node->retval_unused
        &&  test_addr_ext(skip_empty_cast(node->rhs))) {
          MemOperand *src = gen_addr_ext(skip_empty_cast(node->rhs));
          println("\tldx %s", make_byte_operand(src, 2));
          println("\tstx %s", make_byte_operand(mem, 2));
          println("\tldx %s", make_byte_operand(src, 0));
          println("\tstx %s", make_byte_operand(mem, 0));
          IX_invalidate();
          return;
        }
        gen_expr(node->rhs);
        println("\tldx @long+2");
        println("\tstx %s", make_byte_operand(mem, 2));
        println("\tldx @long");
        println("\tstx %s", make_byte_operand(mem, 0));
        IX_invalidate();
        return;
      }
      if (test_addr_ix(node->lhs)) {
        gen_expr(node->rhs);
        off = gen_addr_ix(node->lhs)->off;
        store32x(off);
        return;
      }
      gen_addr(node->lhs);
      push();
      gen_expr(node->rhs);
      store(node->ty);
      return;
    }

    if (node->retval_unused
    &&  is_int16_or_ptr(lhs->ty)
    &&  is_int16_or_ptr(rhs->ty)
    &&  test_expr_x(rhs)
    &&  can_stx_ext(lhs)) {
      gen_expr_x(rhs);
      gen_stx_ext(lhs);
      return;
    }
    if (lhs->kind == ND_DEREF
    &&  lhs->lhs->kind == ND_POST_INCDEC
    &&  (is_int8(lhs->ty) || is_int16_or_ptr(lhs->ty))
    &&  lhs->lhs->lhs->ty->kind == TY_PTR
    &&  is_global_var(lhs->lhs->lhs)
    &&  is_integer_constant(lhs->lhs->rhs, NULL)
    &&  abs(lhs->lhs->rhs->val)<=2) {
      Node *ptr = lhs->lhs->lhs;
      if (node->retval_unused
      &&  is_integer_constant(rhs,&val)
      &&  val==0) {
        gen_ldx_ext(ptr);
        clr_x(node->ty,0);
      } else {
        gen_expr(rhs);
        gen_ldx_ext(ptr);
        store_x(node->ty,0);
      }
      inx_dex(lhs->lhs->rhs->val);
      gen_stx_ext(ptr);
      return;
    }
    if (is_int8(lhs->ty)) {
      if (is_integer_constant(rhs, &val)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        if (node->retval_unused && val == 0) {
          op_store_mem(mem, lhs->ty, "clr", NULL);
        } else {
          ldab_i(fit_to_type(val, lhs->ty));
          op_store_mem(mem, lhs->ty, "stab", NULL);
        }
        return;
      }
      if (can_direct_8bit_ext_ix(lhs)) {
        gen_expr(rhs);
        gen_direct_8bit_ext_ix(lhs, "stab");
        return;
      }
      if (can_direct_8bit_imm_ext(node->rhs)) {
        MemOperand *mem = gen_addr_to_ix(node->lhs);
        gen_direct_8bit_imm_ext(node->rhs,"ldab");
        op_store_mem(mem, lhs->ty, "stab", NULL);
        return;
      }
      gen_expr(node->rhs);
      push1();
      MemOperand *mem = gen_addr_to_ix(node->lhs);
      pop1();
      op_store_mem(mem, lhs->ty, "stab", NULL);
      return;
    }

    if (is_int16_or_ptr(lhs->ty) || lhs->ty->kind == TY_VLA) {
      if (is_integer_constant(rhs, &val)) {
        MemOperand *mem = gen_addr_to_ext_ix(lhs);
        if (node->retval_unused && val == 0) {
          op_store_mem(mem, lhs->ty, "clr", "clr");
        } else {
          ldd_i(fit_to_type(val, lhs->ty));
          op_store_mem(mem, lhs->ty, "stab", "staa");
        }
        return;
      }
      if (can_direct_ext_ix(lhs)) {
        gen_expr(rhs);
        gen_direct_ext_ix(lhs, "stab", "staa");
        return;
      }
      if (test_expr_d(rhs)) {
        MemOperand *mem = gen_addr_to_ix(lhs);
        gen_expr_d(rhs);
        op_store_mem(mem, lhs->ty, "stab", "staa");
        return;
      }
      gen_expr(node->rhs);
      push();
      MemOperand *mem = gen_addr_to_ix(node->lhs);
      pop();
      op_store_mem(mem, lhs->ty, "stab", "staa");
      return;
    }

    assert(0);
  } // ND_ASSIGN
  case ND_ADDEQ:
  case ND_SUBEQ:
  case ND_MULEQ:
  case ND_DIVEQ:
  case ND_MODEQ:
  case ND_ANDEQ:
  case ND_OREQ:
  case ND_XOREQ:
  case ND_SHLEQ:
  case ND_SHREQ:
    opeq(node);
    return;
  case ND_STMT_EXPR:
    for (Node *n = node->body; n; n = n->next) {
      if (!n->next && n->kind == ND_EXPR_STMT) {
        n->lhs = optimize_expr(n->lhs);
        n->lhs->retval_unused = node->retval_unused;
        gen_expr(n->lhs);
      } else {
        gen_stmt(n);
      }
    }
    return;
  case ND_COMMA:
    gen_expr(node->lhs);
    node->rhs->retval_unused = node->retval_unused;
    gen_expr(node->rhs);
    return;

  case ND_COMPLIT:
    gen_stmt(node->lhs);
    node->rhs->retval_unused = node->retval_unused;
    gen_expr(node->rhs);
    return;
  case ND_CAST:
    if (is_long_constant(node,&val)) {
      load32i(val);
      return;
    }
    if (is_int8(node->ty) && can_direct_8bit(node)) {
      if (gen_direct_8bit(node,"ldab")) {
        return;
      }
      assert(0);
    }
    if (is_int16_or_ptr(node->ty)
    &&  can_direct(node)) {
      if (gen_direct(node,"ldab","ldaa")) {
        return;
      }
      assert(0);
    }
    gen_expr(node->lhs);
    if (node->ty->kind == TY_BOOL
    &&  is_boolean_result(node->lhs)) {
      return;
    }
    cast(node->lhs->ty, node->ty);
    return;
  case ND_MEMZERO:
    gen_memfill(node->lhs, 0, false);
    return;
  case ND_COND: {
    int c = count();
    char *L_else = new_label_count("L_else_%d",c);
    char *L_end  = new_label_count("L_end_%d",c);

    if (!gen_jump_if_false(node->cond,L_else)){
      assert(0);
    }
    gen_expr(node->then);
    println("\tjmp %s",L_end);
    println("%s:", L_else);
    IX_invalidate();
    gen_expr(node->els);
    println("%s:", L_end);
    IX_invalidate();
    return;
  }
  case ND_NOT: {
    if (is_int8(node->lhs->ty)) {
      gen_expr(node->lhs);
      if (!is_int8(node->ty)) {
        println("\tclra");
        println("\tnegb");
        println("\ttab");
      } else {
        println("\tnegb");
        println("\tldab #0");
      }
      println("\tsbcb #$FF");
      return;
    }
    if (is_int16_or_ptr(node->lhs->ty)) {
      gen_expr(node->lhs);
      println("\taba");
      println("\tadca #$FF");
      println("\tldaa #0");
      println("\ttab");
      println("\tsbcb #$FF");
      return;
    }
    int c = count();
    char *L_not = new_label_count("L_not_%d",c);
    char *L_end = new_label_count("L_end_%d",c);

    if (!gen_jump_if_false(node->lhs,L_not)){
      assert(0);
    }
    ldab_i(0);
    println("\tbra %s",L_end);
    println("%s:", L_not);
    ldab_i(1);
    println("%s:", L_end);
    if (!is_int8(node->ty)) {
      println("\tclra");
    }
    IX_invalidate();
    return;
  }
  case ND_BITNOT:
    assert(is_integer(node->ty));
    gen_expr(node->lhs);
    switch(node->ty->size){
    case 1:
      println("\tcomb");
      return;
    case 2:
      println("\tcomb");
      println("\tcoma");
      return;
    case 4:
      println("\tcom long+3");
      println("\tcom long+2");
      println("\tcom long+1");
      println("\tcom long");
      return;
    }
    assert(0);
  case ND_LOGAND: {
    int c = count();
    char *L_false = new_label_count("L_and_%d",c);
    char *L_end   = new_label_count("L_end_%d",c);

    if (!gen_jump_if_false(node->lhs,L_false)){
      assert(0);
    }
    if (!gen_jump_if_false(node->rhs,L_false)){
      assert(0);
    }
    ldab_i(1);
    println("\tbra %s",L_end);
    println("%s:",L_false);
    ldab_i(0);
    println("%s:", L_end);
    if (!is_int8(node->ty)) {
      println("\tclra");
    }
    IX_invalidate();
    return;
  }
  case ND_LOGOR: {
    int c = count();
    char *L_true = new_label_count("L_or_%d",c);
    char *L_end  = new_label_count("L_end_%d",c);

    if (!gen_jump_if_true(node->lhs,L_true)) {
      assert(0);
    }
    if (!gen_jump_if_true(node->rhs,L_true)) {
      assert(0);
    }
    ldab_i(0);
    println("\tbra %s",L_end);
    println("%s:",L_true);
    ldab_i(1);
    println("%s:", L_end);
    if (!is_int8(node->ty)) {
      println("\tclra");
    }
    IX_invalidate();
    return;
  }
  case ND_FUNCALL:
    gen_funcall(node);
    return;
  case ND_LABEL_VAL:
    println("\tldab #<%s",node->unique_label);
    println("\tldaa #>%s",node->unique_label);
    return;
  case ND_CAS:
  case ND_EXCH:
    assert(0);
  case ND_BULKINIT:
    gen_bulkinit(node);
    return;
  }
  // Above is a unary operator
  //
  // Below is a binary operator
  switch (node->lhs->ty->kind) {
  case TY_LONG: {
    switch (node->kind) {
    case ND_ADD:
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        gen_direct_long_addsub_imm(node,val);
        return;
      }
      if (gen_long_expr(node)) {
        return;
      }
      gen_long_tos(node);
      return;
    case ND_SUB:
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        gen_direct_long_addsub_imm(node,val);
        return;
      }
      if (gen_long_expr(node)) {
        return;
      }
      if (is_long_constant(lhs,&val)) {
        gen_expr(rhs);
        if (!opt('O','s') && gen_long_rsub(lhs)) {
          return;
        }
        ldx_label(long_literal_label(val));
        println("\tjsr __rsub32x");
        // IX_invalidate();
        return;
      }
      if (test_addr_ix(lhs)) {
        gen_expr(rhs);
        if (opt('O','2') && gen_long_rsub(lhs)) {
          return;
        }
        op32x_jsr(gen_addr_ix(lhs)->off, "__rsub32x", "__rsub32bx", "__rsub32dx");
        return;
      }
      gen_long_tos(node);
      return;
    case ND_MUL:
      if (node->lhs->kind     == ND_CAST
      &&  node->lhs->ty->kind == TY_LONG
      &&  is_int16(node->lhs->lhs->ty)
      &&  node->rhs->kind     == ND_CAST
      &&  node->rhs->ty->kind == TY_LONG
      &&  is_int16(node->rhs->lhs->ty)
      &&  node->lhs->lhs->ty->is_unsigned == node->rhs->lhs->ty->is_unsigned){
        gen_expr(lhs->lhs);
        push();
        gen_expr(rhs->lhs);
        if (node->lhs->lhs->ty->is_unsigned) {
          println("\tjsr __mul16x16u_32");
        }else{
          println("\tjsr __mul16x16s_32");
        }
        ins(2);
        IX_invalidate();
        return;
      }
      if (node->lhs->kind     == ND_CAST
      &&  node->lhs->ty->kind == TY_LONG
      &&  is_int16(node->lhs->lhs->ty)
      &&  is_long_constant(node->rhs,&val)) {
        if (node->lhs->lhs->ty->is_unsigned) {
          if (val >= 0 && val <= 65535) {
            gen_expr(lhs->lhs);
            push();
            ldd_i((int)(val & 0xffff));
            println("\tjsr __mul16x16u_32");
            ins(2);
            IX_invalidate();
            return;
          }
        }else{
          if (val >= -32768 && val <= 32767) {
            gen_expr(lhs->lhs);
            push();
            ldd_i((int)(val & 0xffff));
            println("\tjsr __mul16x16s_32");
            ins(2);
            IX_invalidate();
            return;
          }
        }
      }
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        ldx_label(long_literal_label(val));
        println("\tjsr __mul32x32x");
        IX_invalidate();
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_expr(lhs);
        int off = gen_addr_ix(rhs)->off;
        if (off == 0) {
          println("\tjsr __mul32x32x");
        }else if (off <= 255) {
          ldab_i(off);
          println("\tjsr __mul32x32bx");
        }else{
          ldd_i(off);
          println("\tjsr __mul32x32dx");
        }
        IX_invalidate();
        return;
      }
      if (node->lhs->kind == ND_NUM) {
        gen_direct_pushl(node->lhs->val);
      }else if (test_addr_ix(node->lhs)){
        int off = gen_addr_ix(node->lhs)->off;
        pushlx(off);
      }else{
        gen_expr(node->lhs);
        pushl();
      }
      gen_expr(node->rhs);
      println("\ttsx");
      println("\tjsr __mul32x32x");
      IX_invalidate();
      remove_args(4);
      return;
    case ND_DIV:
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        ldx_label(long_literal_label(val));
        if (node->ty->is_unsigned) {
          println("\tjsr __div32x32ux");
        }else{
          println("\tjsr __div32x32sx");
        }
        IX_invalidate();
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_expr(lhs);
        int off = gen_addr_ix(rhs)->off;
        if (off == 0) {
          if (node->ty->is_unsigned) {
            println("\tjsr __div32x32ux");
          }else{
            println("\tjsr __div32x32sx");
          }
        }else if (off <= 255) {
          ldab_i(off);
          if (node->ty->is_unsigned) {
            println("\tjsr __div32x32ubx");
          }else{
            println("\tjsr __div32x32sbx");
          }
        }else{
          ldd_i(off);
          if (node->ty->is_unsigned) {
            println("\tjsr __div32x32udx");
          }else{
            println("\tjsr __div32x32sdx");
          }
        }
        IX_invalidate();
        return;
      }
      gen_expr(node->rhs);
      pushl();
      gen_expr(node->lhs);
      if (node->ty->is_unsigned) {
        println("\tjsr __div32x32u");
      }else{
        println("\tjsr __div32x32s");
      }
      depth -= 4;
      IX_invalidate();
      return;
    case ND_MOD:
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        ldx_label(long_literal_label(val));
        if (node->ty->is_unsigned) {
          println("\tjsr __rem32x32ux");
        }else{
          println("\tjsr __rem32x32sx");
        }
        IX_invalidate();
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_expr(lhs);
        int off = gen_addr_ix(rhs)->off;
        if (off == 0) {
          if (node->ty->is_unsigned) {
            println("\tjsr __rem32x32ux");
          }else{
            println("\tjsr __rem32x32sx");
          }
        }else if (off <= 255) {
          ldab_i(off);
          if (node->ty->is_unsigned) {
            println("\tjsr __rem32x32ubx");
          }else{
            println("\tjsr __rem32x32sbx");
          }
        }else{
          ldd_i(off);
          if (node->ty->is_unsigned) {
            println("\tjsr __rem32x32udx");
          }else{
            println("\tjsr __rem32x32sdx");
          }
        }
        IX_invalidate();
        return;
      }
      gen_expr(node->rhs);
      pushl();
      gen_expr(node->lhs);
      if (node->ty->is_unsigned) {
        println("\tjsr __rem32x32u");
      }else{
        println("\tjsr __rem32x32s");
      }
      depth -= 4;
      IX_invalidate();
      return;
    case ND_BITAND:
    case ND_BITOR:
    case ND_BITXOR: {
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        gen_direct_long_bitop_imm(node,val);
        return;
      }
      if (gen_long_expr(node)) {
        return;
      }
      gen_long_tos(node);
      return;
    } // ND_BITAND, ND_BITOR, ND_BITXOR

    case ND_EQ:
    case ND_NE:
    case ND_LT:
    case ND_LE:
    case ND_GT:
    case ND_GE: { // long relop long
      char *op;
      char  sc[2] = "";

      switch (node->kind) {
      case ND_EQ: op="eq"; break;
      case ND_NE: op="ne"; break;
      case ND_LT: op="lt"; break;
      case ND_LE: op="le"; break;
      case ND_GT: op="gt"; break;
      default:    op="ge"; break;
      }
      if (node->kind != ND_EQ && node->kind != ND_NE) {
        sc[0] = (lhs->ty->is_unsigned)? 'u': 's';
      }
      if (is_long_constant(rhs,&val)) {
        gen_expr(lhs);
        ldx_label(long_literal_label(val));
        println("\tjsr __%s32%sx",op,sc);
        if (node->kind == ND_EQ || node->kind == ND_NE) {
          IX_invalidate();      // __eq32x and __ne32x load through IX
        }
        return;
      }
      if (test_addr_ix(rhs)) {
        gen_expr(lhs);
        int off = gen_addr_ix(rhs)->off;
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
        return;
      }
      gen_expr(rhs);
      pushl();
      gen_expr(lhs);
      println("\ttsx");
      println("\tjsr __%s32%sx",op,sc);
      IX_invalidate();
      ins(4);
      return;
    } // long relop long

    case ND_SHL:
    case ND_SHR:
      if (is_integer_constant(node->rhs,&val)) {
        val &= 0x00ff;
        gen_expr(node->lhs);
        if (val==0)
          return;
        if (node->kind == ND_SHL && gen_direct_shl_long(node,val))
          return;
        if (node->kind == ND_SHR && gen_direct_shr_long(node,val))
          return;
        ldab_i(val);
      }else{
        gen_expr(node->rhs);
        push1();
        gen_expr(node->lhs);
        pop1();
      }
      gen_jsr_shift(node->kind, node->lhs->ty);
      return;
    default:
      error_tok(node->tok, "TY_LONG: invalid expression");
    }
  } // TY_LONG:
  }

  switch (node->kind) {
  case ND_ADD: {
    if ((node->ty->kind == TY_PTR || node->ty->kind == TY_ARRAY)
    &&  (is_int16(node->lhs->ty) || is_int16(node->rhs->ty))) {
      int64_t off = 0;
      Node *index = NULL;
      Node *base = find_addr_expr_base(node, &off, &index);
      int addr_off = gen_base_off(base, index, off);
      if (addr_off) {
        println("\taddb #<%d",addr_off);
        println("\tadca #>%d",addr_off);
      }
      return;
    }
    if (is_int8(node->ty)) {
      if (gen_direct_lr_8bit(node,"addb"))
        return;
      gen_expr(node->lhs);
      push1();
      gen_expr(node->rhs);
      popa();
      println("\taba");
      println("\ttab");
      return;
    }
    if (gen_direct_lr(node,"addb","adca")) {
      return;
    }
    if (node->lhs->kind == ND_CAST
    &&  is_int16(node->lhs->ty)
    &&  is_int8(node->lhs->lhs->ty)
    &&  node->lhs->lhs->ty->is_unsigned
    &&  node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  is_int8(node->rhs->lhs->ty)
    &&  node->rhs->lhs->ty->is_unsigned ) {
      gen_expr(node->lhs->lhs);
      push1();
      gen_expr(node->rhs->lhs);
      popa();
      println("\taba");
      println("\ttab");
      println("\tldaa #0");
      println("\trola");
      return;
    }
    if (node->lhs->kind == ND_CAST
    &&  is_int16(node->lhs->ty)
    &&  is_int8(node->lhs->lhs->ty)
    &&  !node->lhs->lhs->ty->is_unsigned
    &&  node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  is_int8(node->rhs->lhs->ty)
    &&  !node->rhs->lhs->ty->is_unsigned ) {
      if (can_direct_8bit_ext_ix(node->rhs->lhs)) {
        gen_expr(node->lhs->lhs);
        println("\tclra");
        gen_direct_8bit_ext_ix(node->rhs->lhs,"addb");
        char *label = new_jump_label();
        println("\tbge %s",label);
        println("\tdeca");
        println("%s:",label);
        return;
      }
      if (can_direct_8bit_ext_ix(node->lhs->lhs)) {
        gen_expr(node->rhs->lhs);
        println("\tclra");
        gen_direct_8bit_ext_ix(node->lhs->lhs,"addb");
        char *label = new_jump_label();
        println("\tbge %s",label);
        println("\tdeca");
        println("%s:",label);
        return;
      }
      char *label = new_jump_label();
      gen_expr(node->lhs->lhs);
      push1();
      gen_expr(node->rhs->lhs);
      println("\tclra");
      println("\ttsx");
      println("\taddb 0,x");
      println("\tbge %s",label);
      println("\tdeca");
      println("%s:",label);
      IX_invalidate();
      ins(1);
      return;
    }
    if (node->rhs->kind     == ND_CAST
    &&  is_int16(node->rhs->ty)
//  &&  !node->rhs->ty->is_unsigned
    &&  is_int8(node->rhs->lhs->ty)
    &&  !node->rhs->lhs->ty->is_unsigned
    &&  test_addr_ix(node->rhs->lhs)) {
      gen_expr(node->lhs);
      MemOperand *mem = gen_addr_ix(node->rhs->lhs);
      char *label = new_jump_label();
      println("\ttst %s", make_byte_operand(mem, 0));
      println("\tbpl %s",label);
      println("\tdeca");
      println("%s:",label);
      println("\taddb %s", make_byte_operand(mem, 0));
      println("\tadca #0");
      return;
    }
    if (node->lhs->kind == ND_MUL
    &&  is_int16(node->lhs->ty)
    &&  is_integer_constant(node->lhs->rhs, &val)
    &&  val==2
    &&  is_int16(node->lhs->lhs->ty)
    &&  test_addr_ix(node->lhs->lhs)) {
      gen_expr(node->rhs);
      MemOperand *mem = gen_addr_ix(node->lhs->lhs);
      op_mem(mem, node->lhs->lhs->ty, "addb", "adca");
      op_mem(mem, node->lhs->lhs->ty, "addb", "adca");
      return;
    }
    if (node->lhs->kind == ND_MUL
    &&  is_int16(node->lhs->ty)
    &&  node->lhs->lhs->kind == ND_CAST
    &&  is_int16(node->lhs->lhs->ty)
    &&  is_integer_constant(node->lhs->rhs, &val)
    &&  val==2
    &&  is_int8(node->lhs->lhs->lhs->ty)
    &&  node->lhs->lhs->lhs->ty->is_unsigned
    &&  test_addr_ix(node->lhs->lhs->lhs)) {
      gen_expr(node->rhs);
      MemOperand *mem = gen_addr_ix(node->lhs->lhs->lhs);
      println("\taddb %s", make_byte_operand(mem, 0));
      println("\tadca #0");
      println("\taddb %s", make_byte_operand(mem, 0));
      println("\tadca #0");
      return;
    }
    gen_expr(node->lhs);
    push();
    gen_expr(node->rhs);
    println("\ttsx");
    println("\taddb 1,x");
    println("\tadca 0,x");
    ins(2);
    IX_invalidate();
    return;
  } // ND_ADD
  case ND_SUB:
    if ((node->ty->kind == TY_PTR || node->ty->kind == TY_ARRAY)
    &&  is_int16(node->rhs->ty)
    &&  is_integer_constant(node->rhs,NULL)) {
      int64_t off = 0;
      Node *index = NULL;
      Node *base = find_addr_expr_base(node, &off, &index);
      int addr_off = gen_base_off(base, index, off);
      if (addr_off) {
        println("\taddb #<%d",addr_off);
        println("\tadca #>%d",addr_off);
      }
      return;
    }
    if (is_int8(node->ty)) {
      if (can_direct_8bit(node->rhs)){
        gen_expr(node->lhs);
        if(gen_direct_8bit(node->rhs,"subb"))
          return;
        assert(0);
      }
      if (can_direct_8bit(node->lhs)){
        gen_expr(node->rhs);
        println("\tnegb");
        if(gen_direct_8bit(node->lhs,"addb"))
          return;
        assert(0);
      }
      gen_expr(node->lhs);
      push1();
      gen_expr(node->rhs);
      popa();
      println("\tsba");
      println("\ttab");
      return;
    } // is_int8

    if (find_local_addr(node->rhs, &off)) {
      gen_expr(node->lhs);
      sub_bp_off(off);
      return;
    }
    if (can_direct(node->rhs)){
      gen_expr(node->lhs);
      if(gen_direct(node->rhs,"subb","sbca"))
        return;
      assert(0);
    }
    if (node->rhs->kind == ND_VAR
    &&  node->rhs->var->ty->kind == TY_VLA
    &&  node->rhs->var->offset <= 254){
      gen_expr(node->lhs);
      ldx_bp();
      println("\tsubb %d+1,x",node->rhs->var->offset);
      println("\tsbca %d,x",node->rhs->var->offset);
      return;
    }
    if (node->lhs->kind == ND_VAR
    &&  node->lhs->var->ty->kind == TY_VLA
    &&  node->lhs->var->offset <= 254){
      if (node->rhs->kind == ND_CAST
      &&  is_int16(node->rhs->ty)
      &&  node->rhs->lhs->ty->kind == TY_CHAR
      && !node->rhs->lhs->ty->is_unsigned) {
        gen_expr(node->rhs);
        negd();
        ldx_bp();
        println("\taddb %d+1,x",node->lhs->var->offset);
        println("\tadca %d,x",node->lhs->var->offset);
        return;
      }
      gen_expr(node->rhs);
      println("\tcomb");
      println("\tcoma");
      ldx_bp();
      println("\tadcb %d+1,x",node->lhs->var->offset);
      println("\tadca %d,x",node->lhs->var->offset);
      return;
    }

    if (find_local_addr(node->lhs, &off)) {
      gen_expr(node->rhs);
      negd();
      add_bp_off(off);
      return;
    }
    if (node->lhs->kind == ND_NUM
    &&  node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  node->rhs->lhs->ty->kind == TY_CHAR
    && !node->rhs->lhs->ty->is_unsigned) {
      gen_expr(node->rhs->lhs);
      println("\tclra");
      println("\teorb #$7f");
      println("\taddb #<$ff81+%u", (uint16_t)node->lhs->val);
      println("\tadca #>$ff81+%u", (uint16_t)node->lhs->val);
      return;
    }
    if (node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  node->rhs->lhs->ty->kind == TY_CHAR
    && !node->rhs->lhs->ty->is_unsigned
    &&  can_direct_imm_ext(node->lhs)) {
      gen_expr(node->rhs->lhs);
      println("\tclra");          // int <- - (signed char rhs)
      println("\teorb #$7f");     // excess-127
      println("\taddb #<$ff81");
      println("\tadca #>$ff81");
      if (gen_direct_imm_ext(node->lhs,"addb","adca")) {
        return;
      }
      assert(0);
    }
    if (can_direct_imm_ext(node->lhs)) {
      gen_expr(node->rhs);
      println("\tcomb");
      println("\tcoma");
      if (gen_direct_imm_ext(node->lhs,"adcb","adca")) {
        return;
      }
      assert(0);
    }
    if (can_direct(node->lhs)){
      gen_expr(node->rhs);
      negd();
      if(gen_direct(node->lhs,"addb","adca"))
        return;
      assert(0);
    }
    if (node->lhs->kind == ND_CAST
    &&  is_int16(node->lhs->ty)
    &&  is_int8(node->lhs->lhs->ty)
    &&  node->lhs->lhs->ty->is_unsigned
    &&  node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  is_int8(node->rhs->lhs->ty)
    &&  node->rhs->lhs->ty->is_unsigned ) {
      gen_expr(node->lhs->lhs);
      push1();
      gen_expr(node->rhs->lhs);
      popa();
      println("\tsba");
      println("\ttab");
      println("\tldaa #0");
      println("\tsbca #0");
      return;
    }
    if (node->lhs->kind == ND_CAST
    &&  is_int16(node->lhs->ty)
    &&  is_int8(node->lhs->lhs->ty)
    &&  !node->lhs->lhs->ty->is_unsigned
    &&  node->rhs->kind == ND_CAST
    &&  is_int16(node->rhs->ty)
    &&  is_int8(node->rhs->lhs->ty)
    &&  !node->rhs->lhs->ty->is_unsigned ) {
      if (can_direct_8bit_ext_ix(node->rhs->lhs)) {
        gen_expr(node->lhs->lhs);
        println("\tclra");
        gen_direct_8bit_ext_ix(node->rhs->lhs,"subb");
        char *label = new_jump_label();
        println("\tbge %s",label);
        println("\tdeca");
        println("%s:",label);
        return;
      }
      if (can_direct_8bit_ext_ix(node->lhs->lhs)) {
        gen_expr(node->rhs->lhs);
        println("\teorb #$80");
        gen_direct_8bit_ext_ix(node->lhs->lhs,"ldaa");
        println("\teora #$80");
        println("\tsba");
        println("\ttab");
        println("\tldaa #0");
        println("\tsbca #0");
        return;
      }
      gen_expr(node->lhs->lhs);
      println("\teorb #$80");
      push1();
      gen_expr(node->rhs->lhs);
      println("\teorb #$80");
      popa();
      println("\tsba");
      println("\ttab");
      println("\tldaa #0");
      println("\tsbca #0");
      return;
    }
    if (node->rhs->kind == ND_MUL
    &&  is_int16(node->rhs->ty)
    &&  is_integer_constant(node->rhs->rhs, &val)
    &&  val==2
    &&  is_int16(node->rhs->lhs->ty)
    &&  test_addr_ix(node->rhs->lhs)) {
      gen_expr(node->lhs);
      MemOperand *mem = gen_addr_ix(node->rhs->lhs);
      op_mem(mem, node->rhs->lhs->ty, "subb", "sbca");
      op_mem(mem, node->rhs->lhs->ty, "subb", "sbca");
      return;
    }
    if (node->rhs->kind     == ND_CAST
    &&  is_int16(node->rhs->ty)
//  &&  !node->rhs->ty->is_unsigned
    &&  is_int8(node->rhs->lhs->ty)
    &&  !node->rhs->lhs->ty->is_unsigned
    &&  test_addr_ix(node->rhs->lhs)) {
      gen_expr(node->lhs);
      MemOperand *mem = gen_addr_ix(node->rhs->lhs);
      char *label = new_jump_label();
      println("\ttst %s", make_byte_operand(mem, 0));
      println("\tbpl %s",label);
      println("\tinca");
      println("%s:",label);
      println("\tsubb %s", make_byte_operand(mem, 0));
      println("\tsbca #0");
      return;
    }
    if (node->lhs->kind     == ND_CAST
    &&  is_int16(node->lhs->ty)
//  &&  !node->lhs->ty->is_unsigned
    &&  is_int8(node->lhs->lhs->ty)
    &&  !node->lhs->lhs->ty->is_unsigned
    &&  test_addr_ix(node->lhs->lhs)) {
      gen_expr(node->rhs);
      MemOperand *mem = gen_addr_ix(node->lhs->lhs);
      char *label = new_jump_label();
      println("\ttst %s", make_byte_operand(mem, 0));
      println("\tbpl %s",label);
      println("\tinca");        // -1 after com
      println("%s:",label);
      println("\tcomb");        // -D = ~D + 1, com makes C=1
      println("\tcoma");
      println("\tadcb %s", make_byte_operand(mem, 0));
      println("\tadca #0");
      return;
    }
    gen_expr(node->rhs);		// TODO: lhs to rhs
    cast(node->rhs->ty, node->ty);
    push();
    gen_expr(node->lhs);
    println("\ttsx");
    println("\tsubb 1,x");
    println("\tsbca 0,x");
    IX_invalidate();
    ins(2);
    return;
  case ND_MUL:
    if (gen_mul8u(node)) {
      return;
    }
    if (gen_mul8s(node)) {
      return;
    }
    if (gen_mul16(node)) {
      return;
    }
    assert(0);
  case ND_DIV:
    if (is_int16(node->lhs->ty)
    &&  is_int16(node->ty)){
      switch(node->rhs->kind){
      case ND_NUM:
        switch (node->rhs->ty->kind) {
        case TY_INT:
        case TY_SHORT:
          if (node->lhs->ty->is_unsigned){
            switch(node->rhs->val){
            case 2:
            case 4:
            case 8:
            case 16:
              gen_expr(node->lhs);
              int n = exact_log2(node->rhs->val);
              for (int i=0; i<n; i++) {
                println("\tlsra");
                println("\trorb");
              }
              return;
            }
          }else{
            switch(node->rhs->val){
            case 2:
              gen_expr(node->lhs);
              println("\tasra");
              println("\trola");
              println("\tadcb #0");
              println("\tadca #0");
              println("\tasra");
              println("\trorb");
              return;
            }
          }
        }
      }
    }
    if (node->ty->kind == TY_CHAR) {
      gen_expr(node->rhs);
      push1();
      gen_expr(node->lhs);
      if (node->ty->is_unsigned) {
        println("\tjsr __div8x8u");
      }else{
        println("\tjsr __div8x8s");
      }
      IX_invalidate();
      ins(1);
      return;
    }
    // 16bit / 16bit
    gen_expr(node->rhs);
    push();
    gen_expr(node->lhs);
    if (node->ty->is_unsigned) {
      println("\tjsr __div16x16u");
    }else{
      println("\tjsr __div16x16s");
    }
    IX_invalidate();
    ins(2);
    return;
  case ND_MOD:
    if (node->ty->kind == TY_CHAR) {
      gen_expr(node->rhs);
      push1();
      gen_expr(node->lhs);
      if (node->ty->is_unsigned) {
        println("\tjsr __mod8x8u");
      }else{
        println("\tjsr __mod8x8s");
      }
      IX_invalidate();
      ins(1);
      return;
    }
    gen_expr(node->rhs);
    push();
    gen_expr(node->lhs);
    if (node->ty->is_unsigned) {
      println("\tjsr __rem16x16u");
    }else{
      println("\tjsr __rem16x16s");
    }
    IX_invalidate();
    ins(2);
    return;
  case ND_BITAND:
  case ND_BITOR:
  case ND_BITXOR: {
    char *opb, *opa;
    switch (node->kind) {
    case ND_BITAND: opb = "andb"; opa = "anda"; break;
    case ND_BITOR:  opb = "orab"; opa = "oraa"; break;
    case ND_BITXOR: opb = "eorb"; opa = "eora"; break;
    default: assert(0);
    }
    if (is_int8(node->ty)) {
      if (gen_direct_lr_8bit(node, opb))
        return;
      gen_expr(node->lhs);
      push1();
      gen_expr(node->rhs);
      println("\ttsx");
      println("\t%s 0,x", opb);
      IX_invalidate();
      ins(1);
      return;
    }
    if (gen_direct_lr(node, opb, opa))
      return;
    gen_expr(node->lhs);
    push();
    gen_expr(node->rhs);
    println("\ttsx");
    println("\t%s 1,x", opb);
    println("\t%s 0,x", opa);
    IX_invalidate();
    ins(2);
    return;
  } // ND_BITAND, ND_BITOR, ND_BITOXR
  case ND_EQ:
  case ND_NE:
  case ND_LT:
  case ND_LE:
  case ND_GT:
  case ND_GE: // 8 ot 16bit relop
    // 8bit relop 8bit ?
    if (is_int8(node->lhs->ty) && is_int8(node->rhs->ty)) {
      assert(node->lhs->ty->is_unsigned == node->rhs->ty->is_unsigned);
      if (is_integer_constant(node->rhs, &val) &&  val==0){
        gen_expr(node->lhs);
        if (node->lhs->ty->is_unsigned) {
          switch(node->kind) {
          case ND_EQ: println("\tjsr __eq8_zero"); return;
          case ND_NE: println("\tjsr __ne8_zero"); return;
          case ND_LT: println("\tclrb");
                      println("\tclra");
                      return;
          case ND_LE: println("\tjsr __eq8_zero"); return;
          case ND_GT: println("\tjsr __ne8_zero"); return;
          case ND_GE: println("\tclra");
                      println("\tldab #1");
                      return;
          default:    assert(0);
          }
        }else{  // signed
          switch(node->kind) {
          case ND_EQ: println("\tjsr __eq8_zero");    return;
          case ND_NE: println("\tjsr __ne8_zero");    return;
          case ND_LT: println("\tjsr __lt8s_zero");   return;
          case ND_GE: println("\tjsr __ge8s_zero");   return;
          case ND_LE: println("\tjsr __le8s_zero");   return;
          case ND_GT: println("\tjsr __gt8s_zero");   return;
          default:    assert(0);
          }
        }
      }
      if (can_direct_8bit(node->rhs)){
        gen_expr(node->lhs);
        if(!gen_direct_8bit(node->rhs,"subb")) {
          assert(0);
        }
      }else{
        gen_expr(node->lhs);
        push1();
        gen_expr(node->rhs);
        popa();
        println("\tsba");
      }
      switch(node->kind){
      case ND_EQ:
        println("\tjsr __eq8");
        break;
      case ND_NE:
        println("\tjsr __ne8");
        break;
      case ND_LT:
        if (node->lhs->ty->is_unsigned)
          println("\tjsr __lt8u");
        else
          println("\tjsr __lt8s");
        break;
      case ND_LE:
        if (node->lhs->ty->is_unsigned)
          println("\tjsr __le8u");
        else
          println("\tjsr __le8s");
        break;
      case ND_GT:
        if (node->lhs->ty->is_unsigned)
          println("\tjsr __gt8u");
        else
          println("\tjsr __gt8s");
        break;
      case ND_GE:
        if (node->lhs->ty->is_unsigned)
          println("\tjsr __ge8u");
        else
          println("\tjsr __ge8s");
        break;
      default:
        assert(0);
      }
      return;
    }
    // must be 16bit op 16bit
    if (!is_int16_or_ptr_or_array(node->lhs->ty)
    ||  !is_int16_or_ptr_or_array(node->rhs->ty))
      error_tok(node->tok, "internal error: not 16bit op 16bit");
    // expr op 0
    if (is_integer_constant(node->rhs, &val) && val==0){
      gen_expr(node->lhs);
      if (node->lhs->ty->is_unsigned) {
        switch(node->kind) {
        case ND_EQ: println("\tjsr __eq16_zero");   return;
        case ND_NE: println("\tjsr __ne16_zero");   return;
        case ND_LT: println("\tclrb");
                    println("\tclra");
                    return;
        case ND_LE: println("\tjsr __eq16_zero");   return;
        case ND_GT: println("\tjsr __ne16_zero");   return;
        case ND_GE: println("\tclra");
                    println("\tldab #1");
                    return;
        default:    assert(0);
        }
      }else{
        switch(node->kind) { // signed
        case ND_EQ: println("\tjsr __eq16_zero");   return;
        case ND_NE: println("\tjsr __ne16_zero");   return;
        case ND_LT: println("\tjsr __lt16s_zero");  return;
        case ND_LE: println("\tjsr __le16s_zero");  return;
        case ND_GT: println("\tjsr __gt16s_zero");  return;
        case ND_GE: println("\tjsr __ge16s_zero");  return;
        default:    assert(0);
        }
      }
    }
    MemOperand mem;
    if ((node->kind == ND_EQ || node->kind == ND_NE)
    &&  test_expr_x(node->lhs)
    &&  get_operand_imm_ext(node->rhs, &mem)) {
      char *skip = new_jump_label();
      gen_expr_x(node->lhs);
      println("\tclra");
      println("\tclrb");
      cpx_mem(&mem);
      println("\t%s %s", node->kind == ND_EQ ? "bne" : "beq", skip);
      println("\tincb");
      println("%s:", skip);
      return;
    }
    if (can_direct(node->rhs)){
      gen_expr(node->lhs);
      if(!gen_direct(node->rhs,"subb","sbca")) {
        assert(0);
      }
    }else{
      gen_expr(node->rhs);
      push();
      gen_expr(node->lhs);
      println("\ttsx");
      IX_invalidate();
      println("\tsubb 1,x");
      println("\tsbca 0,x");
      ins(2);
    }
    if (node->kind == ND_EQ) {
      println("\tjsr __eq16");
    } else if (node->kind == ND_NE) {
      println("\tjsr __ne16");
    } else if (node->kind == ND_LT) {
      if (node->lhs->ty->is_unsigned)
        println("\tjsr __lt16u");
      else
        println("\tjsr __lt16s");
    } else if (node->kind == ND_LE) {
      if (node->lhs->ty->is_unsigned)
        println("\tjsr __le16u");
      else
        println("\tjsr __le16s");
    } else if (node->kind == ND_GT) {
      if (node->lhs->ty->is_unsigned)
        println("\tjsr __gt16u");
      else
        println("\tjsr __gt16s");
    } else if (node->kind == ND_GE) {
      if (node->lhs->ty->is_unsigned)
        println("\tjsr __ge16u");
      else
        println("\tjsr __ge16s");
    }
    return;
  case ND_SHL: {
    int64_t val;

    if (is_integer_constant(node->rhs, &val)){
      gen_expr(node->lhs);
      if (node->ty->size < node->lhs->ty->size) {
        gen_shl(node->ty,val);
      }else{
        gen_shl(node->lhs->ty,val);
      }
      return;
    }
    switch(node->ty->kind) {
    case TY_BOOL:
    case TY_CHAR:
      char *skip = new_jump_label();
      char *loop = new_jump_label();
      if (can_direct_8bit(node->rhs)) {
        gen_expr(node->lhs);
        if(!gen_direct_8bit(node->rhs,"ldaa")) {
          assert(0);
        }
      }else if (can_direct_8bit(node->lhs)) {
        gen_expr(node->rhs);
        println("\ttba");
        if(!gen_direct_8bit(node->lhs,"ldab")) {
          assert(0);
        }
        println("\ttsta");
      }else{
        gen_expr(node->lhs);
        push1();
        gen_expr(node->rhs);
        println("\ttba");
        pop1();
      }
      if (opt('O','3')) {
        char *jump  = new_jump_label();
        //println("\tbeq %s",skip);
        println("\tsuba #8");
        println("\tbcc %s",loop);
        println("\tnega");
        println("\tstaa %s+1",jump);
        println("\tldx #%s",loop);
        println("%s:",jump);
        println("\tjmp 0,x");
        println("%s:",loop);
        for (int i=0; i<8; i++) {
          println("\taslb");
        }
        println("%s:",skip);
        IX_invalidate();
        return;
      }
      println("\tbeq %s",skip);
      println("%s:",loop);
      println("\taslb");
      println("\tdeca");
      println("\tbne %s",loop);
      println("%s:",skip);
      return;
    }
    gen_expr(node->rhs);
    push1();
    gen_expr(node->lhs);
//  shl16: AccAB << TOS(8bit)
    if (opt('O','2')) {
      char *skip = new_jump_label();
      char *loop = new_jump_label();
      println("\ttsx");
      println("\ttst 0,x");
      println("\tbeq %s",skip);
      println("%s:",loop);
      println("\taslb");
      println("\trola");
      println("\tdec 0,x");
      println("\tbne %s",loop);
      println("%s:",skip);
      IX_invalidate();
      ins(1);
      return;
    }
    println("\tjsr __shl16");
    // IX_invalidate();
    ins(1);
    return;
  } // ND_SHL
  case ND_SHR: {
    int64_t val;

    if (is_integer_constant(node->rhs, &val)){
      gen_expr(node->lhs);
      gen_shr(node->lhs->ty,val);
      return;
    }
    switch (node->lhs->ty->kind) {
    case TY_BOOL:
    case TY_CHAR:
      char *skip = new_jump_label();
      char *loop = new_jump_label();
      if (can_direct_8bit(node->rhs)) {
        gen_expr(node->lhs);
        if(!gen_direct_8bit(node->rhs,"ldaa")) {
          assert(0);
        }
      }else if (can_direct_8bit(node->lhs)) {
        gen_expr(node->rhs);
        println("\ttba");
        if(!gen_direct_8bit(node->lhs,"ldab")) {
          assert(0);
        }
        println("\ttsta");
      }else{
        gen_expr(node->lhs);
        push1();
        gen_expr(node->rhs);
        println("\ttba");
        pop1();
      }
      if (opt('O','3')) {
        char *jump  = new_jump_label();
        //println("\tbeq %s",skip);
        println("\tsuba #8");
        println("\tbcc %s",loop);
        println("\tnega");
        println("\tstaa %s+1",jump);
        println("\tldx #%s",loop);
        println("%s:",jump);
        println("\tjmp 0,x");
        println("%s:",loop);
        for (int i=0; i<8; i++) {
          if (node->lhs->ty->is_unsigned){
            println("\tlsrb");
          }else{
            println("\tasrb");
          }
        }
        println("%s:",skip);
        IX_invalidate();
        return;
      }
      println("\tbeq %s",skip);
      println("%s:",loop);
      if (node->lhs->ty->is_unsigned){
        println("\tlsrb");
      }else{
        println("\tasrb");
      }
      println("\tdeca");
      println("\tbne %s",loop);
      println("%s:",skip);
      return;
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
      gen_expr(node->rhs);
      push1();
      gen_expr(node->lhs);
      //  shr16: AccAB >> TOS(8bit)
      if (opt('O','2')) {
        char *skip = new_jump_label();
        char *loop = new_jump_label();
        println("\ttsx");
        println("\ttst 0,x");
        println("\tbeq %s",skip);
        println("%s:",loop);
        if (node->lhs->ty->is_unsigned){
          println("\tlsra");
          println("\trorb");
        }else{
          println("\tasra");
          println("\trorb");
        }
        println("\tdec 0,x");
        println("\tbne %s",loop);
        println("%s:",skip);
        IX_invalidate();
      }else if (node->lhs->ty->is_unsigned){
        println("\tjsr __shr16u");
        // IX_invalidate();
      }else{
        println("\tjsr __shr16s");
        // IX_invalidate();
      }
      ins(1);
      return;
    default:
      assert(0);
    }
  } // ND_SHR
  default: ;
  }
  error_tok(node->tok, "invalid expression");
}

void stmt_dump(Node *node)
{
  static char *pp = NULL;

  if (!opt('g','2') && !opt('g','3')) {
    return;
  }
  if (node == NULL
  ||  node->tok == NULL
  ||  node->tok->loc == NULL) {
    return;
  }

  char *p = node->tok->loc;

  if (*p == ';') {
    return;
  }

  if (pp!=p) {
    while (p > node->tok->file->contents) {
      p--;
      if (*p==';' || *p=='\r' || *p=='\n') {
        p++;
        break;
      }
    }
    while (isspace(*p)) {
      p++;
    }
  }
  char *end = p;
  while(*end && *end!='\r' && *end!='\n'){
    end++;
  }
  int n = end - p;
  if (n == 0) {
    return;
  }
  if (n == 1 && *p == ';') {
    return;
  }
  if (pp == end) {
    return;
  }
  println("; %.*s",MIN(n,75),p);
  pp = end;
}

static void gen_stmt(Node *node)
{
  stmt_dump(node);
  if (opt('g','3')) {
    ast_node_dump(node);
  }

  switch (node->kind) {
  case ND_IF: {
    int c = count();
    char *L_else;
    char *L_end;

    if (node->els){
      L_else = new_label_count("L_else_%d",c);
      L_end  = new_label_count("L_end_%d",c);
    }else{
      L_end  = new_label_count("L_end_%d",c);
      L_else = L_end;
    }
#if 0
    fprintf(stderr, "IF %p cond=%p kind=%d lhs=%p line=%d\n",
        (void*)node, (void*)node->cond, node->cond->kind,
        (void*)node->cond->lhs, node->cond->tok->line_no);
#endif
    node->cond = optimize_condition(node->cond);
    if (!gen_jump_if_false(node->cond,L_else)){
      assert(0);
    }
    gen_stmt(node->then);
    if (node->els){
      println("\tjmp %s", L_end);
      println("%s:", L_else);
      IX_invalidate();
      gen_stmt(node->els);
    }
    println("%s:", L_end);
    IX_invalidate();
    return;
  }
  case ND_FOR: {
    int64_t val;
    char *if_false = node->brk_label;
    int c = count();
    char *L_begin = new_label_count("L_begin_%d",c);
    if (node->init) {
      if (opt('g','3')) {
        stmt_dump(node->init);
        ast_node_dump(node->init);
      }
      gen_stmt(node->init);
    }
    println("%s:", L_begin);
    IX_invalidate();
    if (node->cond) {
      node->cond = optimize_condition(node->cond);
      if (opt('g','3')) {
        stmt_dump(node->cond);
        ast_node_dump(node->cond);
      }
      if (is_integer_constant(node->cond,&val)) {
        if (val==0) {
          println("\tjmp %s", if_false);
        }
      }else{
        if (!gen_jump_if_false(node->cond,if_false)){
          assert(0);
//        gen_expr(node->cond);
//        if (!is_compare_or_not(node->cond))
//          cmp_zero(node->cond->ty);
//        println("\tjeq %s", if_false);
        }
      }
    }
    gen_stmt(node->then);
    if (check_used_label(node->cont_label)) {
      println("%s:", node->cont_label);
      IX_invalidate();
    }
    if (node->inc) {
      node->inc = optimize_expr(node->inc);
      if (opt('g','3')) {
        stmt_dump(node->inc);
        ast_node_dump(node->inc);
      }
      node->inc->retval_unused = true;
      gen_expr(node->inc);
    }
    println("\tjmp %s", L_begin);
    println("%s:", if_false);
    IX_invalidate();
    return;
  }
  case ND_DO: {
    int c = count();
    int64_t val;
    char *L_begin = new_label_count("L_begin_%d",c);
    println("%s:",L_begin);
    IX_invalidate();
    gen_stmt(node->then);
    if (check_used_label(node->cont_label)) {
      println("%s:", node->cont_label);
      IX_invalidate();
    }
    stmt_dump(node->cond);
    node->cond = optimize_condition(node->cond);
    if (is_integer_constant(node->cond,&val)) {
      if (val!=0) {
        println("\tjmp %s", L_begin);
        IX_invalidate();
      }
    }else{
      if (!gen_jump_if_true(node->cond,L_begin)){
        assert(0);
//      gen_expr(node->cond);
//      if (!is_compare_or_not(node->cond))
//        cmp_zero(node->cond->ty);
//      println("\tjne %s", L_begin);
      }
      IX_invalidate();
    }
    println("%s:", node->brk_label);
    IX_invalidate();
    return;
  } // ND_DO
  case ND_SWITCH: {
    bool has_case_ranges = false;
    bool need_integral_promotion = false;

    node->cond = optimize_expr(node->cond);
    if (node->cond->ty->size == 1) {
      for (Node *n = node->case_next; n; n = n->case_next) {
        if (node->cond->ty->is_unsigned) {
          if ((n->begin<0 || n->begin>255)
          ||  (n->end  <0 || n->end  >255)) {
            need_integral_promotion = true;
            break;
          }
        }else{
          if ((n->begin<-128 || n->begin>127)
          ||  (n->end  <-128 || n->end  >127)) {
            need_integral_promotion = true;
            break;
          }
        }
      }
    }
    if (need_integral_promotion) {
      node->cond = new_cast_if_needed(node->cond,ty_int);
    }

    for (Node *n = node->case_next; n; n = n->case_next) {
      if (n->begin != n->end) {
        has_case_ranges = true;
        break;
      }
    }
    if (node->cond->ty->size == 2 && !has_case_ranges) {
      gen_expr_to_x(node->cond);
    }else{
      gen_expr(node->cond);
    }
    for (Node *n = node->case_next; n; n = n->case_next) {
      // TODO: 32bit case
      stmt_dump(n);
      if (n->begin == n->end) {
        switch (node->cond->ty->size) {
        case 1:
          println("\tcmpb #<%ld",n->begin);
          println("\tjeq %s", n->label);
          break;
        case 2:
          if (has_case_ranges) {
            int c = count();
            println("\tcmpb #<%ld",n->begin);
            println("\tbne L_case_%d",c);
            println("\tcmpa #>%ld",n->begin);
            println("\tjeq %s", n->label);
            println("L_case_%d:",c);
            IX_invalidate();
          }else{
            println("\tcpx #%ld",n->begin);
            println("\tjeq %s", n->label);
          }
          break;
        case 4: {
          int c = count();
          println("\tldx #%ld	; %ld",n->begin & 0x0ffff,n->begin);
          println("\tcpx @long+2");
          println("\tbne L_case_%d",c);
          println("\tldx #%ld",(n->begin>>16)&0x0ffff);
          println("\tcpx @long");
          println("\tjeq %s", n->label);
          println("L_case_%d:",c);
          IX_invalidate();
          break;
        }
        default:
          assert(0);
        }
        continue;
      }
      // [GNU] Case ranges
      if (n->begin <= ty_min_value(node->cond->ty)
      &&  n->end   >= ty_max_value(node->cond->ty)) {
        println("\tjmp %s", n->label);
        continue;
      }
      switch (node->cond->ty->size) {
      case 1:
        println("\ttba");
        println("\tsuba #%ld", n->begin);
        println("\tcmpa #%ld", n->end - n->begin + 1);
        println("\tjcs %s",   n->label);
        break;
      case 2:
        println("\tpshb");
        println("\tpsha");
        println("\tsubb #<%ld", n->begin);
        println("\tsbca #>%ld", n->begin);
        println("\tsubb #<%ld", n->end - n->begin + 1);
        println("\tsbca #>%ld", n->end - n->begin + 1);
        println("\tpula");
        println("\tpulb");
        println("\tjcs %s", n->label);
        break;
      case 4: {
        int c = count();
        ldx_label(long_literal_label(n->begin));
        if (node->cond->ty->is_unsigned) {
          println("\tjsr __ge32ux");
        } else {
          println("\tjsr __ge32sx");
        }
        println("\tjeq L_case_%d",c);
        ldx_label(long_literal_label(n->end));
        if (node->cond->ty->is_unsigned) {
          println("\tjsr __le32ux");
        } else {
          println("\tjsr __le32sx");
        }
        println("\tjne %s", n->label);
        println("L_case_%d:",c);
        IX_invalidate();
        break;
      }
      }
    }

    if (node->default_case)
      println("\tjmp %s", node->default_case->label);

    println("\tjmp %s", node->brk_label);
    IX_invalidate();
    gen_stmt(node->then);
    println("%s:", node->brk_label);
    IX_invalidate();
    return;
  } // ND_SWITCH
  case ND_CASE:
    println("%s:", node->label);
    IX_invalidate();
    gen_stmt(node->lhs);
    return;
  case ND_BLOCK:
    for (Node *n = node->body; n; n = n->next)
      gen_stmt(n);
    return;
  case ND_GOTO:
    println("\tjmp %s", node->unique_label);
    mark_used_label(node->unique_label);
    return;
  case ND_GOTO_EXPR:
    node->lhs = optimize_expr(node->lhs);
    gen_expr(node->lhs);
    println("\tpshb	; jmp [AccD]");
    println("\tpsha");
    println("\trts");
    println(";");
    return;
  case ND_LABEL:
    println("%s:", node->unique_label);
    IX_invalidate();
    gen_stmt(node->lhs);
    return;
  case ND_RETURN:
    if (node->lhs) {
      node->lhs = optimize_expr(node->lhs);
      gen_expr(node->lhs);
      Type *ty = node->lhs->ty;
      switch (ty->kind) {
      case TY_STRUCT:
      case TY_UNION:
        copy_struct_mem();
        break;
      }
    }
    if (!current_fn->use_bp) {
      if (opt('g','2')) {
        println("; function has no params & locals");
      }
      IX_invalidate();
      println("\trts");
      return;
    }
    println("\tjmp L_return_%d", current_fn->function_no);
    current_fn->return_count++;
//    println("\tjmp L_return_%s", current_fn->name);
    return;
  case ND_EXPR_STMT:
    if (opt('g','4')) {
      ast_node_dump(node->lhs);
    }
    node->lhs = optimize_expr(node->lhs);
    if (opt('g','4')) {
      ast_node_dump(node->lhs);
    }
    node->lhs->retval_unused = true;
    gen_expr(node->lhs);
    return;
  case ND_ASM:
    if (strchr(node->asm_str,':')==NULL) {
      println("\t%s", node->asm_str);
    }else{
      println("%s", node->asm_str);
    }
    return;
  }

  error_tok(node->tok, "invalid statement");
}

static void assign_lvar_offsets(Obj *prog) {
  for (Obj *fn = prog; fn; fn = fn->next) {
    if (!fn->is_function)
      continue;

    int top = 0;
    int gp = 0;	// if gp==0 can use reg_param.

    fn->stack_size = 0;
    int has_implicit_reg_param = 0;
    switch (fn->ty->return_ty->kind){
    case TY_STRUCT:
    case TY_UNION:
      has_implicit_reg_param = 1;
      gp++;
    }

    for (Obj *var = fn->params; var; var = var->next) {
      Type *ty = var->ty;

      var->reg_param = 0;	// pass by registe? 1:reg, 0:stack

      switch (ty->kind) {
      case TY_STRUCT:
      case TY_UNION:
        gp++;
        var->offset = -2;	// STRUCT/UNION must pass via stack
        continue;
      default:
        if (gp++<1){		// only one args pass by register
          var->offset = -1;
          var->reg_param = 1;	// reg param mark
          continue;
        }
        var->offset = -2;		// stack param mark
      }
    }

    // Calculate size of local variable area and Assign offsets to locals
    int ret_skipped = 0;
    for (Obj *var = fn->locals; var; var = var->next) { // locals & args
      if (var->offset>0)
        continue;
      if (var->offset == -1) {	// register param
        fn->stack_size = top;
        var->offset = top;
        top += var->ty->size + 4;	// skip old @bp, ret addr
        ret_skipped = 1;
        continue;
      }else if (var->offset == -2){	// stack param
        if (!ret_skipped) {
          fn->stack_size = top;
          top += 4 + (has_implicit_reg_param?2:0);
          ret_skipped = 1;
        }
        var->offset = top;
        top += var->ty->size;
        continue;
      }else{ // allocate local vars
        var->offset = top;
        top += var->ty->size;
        fn->stack_size = top;
      }
    }
  }
}

static void emit_data(Obj *prog) {
  for (Obj *var = prog; var; var = var->next) {
    if (var->is_function || !var->is_definition)
      continue;

    if (!var->is_static)
      println("\t.export _%s", var->name);

    int align = (var->ty->kind == TY_ARRAY && var->ty->size >= 16)
      ? MAX(16, var->align) : var->align;

    // Common symbol
    if (opt_fcommon && var->is_tentative) {
      println(";  .comm %s, %d, %d", var->name, var->ty->size, align);
      println("_%s:",var->name);
      switch(var->ty->size){
      case 1: println("\t.byte 0");
        break;
      case 2:	println("\t.word 0");
        break;
      case 4:	println("\t.word 0");
        println("\t.word 0");
        break;
      default:println("\t.blkb %d",var->ty->size);
        break;
      }
      continue;
    }

    if (var->init_data) {
      println(";");
      println(";\t.type %s, @object", var->name);
      println(";\t.size %s, %d", var->name, var->ty->size);
      if (var->is_literal)
        println("\t.literal");
      else
        println("\t.data");

      println("_%s:", var->name);

      Relocation *rel = var->rel;
      int pos = 0;
      println("; var->ty->size = %d",var->ty->size);
      while (pos < var->ty->size) {
        if (rel && rel->offset == pos) {
          println("\t.word _%s%+ld", *rel->label, rel->addend);
          rel = rel->next;
          pos += 2;
        } else {
          if (isprint(var->init_data[pos])
          &&  var->init_data[pos]!='\\'   ){
            println("\t.byte %d	; '%c'", var->init_data[pos],
                                         var->init_data[pos]);
          }else{
            println("\t.byte %d", var->init_data[pos]);
          }
          pos++;
        }
      }
      continue;
    }

    println("\t.bss");
    println("_%s:\n\t.ds %d", var->name,var->ty->size);
  }
}

typedef struct LongLiteral LongLiteral;
struct LongLiteral {
  LongLiteral *next;
  uint32_t     bits;
};

static LongLiteral *long_literals;

char *long_literal_label(int64_t val)
{
  uint32_t bits = (uint32_t)val;
  LongLiteral *ll;

  for (ll = long_literals; ll; ll = ll->next) {
    if (ll->bits == bits) {
      return format("CL_%08x",bits);
    }
  }
  ll = calloc(1,sizeof(LongLiteral));
  ll->bits = bits;
  ll->next = long_literals;
  long_literals = ll;
  return format("CL_%08x",bits);
}

static void emit_long_literals(void)
{
  if (!long_literals) {
    return;
  }
  println("\t.literal");
  for (LongLiteral *ll = long_literals; ll; ll = ll->next) {
    println(";");
    println("; long %ld",(long)(int32_t)ll->bits);
    println("CL_%08x:",ll->bits);
    println("\t.word %d",(ll->bits>>16) & 0xffff);
    println("\t.word %d",(ll->bits    ) & 0xffff);
  }
}

static void emit_text(Obj *prog) {
  for (Obj *fn = prog; fn; fn = fn->next) {
    if (!fn->is_function || !fn->is_definition)
      continue;

    if (!fn->is_live)
      continue;

    if (!fn->is_static)
      println("\t.export _%s", fn->name);

    // Prologue
    if (opt('g','2')) {
      println("; function %s prologue emit_text",fn->name);
      println("; function %s use alloca/vla %d use functions %d",
                  fn->name,fn->use_alloca,fn->use_funcall);
      println("; fn->body->kind=%d",fn->body->kind);
    }
    println("\t.code");
//  println("\t.type %s, @function", fn->name);
    println("_%s:", fn->name);
    current_fn = fn;
    current_fn->function_no = count();
    current_fn->return_count = 0;
    if(fn->body->kind==ND_BLOCK && fn->body->body==NULL){	// empty function
      println("\trts	; empty function");
      println(";");
      IX_invalidate();
      continue;
    }
    fn->use_bp = false;
    if (!fn->params
    &&  !fn->stack_size
    &&  !fn->use_alloca
    &&  (fn->ty->return_ty->kind != TY_STRUCT)
    &&  (fn->ty->return_ty->kind != TY_UNION)) {
      println("; function has no params & locals, not use @bp");
      IX_invalidate();
      depth = 0;
      goto no_params_locals;
    }
    fn->use_bp = true;

    int reg_param_size = 0;
    bool reg_param_is_float = false;

    switch (fn->ty->return_ty->kind){
    case TY_STRUCT:
    case TY_UNION:
      reg_param_size = 2;  // implicit return pointer passed by AccA:B
      break;
    default:               // only one argument pass via Acc A,B, @long.
      for (Obj *var = fn->params; var; var = var->next) {
        if (var->reg_param) {
          reg_param_size = var->ty->size;
          reg_param_is_float = is_flonum(var->ty);
          break;
        }
      }
    }

    // save passed-by-register arguments to stack
    if (opt('O','s')) {
      println("\tjsr __prologue_%d",reg_param_size);
    } else {

      if (reg_param_size==2) {    // AccAB has first arg.
        println("\tstaa @tmp1");
      }

      println("\tldaa @bp+1");    // push old @bp
      println("\tpsha");
      println("\tldaa @bp");
      println("\tpsha");

      if (reg_param_size==2) {
        println("\tldaa @tmp1");
      }

      switch (reg_param_size){    // push register param
      case 0:          break;
      case 1: push1(); break;
      case 2: push();  break;
      case 4:
        if (reg_param_is_float) {
          pushf();
        } else {
          pushl();
        }
        break;
      default:
        assert(0);
      }
    }

    // make new base pointer
    if (fn->stack_size<=5){    // 5 for speed, 13 for size
      des(fn->stack_size);
      println("\ttsx");        // 4 1
      println("\tstx @bp");    // 5 2

    }else{
      println("\tsts @bp");
      if (opt('O','s')) {
        if (fn->stack_size-1<=255) {
          ldab_i(fn->stack_size-1);
          println("\tjsr __sub_bp_b");
        }else{
          ldd_i(fn->stack_size-1);
          println("\tjsr __sub_bp_d");
        }
      }else{
        println("\tldab @bp+1");  // 22cyc / 14bytes
        println("\tldaa @bp");
        println("\tsubb #<%u",fn->stack_size-1);
        println("\tsbca #>%u",fn->stack_size-1);
        println("\tstab @bp+1");
        println("\tstaa @bp");
        println("\tldx @bp");
      }
      println("\ttxs");           // 4 1
    }

    IX_state = (IXState){.kind = IX_EXT, .base = "@bp", .off = 0};
    IX_changed();
    depth = 0;
    if (fn->alloca_bottom) {      // function has alloca or VLA.
      if (fn->alloca_bottom->offset<256){
        println("\tstx %d,x ; save sp to __alloca_bottom__",fn->alloca_bottom->offset);
      }else{
        println("\taddb #<%d",fn->alloca_bottom->offset);
        println("\tadca #>%d",fn->alloca_bottom->offset);
        tfr_dx();
        println("\tldab @bp+1");
        println("\tldaa @bp");
        println("\tstab 1,x ; save sp to __alloca_bottom__");
        println("\tstaa 0,x");
      }
    }
no_params_locals:

    // Emit code
    gen_stmt(fn->body);

    if (strcmp(fn->name, "main") == 0) {
      switch(fn->ty->return_ty->kind) {
      case TY_VOID:
      case TY_LONG:
      case TY_FLOAT:
      case TY_DOUBLE:
      case TY_LDOUBLE:
        break;
      default:
        println("\tclrb");
        println("\tclra");
        break;
      }
    }

    // Epilogue
    if (fn->return_count){
      println("L_return_%d:", fn->function_no);
    }
    if (opt('g','2')) {
      println("; function %s epilogue emit_text",fn->name);
      println("; recover sp, fn->stack_size=%d reg_param_size=%d",
                 fn->stack_size,reg_param_size);
      println("; fn->ty->return_ty->size = %d", fn->ty->return_ty->size);
      println("; function %s use alloca/vla %d",fn->name,fn->use_alloca);
    }
    if (!fn->use_bp) {
      if (opt('g','2')) {
        println("; function not use @bp");
      }
      IX_invalidate();
      goto no_params_locals2;
    }
    int can_use_b = 0;  // 0: live, 1: saved in @tmp2, 2: free
    switch (fn->ty->return_ty->kind){
    case TY_VOID:
    case TY_LONG:
    case TY_FLOAT:
    case TY_DOUBLE:
    case TY_LDOUBLE:
      can_use_b = 2;
      break;
    default:
      break;
    }

    // @bp -> locals
    //        saved register argument (if any)
    //        old @bp
    //        return address
    //        stack arguments

    int old_bp_offset = fn->stack_size + reg_param_size;  // &old_bp - bp

    if (old_bp_offset == 0) {         // no locals & no register args
      println("\tldx @bp");
      println("\ttxs");

      if (!can_use_b) {
        if (opt('O','s')) {
          println("\tjmp __popx_stxbp_x");
          goto epilogue_end;
        }
        println("\tldx 0,x");         // pulx (old @bp → IX)
        ins(2);
        println("\tstx @bp");
        IX_invalidate();

        goto bp_restored;
      }

    // move sp to &old_bp
    }else if (old_bp_offset == 1) {
      println("\tlds @bp");

    }else if (old_bp_offset <= 10) {
      if (opt('O','s') && can_use_b) {
        println("\tlds @bp");
        println("\tjmp __ins%d_pulbp_rts", old_bp_offset - 1);
        goto epilogue_end;
      }
      println("\tlds @bp");
      ins(old_bp_offset - 1);

    }else {                     // too many locals & register args.
      if (!can_use_b) {
        println("\tstab @tmp2");
        can_use_b = 1;
      }
      if (opt('O','s') && old_bp_offset <= 256) {
        ldab_i(old_bp_offset - 1);
        println("\tjsr __add_bp_b");
      }else{
        println("\tldab @bp+1"); //18cyc, 12bytes
        println("\taddb #<%u", (unsigned)(old_bp_offset - 1));
        println("\tstab @bp+1");
        println("\tldab @bp");
        println("\tadcb #>%u", (unsigned)(old_bp_offset - 1));
        println("\tstab @bp");
      }
      println("\tlds @bp");
    }

    // now, SP points @old_bp.
    if (!can_use_b) {
      println("\ttsx");
      println("\tldx 0,x");         // pulx (old @bp → IX)
      ins(2);
      println("\tstx @bp");

    }else if (opt('O','s')) {
      if (can_use_b == 1) {         // b was already saved in @tmp2
        println("\tjmp __pulbp_ldab_rts");
      }else {
        println("\tjmp __pulbp_rts");
      }
      goto epilogue_end;

    }else {
      println("\tpulb");            // pop @old_bp
      println("\tstab @bp");
      println("\tpulb");
      println("\tstab @bp+1");
      if (can_use_b == 1) {
        println("\tldab @tmp2");
      }
    }

bp_restored:
no_params_locals2:
    println("\trts");		// 5 1
    println(";");
epilogue_end: ;
  }
}

void codegen(Obj *prog, FILE *out) {
  output_file = out;

  println("\t.setcpu 6800");
  println(";\toption flag -O%c -g%c",opt_O,opt_g);
  File **files = get_input_files();
  for (int i = 0; files[i]; i++) {
    struct stat st;
    char buf[32];

    if (stat(files[i]->name, &st) == 0
    &&  strftime(buf, sizeof(buf), "%b %e %Y %H:%M:%S", localtime(&st.st_mtime))) {
      println(";\t.file %d \"%s\" %s", files[i]->file_no, files[i]->name, buf);
    }else{
      println(";\t.file %d \"%s\"", files[i]->file_no, files[i]->name);
    }
  }
  assign_lvar_offsets(prog);
  emit_text(prog);
  emit_data(prog);
  emit_float_literals();
  emit_long_literals();
}
