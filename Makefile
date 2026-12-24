.PHONY: all lr1 lr2 test sanitize clean run run-lr1 run-lr2 gui bench bench-quick plot

all: lr1 lr2

lr1 lr2:
	$(MAKE) -C $@

test sanitize clean:
	$(MAKE) -C lr1 $@
	$(MAKE) -C lr2 $@

bench bench-quick plot:
	$(MAKE) -C lr1 $@

run run-lr1:
	$(MAKE) -C lr1 run

run-lr2:
	$(MAKE) -C lr2 run

gui:
	$(MAKE) -C lr2 gui
