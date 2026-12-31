.if defined(PROGS)
.for p in ${PROGS}
SRCS_$p?=	$p.c
OBJS_$p=	${SRCS_$p:.c=.o}
DPADD_$p?=	${DPADD}

$p:	${OBJS_$p} ${DPADD_$p}
	${CC} -o ${.TARGET} ${CFALGS} ${LDFLAGS} ${.ALLSRC}

clean_$p:
	${RM} ${OBJS_$p}
	${RM} ${OBJS_$p:.o=.d}
	${RM} $p

_ALL+=		$p
_CLEAN+=	clean_$p
_DEPS+=		${OBJS_$p:.o=.d}
.endfor
.endif
