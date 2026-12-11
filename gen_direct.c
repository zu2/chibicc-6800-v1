#include "chibicc.h"

bool is_store(char *opb)
{
  if (opb==NULL)  return false;
  if (strncmp(opb,"sta",3)==0
  ||  strcmp( opb,"clr")==0
  ||  strcmp( opb,"inc")==0
  ||  strcmp( opb,"dec")==0
  ||  strcmp( opb,"asl")==0
  ||  strcmp( opb,"rol")==0
  ||  strcmp( opb,"asr")==0
  ||  strcmp( opb,"lsr")==0
  ||  strcmp( opb,"ror")==0
  ||  strcmp( opb,"neg")==0
  ||  strcmp( opb,"com")==0) {
    return true;
  }
  return false;
}

//
// cast to:
//   long lv -> ((char *)&lv)[3]
//
static Node *new_cast_long_to_char(Node *node)
{
  assert(node->ty->kind == TY_LONG);
  assert(is_modifiable_lvalue(node));

  Node *addr = new_unary(ND_ADDR, node, node->tok);
  addr->ty = pointer_to(node->ty);
 
  Node *ptr = new_cast(addr, pointer_to(ty_uchar));
  Node *off = new_int(3, node->tok);

  Node *add = new_binary(ND_ADD, ptr, off, node->tok);
  add->ty = ptr->ty;

  Node *low = new_unary(ND_DEREF, add, node->tok);
  low->ty = ty_uchar;

  return low;
}

//
// cast to:
//   (int)lv -> ((int *)&lv)[1]
//
static Node *new_cast_long_to_int(Node *node)
{
  assert(node->ty->kind == TY_LONG);
  assert(is_modifiable_lvalue(node));

  Node *addr = new_unary(ND_ADDR, node, node->tok);
  addr->ty = pointer_to(node->ty);

  Node *ptr = new_cast(addr, pointer_to(ty_uchar));
  Node *off = new_int(2, node->tok);

  Node *add = new_binary(ND_ADD, ptr, off, node->tok);
  add->ty = ptr->ty;

  Node *low = new_unary(ND_DEREF, new_cast(add, pointer_to(ty_int)), node->tok);
  low->ty = ty_int;

  return low;
}

static bool gen_direct_8bit_imm_sub(Node *node, char *opb, bool test)
{
  if (is_store(opb)) {
    assert(0);
  }

  if (!is_integer_or_ptr(node->ty)) {
    return false;
  }

  switch(node->kind){
  case ND_NUM:

    if (test) return true;

    if (strcmp(opb,"addb")==0 && (node->val & 0x00ff)==0) {
      return true;
    }
    if (strcmp(opb,"ldab")==0) {
      ldab_i((uint16_t)node->val);
    } else if (strcmp(opb,"andb")==0) {
      andb_i((uint16_t)node->val);
    } else if (strcmp(opb,"orab")==0) {
      orab_i((uint16_t)node->val);
    } else if (strcmp(opb,"eorb")==0) {
      eorb_i((uint16_t)node->val);
    } else {
      println("\t%s #<%u", opb, (uint16_t)node->val);
    }
    return true;
  case ND_CAST:
    if (node->ty->kind == TY_BOOL
    &&  node->lhs->ty->kind != TY_BOOL) {
      return false;
    }
    if (!is_integer_or_ptr(node->lhs->ty)) return false;

    if (can_direct_8bit_imm(node->lhs)) {
      if (test) return true;
      gen_direct_8bit_imm(node->lhs, opb);
      return true;
    }
    return false;
  }
  return false;
}

bool can_direct_8bit_imm(Node *node)
{
  return gen_direct_8bit_imm_sub(node,NULL,true);
}

bool gen_direct_8bit_imm(Node *rhs, char *opb)
{
  return gen_direct_8bit_imm_sub(rhs,opb,false);
}

