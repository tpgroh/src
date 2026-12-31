include ../makefile.exp

.if exists(${.CURDIR}/makefile.inc)
sinclude ${.CURDIR}/makefile.inc
.endif

.if exists(${.CURDIR}/makefile.exp)
sinclude ${.CURDIR}/makefile.exp
.endif

include subdir.mk
include lib.mk
include prog.mk
include deps.mk


.MAIN:	all

pre-all:	_SUBDIRSUSE
pre-clean:	_SUBDIRSUSE

all:	pre-all .WAIT ${_ALL}
clean:	pre-clean .WAIT ${_CLEAN}
cleandir:	${_CLEAN}

.PHONY:	all clean cleandir