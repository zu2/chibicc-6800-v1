#!/bin/sh
set -eu

check() {
  if msg=$(printf '%s\n' "$1" | ../chibicc -x c -S -o /dev/null - 2>&1); then
    echo "invalid initializer accepted: $1" >&2
    exit 1
  fi
  if ! printf '%s\n' "$msg" | grep -Fq "$2"; then
    printf '%s\n' "$msg" >&2
    exit 1
  fi
}

check 'int f(void); int a[1] = {[0] = f(), [0] = 0};' \
      'not a compile-time constant'
check 'void f(void); int main(void) { int a[1] = {[0] = f(), [0] = 0}; }' \
      'assignment from a void value'
check 'struct S { int x; }; struct T { int x; }; int main(void) {
  struct T t; struct S a[1] = {[0] = t, [0] = {0}}; }' \
      'incompatible struct or union assignment'
