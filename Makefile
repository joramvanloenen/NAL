GBDK ?= /opt/gbdk
LCC = $(GBDK)/bin/lcc

all: YIPP_AfterDark.gb

YIPP_AfterDark.gb: src/main.c src/office.h
	$(LCC) -o $@ src/main.c

NAL.gb: src/lab.c
	$(LCC) -o $@ $<

clean:
	rm -f NAL.gb YIPP_AfterDark.gb
