CFLAGS+=	-MD -MP
DFLAGS+=	-MD -MP

.if defined(_DEPS) && !empty(_DEPS)
.   if !make(clean)
.       for d in ${_DEPS}
            sinclude $d
.       endfor
.   endif
.endif