static bool gen_direct_8bit_ext_sub(Node *node, char *opb, bool test)
{
  if (is_store(opb) && !is_int8(node->ty)) {
    assert(0);
  }

  if (!is_integer_or_ptr(node->ty)) {
    return false;
  }

  switch(node->kind){
  case ND_VAR:
  case ND_MEMBER:
  case ND_DEREF: {
    if (!is_int8(node->ty)
    &&  !is_int16_or_ptr(node->ty)) {
      return false;
    }
    if (!test_addr_ext(node)) {
      return false;
    }

    if (test) return true;

    MemOperand *mem = gen_addr_ext(node);
    if (is_store(opb)) {
      op_store_mem(mem, node->ty, opb, NULL);
    } else {
      op_mem(mem, node->ty, opb, NULL);
    }
    return true;
  }

  case ND_CAST:

    if (node->ty->kind == TY_BOOL
    &&  node->lhs->ty->kind != TY_BOOL) {
      return false;
    }

    if (!is_integer_or_ptr(node->lhs->ty)) return false;

    if (node->lhs->ty->kind == TY_LONG
    &&  is_modifiable_lvalue(node->lhs)) {
      Node *lhs = new_cast_long_to_char(node->lhs);

      if (can_direct_8bit_ext(lhs)) {
        if (test) return true;

        gen_direct_8bit_ext(lhs, opb);

        return true;
      }
      return false;
    }

    if (can_direct_8bit_ext(node->lhs)) {
      if (test) return true;

      gen_direct_8bit_ext(node->lhs, opb);

      return true;
    }
    return false;
  }

  return false;
}

bool can_direct_8bit_ext(Node *node)
{
  return gen_direct_8bit_ext_sub(node,NULL,true);
}

bool gen_direct_8bit_ext(Node *node, char *opb)
{
  return gen_direct_8bit_ext_sub(node,opb,false);
}

bool can_direct_8bit_imm_ext(Node *node)
{
  if (can_direct_8bit_imm(node)
  ||  can_direct_8bit_ext(node)) {
    return true;
  }

  return false;
}

bool gen_direct_8bit_imm_ext(Node *node, char *opb)
{
  if (can_direct_8bit_imm(node)) {
    return gen_direct_8bit_imm(node,opb);
  }
  if (can_direct_8bit_ext(node)) {
    return gen_direct_8bit_ext(node,opb);
  }

  return false;
}

static bool gen_direct_8bit_ix_sub(Node *node, char *opb, bool test)
{
  if (is_store(opb) && !is_int8(node->ty)) {
    assert(0);
  }

  if (!is_integer_or_ptr(node->ty)) {
    return false;
  }

  switch(node->kind){

  case ND_NUM:
    return false;

  case ND_CAST:

    if (node->ty->kind == TY_BOOL
    &&  node->lhs->ty->kind != TY_BOOL) {
      return false;
    }

    if (!is_integer_or_ptr(node->lhs->ty)) return false;

    if (node->lhs->ty->kind == TY_LONG
    &&  is_modifiable_lvalue(node->lhs)) {
      Node *lhs = new_cast_long_to_char(node->lhs);

      if (can_direct_8bit_ix(lhs)) {
        if (test) return true;
        gen_direct_8bit_ix(lhs, opb);
        return true;
      }
      return false;
    }

    if (can_direct_8bit_ix(node->lhs)) {
      if (test) return true;
      gen_direct_8bit_ix(node->lhs, opb);
      return true;
    }
    return false;

  default: {
    if (!is_int8(node->ty)
    &&  !is_int16_or_ptr(node->ty)) {
      return false;
    }
    if (!test_addr_ix(node)) {
      return false;
    }

    if (test) return true;

    MemOperand *mem = gen_addr_ix(node);
    if (is_store(opb)) {
      op_store_mem(mem, node->ty, opb, NULL);
    } else {
      op_mem(mem, node->ty, opb, NULL);
    }
    return true;
  }
  }
}

