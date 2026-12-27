#
#  Math library
#
all: libm.a

OBJ =	__float.o __floatlib.o __floatconst.o \
	__floorf.o __ceilf.o __truncf.o __roundf.o \
	__fmaxf.o __fmodf.o __modff.o __isintf.o \
	__ilogbf.o __frexpf.o __ldexpf.o \
	__sqrtf.o \
	sincosf.o \
	atanf.o atan2f.o asincosf.o \
	explogf.o powf.o log10f.o \
	__copysignf.o __nearbyintf.o __nextafterf.o \
	__fracmask.o __get_lexp_sign.o \
	__polyf.o __cordic.o \
	__rem_pio2f.o __reduce_pio2f.o

.s.o:
	as6800 $<

.c.o:
	../chibicc -O2 -B../ -I../include -c $<

sincosf.o atanf.o asincosf.o explogf.o: cordic.h

libm.a: $(OBJ)
	rm -f libm.a
	ar qc libm.a `lorder6800 $(OBJ) | tsort`

clean:
	rm -f *.o *.a *~ makeops libm.a
