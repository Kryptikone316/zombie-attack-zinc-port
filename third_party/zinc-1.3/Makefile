
srcdir = .

CC = gcc
CFLAGS = -O2 -fomit-frame-pointer
LFLAGS = -s
ZC = $(srcdir)/bootstrap/zc

all: zc

boot:
	(cd $(srcdir)/bootstrap && make)

zc: boot objs 
	@echo main.zc
	@$(ZC) -I $(srcdir)/lib -o zc.c $(srcdir)/src/main.zc
	@echo zc.c
	@$(CC) $(CFLAGS) -c zc.c -o zc.o
	@echo Linking...
	@$(CC) $(LFLAGS) zc.o io.o -o zc

objs: io.o 

io.o: $(srcdir)/lib/libc/io.c
	@echo io.c
	@$(CC) $(CFLAGS) -c $(srcdir)/lib/libc/io.c -o io.o

clean: 
	rm -f zc *.o zc.c bootstrap/zc bootstrap/*.o