bool can_direct_8bit_ix(Node *node)
{
  return gen_direct_8bit_ix_sub(node,NULL,true);
}

bool gen_direct_8bit_ix(Node *node, char *opb)
{
  return gen_direct_8bit_ix_sub(node,opb,0);
}

bool can_direct_8bit_ext_ix(Node *node)
{
  if (can_direct_8bit_ext(node)
  ||  can_direct_8bit_ix (node)) {
    return true;
  }
  return false;
}

bool gen_direct_8bit_ext_ix(Node *node, char *opb)
{
  if (can_direct_8bit_ext(node)) {
    return gen_direct_8bit_ext(node, opb);
  }
  if (can_direct_8bit_ix(node)) {
    return gen_direct_8bit_ix(node, opb);
  }
  return false;
}

bool can_direct_8bit(Node *node)
{
  if (can_direct_8bit_imm(node)
  ||  can_direct_8bit_ext(node)
  ||  can_direct_8bit_ix (node)) {
    return true;
  }
  return false;
}

bool gen_direct_8bit(Node *node, char *opb)
{
  if (can_direct_8bit_imm(node)) {
    return gen_direct_8bit_imm(node, opb);
  }
  if (can_direct_8bit_ext(node)) {
    return gen_direct_8bit_ext(node, opb);
  }
  if (can_direct_8bit_ix(node)) {
    return gen_direct_8bit_ix(node, opb);
  }

  return false;
}

int gen_direct_lr_8bit(Node *node, char *opb)
{
    if (can_direct_8bit(node->rhs)){
      gen_expr(node->lhs);
      if (gen_direct_8bit(node->rhs,opb)) {
        return true;
      }
      assert(0);
    }
    if (can_direct_8bit(node->lhs)){
      gen_expr(node->rhs);
      if (gen_direct_8bit(node->lhs,opb)) {
        return true;
      }
      assert(0);
    }
    return false;
}

static bool gen_direct_imm_sub(Node *node,char *opb, char *opa, bool test)
{
  if (is_store(opb)) {
    assert(0);
  }

  if (test_addr_imm(node)) {
    switch (node->ty->kind) {
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
    case TY_ARRAY:
      if (test) return true;
      MemOperand *mem = gen_addr_imm(node);
      println("\t%s %s", opb, make_byte_operand(mem, 1));
      if (opa) {
        println("\t%s %s", opa, make_byte_operand(mem, 0));
      }
      return true;
    }
  }
  switch(node->kind){
  case ND_NUM: {
    switch (node->ty->kind) {
    case TY_BOOL:
    case TY_CHAR:
    case TY_SHORT:
    case TY_INT:
    case TY_ENUM:
    case TY_PTR:
      if (test) return true;
      if (strcmp(opb,"addb")==0 && node->val==0 ) { // subb used for compare
        return true;
      }
      if (strcmp(opb,"ldab")==0) {
        if (opa) ldd_i ((uint16_t)node->val);
        else     ldab_i((uint16_t)node->val);
      } else if (strcmp(opb,"andb")==0) {
        if (opa) and_i ((uint16_t)node->val);
        else     andb_i((uint16_t)node->val);
      } else if (strcmp(opb,"orab")==0) {
        if (opa) ora_i ((uint16_t)node->val);
        else     orab_i((uint16_t)node->val);
      } else if (strcmp(opb,"eorb")==0) {
        if (opa) eor_i ((uint16_t)node->val);
        else     eorb_i((uint16_t)node->val);
      } else if (opa && strcmp(opb,"addb")==0) {
        add_i((uint16_t)node->val);
      } else if (opa && strcmp(opb,"subb")==0) {
        sub_i((uint16_t)node->val);
      } else {
        println("\t%s #<%u", opb, (uint16_t)node->val);
        if (opa) println("\t%s #>%u", opa, (uint16_t)node->val);
      }
      return true;

    default:
      return false;
    }
  } // ND_NUM

  case ND_VAR: {

    if (is_global_array(node)) {

      if (test) return true;
      println("\t%s #<_%s",opb,node->var->name);
      if (opa) {
        println("\t%s #>_%s",opa,node->var->name);
      }

      return true;
    }

    return false;
  } // ND_VAR

  case ND_CAST: {

    if (!is_int16_or_ptr(node->ty)) return false;

    if (is_int16_or_ptr_or_array(node->lhs->ty)) {

      if (can_direct_imm(node->lhs)) {

        if (test) return true;
        gen_direct_imm(node->lhs, opb, opa);

        return true;
      }
    }

    if (is_int8(node->lhs->ty)
    &&  node->lhs->ty->is_unsigned) {

      if (can_direct_8bit_imm(node->lhs)) {

        if (test) return true;

        gen_direct_8bit_imm(node->lhs, opb);
        if (opa) {
          if (strcmp(opa,"ldaa")==0) {
            println("\tclra");
          } else {
            println("\t%s #0",opa);
          }
        }

        return true;
      }
    }

    return false;
  } // ND_CAST
  }
  return false;
}

