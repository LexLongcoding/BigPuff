all: dgl
	$(MAKE) -C plugin vst3
	$(MAKE) -C standalone
dgl:
	$(MAKE) -C dpf/dgl opengl
clean:
	rm -rf bin build dpf/build
.PHONY: all dgl clean
