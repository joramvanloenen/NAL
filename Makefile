GBDK ?= /opt/gbdk
LCC = $(GBDK)/bin/lcc

all: NAL.gb

NAL.gb: src/main.c
	$(LCC) -o $@ $<

clean:
	rm -f NAL.gb