bool can_direct_imm(Node *node)
{
  return gen_direct_imm_sub(node,NULL,NULL,true);
}

bool gen_direct_imm(Node *node,char *opb, char *opa)
{
  return gen_direct_imm_sub(node,opb,opa,false);
}

static bool gen_direct_ext_sub(Node *node,char *opb, char *opa, bool test)
{
  if (!is_int8(node->ty)
  &&  !is_int16_or_ptr(node->ty)) {
    return false;
  }
  if (is_int8(node->ty)
  &&  !node->ty->is_unsigned) {
    return false;
  }

  switch(node->kind){

  case ND_NUM:
    return false;

  case ND_VAR:
  case ND_DEREF:
  case ND_MEMBER: {
    if (!test_addr_ext(node)) {
      return false;
    }

    if (test) return true;

    MemOperand *mem = gen_addr_ext(node);
    if (is_store(opb)) {
      op_store_mem(mem, node->ty, opb, opa);
    } else {
      op_mem(mem, node->ty, opb, opa);
    }
    return true;
  }

  case ND_CAST: {

    if (!is_int16_or_ptr(node->ty)) return false;

    if (is_int16_or_ptr(node->lhs->ty)) {
      if (can_direct_ext(node->lhs)) {

        if (test) return true;

        gen_direct_ext(node->lhs, opb, opa);

        return true;
      }
    }

    if (is_int8(node->lhs->ty)
    &&  node->lhs->ty->is_unsigned) {
      if (can_direct_8bit_ext(node->lhs)) {

        if (test) return true;

        gen_direct_8bit_ext(node->lhs, opb);
        if (opa) {
          if (strcmp(opa,"ldaa")==0) {
            println("\tclra");
          } else {
            println("\t%s #0",opa);
          }
        }

        return true;
      }
    }

    if (is_int16(node->ty)
    &&  node->lhs->ty->kind == TY_LONG
    &&  is_modifiable_lvalue(node->lhs)) {
      Node *lhs = new_cast_long_to_int(node->lhs);

      if (can_direct_ext(lhs)) {

        if (test) return true;

        gen_direct_ext(lhs, opb, opa);

        return true;
      }
      return false;
    }

    return false;
  }

  }
  return false;
}

bool can_direct_ext(Node *node)
{
  return gen_direct_ext_sub(node,NULL,NULL,true);
}

bool gen_direct_ext(Node *node,char *opb, char *opa)
{
  return gen_direct_ext_sub(node,opb,opa,false);
}

bool can_direct_imm_ext(Node *node)
{
  if (can_direct_imm(node)
  ||  can_direct_ext(node)) {
    return true;
  }

  return false;
}

