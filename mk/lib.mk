.if defined(LIBS)
.for l in ${LIBS}
SRCS_$l?=	$l.c
OBJS_$l=	${SRCS_$l:.c=.o}

lib$l.a:	${OBJS_$l}
	${AR} rcu ${.TARGET} ${.ALLSRC}
	${RANLIB} ${.TARGET}

clean_$l:
	${RM} ${OBJS_$l}
	${RM} ${OBJS_$l:.o=.d}
	${RM} lib$l.a

_ALL+=		lib$l.a
_CLEAN+=	clean_$l
_DEPS+=		${OBJS_$l:.o=.d}
.endfor
.endif
