PROGS+=	ciri #ciriui
SRCS_ciri=	main.c modules.c circuit.c parse.c vendor.c
#SRCS_ciriui=	modules.c ui.c vendor.c circuit.c

CFLAGS+=	-I /usr/X11R6/include -I /usr/local/include
LDFLAGS+=	-L /usr/X11R6/lib -L /usr/local/lib -lglfw -lGL -lm

vendor.o:
	${CC} ${CFLAGS} -w -c ${.IMPSRC}

.include <all.mk>