bool gen_direct_imm_ext(Node *node,char *opb, char *opa)
{
  if (can_direct_imm(node)) {
    return gen_direct_imm(node,opb,opa);
  }
  if (can_direct_ext(node)) {
    return gen_direct_ext(node,opb,opa);
  }

  return false;
}

bool can_direct_ix(Node *node);
bool gen_direct_ix(Node *node,char *opb, char *opa);

static bool gen_direct_ix_sub(Node *node,char *opb, char *opa, bool test)
{
  if (!is_int8(node->ty)
  &&  !is_int16_or_ptr(node->ty)) {
    return false;
  }
  if (is_int8(node->ty)
  &&  !node->ty->is_unsigned) {
    return false;
  }

  switch(node->kind){

  case ND_NUM:  return false;

  case ND_CAST: {
    if (!is_int16_or_ptr(node->ty)) return false;

    if (is_int16_or_ptr(node->lhs->ty)) {

      if (can_direct_ix(node->lhs)) {

        if (test) return true;

        gen_direct_ix(node->lhs, opb, opa);

        return true;
      }
    }

    if (is_int8(node->lhs->ty)
    &&  node->lhs->ty->is_unsigned) {

      if (can_direct_8bit_ix(node->lhs)) {

        if (test) return true;

        gen_direct_8bit_ix(node->lhs, opb);

        if (opa) {
          if (strcmp(opa,"ldaa")==0) {
            println("\tclra");
          } else {
            println("\t%s #0",opa);
          }
        }

        return true;
      }
    }
    if (is_int16(node->ty)
    &&  node->lhs->ty->kind == TY_LONG
    &&  is_modifiable_lvalue(node->lhs)) {
      Node *lhs = new_cast_long_to_int(node->lhs);

      if (can_direct_ix(lhs)) {

        if (test) return true;

        gen_direct_ix(lhs, opb, opa);

        return true;
      }
      return false;
    }
    return false;
  }

  default: {
    if (!test_addr_ix(node)) {
      return false;
    }

    if (test) return true;

    MemOperand *mem = gen_addr_ix(node);
    if (is_store(opb)) {
      op_store_mem(mem, node->ty, opb, opa);
    } else {
      op_mem(mem, node->ty, opb, opa);
    }
    return true;
  }
  }
}

bool can_direct_ix(Node *node)
{
  return gen_direct_ix_sub(node,NULL,NULL,true);
}

bool gen_direct_ix(Node *node,char *opb, char *opa)
{
  return gen_direct_ix_sub(node,opb,opa,false);
}

bool can_direct_ext_ix(Node *node)
{
  if (can_direct_ext(node)
  ||  can_direct_ix (node)) {
    return true;
  }
  return false;
}

bool gen_direct_ext_ix(Node *node,char *opb, char *opa)
{
  if (can_direct_ext(node)) {
    return gen_direct_ext(node, opb, opa);
  }
  if (can_direct_ix(node)) {
    return gen_direct_ix(node, opb, opa);
  }
  return false;
}

bool can_direct(Node *node)
{
  if (can_direct_imm_ext(node)
  ||  can_direct_ix     (node)) {
    return true;
  }
  return false;
}

bool gen_direct(Node *node,char *opb, char *opa)
{
  if (can_direct_imm_ext(node)) {
    return gen_direct_imm_ext(node,opb,opa);
  }
  if (can_direct_ix(node)) {
    return gen_direct_ix(node,opb,opa);
  }
  return false;
}

int gen_direct_lr(Node *node, char *opb, char *opa)
{
    int can_direct_lhs = can_direct(node->lhs);
    int can_direct_rhs = can_direct(node->rhs);

    if (can_direct_rhs){
      gen_expr(node->lhs);
      if (gen_direct(node->rhs,opb,opa)) {
        return true;
      }
      assert(0);
    }
    if (can_direct_lhs){

      gen_expr(node->rhs);

      if (gen_direct(node->lhs,opb,opa)) {
        return true;
      }

      assert(0);
    }
    return false;
}
