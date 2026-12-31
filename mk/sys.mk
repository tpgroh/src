.SUFFIXES: .o .c .a .h

_SRCDIR:=	${HOME}/src

RM?=		rm -f
MKDIR?=		mkdir
LN?=		ln -s
PKG_CONFIG=	pkg-config

AR?=            ar
RANLIB?=        ranlib

CC?=		cc
CFLAGS?=	-I ${_SRCDIR} -Wall
COMPILE.c?=	${CC} ${CFLAGS} -c
LINK.c?=	${CC} ${CFLAGS} ${LDFLAGS}

LD?=		ld
LDFLAGS?=	

.if defined(DEBUG) || !defined(NDEBUG)
CFLAGS+=	-g -O0 -Werror -DDEBUG
.else
CFLAGS+=	-O2 -DNDEBUG
.endif

# C
.c:
	${LINK.c} ${LDLIBS} -o ${.TARGET} ${.IMPSRC}

.c.o:
	${COMPILE.c} ${.IMPSRC}
