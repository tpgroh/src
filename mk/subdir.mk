_SUBDIRSUSE: .USE
.if defined(SUBDIRS)
	@for dir in ${SUBDIRS}; do \
		set -e; if test -d ${.CURDIR}/$${dir}; then \
			echo "===> ${.CURDIR}/$${dir}"; \
			${MAKE} -C ${.CURDIR}/$${dir} \
				${MAKE_FLAGS} \
				${.TARGET:S/^pre-//}; \
			echo "<=== ${.CURDIR}/$${dir}"; \
		fi; \
	done
.endif
