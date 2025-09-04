
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Isrc
OBJDIR := build
BINDIR := bin
OBJS := $(OBJDIR)/main.o $(OBJDIR)/lexer.o $(OBJDIR)/parser.o $(OBJDIR)/vm.o $(OBJDIR)/util.o

.PHONY: all clean dirs

all: dirs $(BINDIR)/tinyc

dirs:
	mkdir -p $(OBJDIR) $(BINDIR)

$(BINDIR)/tinyc: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJDIR)/%.o: src/%.c src/%.h | dirs
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/main.o: src/main.c src/lexer.h src/parser.h src/vm.h src/util.h | dirs
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(BINDIR)
