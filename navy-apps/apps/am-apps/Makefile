include $(NAVY_HOME)/Makefile.check

APPS = coremark dhrystone hello microbench slider typing litenes
ifneq ($(wildcard $(AM_HOME)/apps/../../oslab0-collection/Makefile),)
APPS += ../../oslab0-collection
endif

APPS_ALL = $(addprefix $(AM_HOME)/apps/, $(APPS)) $(addprefix $(AM_HOME)/tests/, $(TESTS))

install: $(APPS_ALL)

.PHONY: $(APPS_ALL) clean

$(APPS_ALL): %:
	-$(MAKE) -C $@ ARCH=$(ISA)-navy

clean:
	$(foreach app, $(APPS_ALL), $(MAKE) -C $(app) ARCH=$(ISA)-navy clean ;)
