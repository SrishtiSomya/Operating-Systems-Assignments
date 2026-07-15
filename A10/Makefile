all: diskmanager foosh

compile: all

diskmanager: diskmanager.c header.h
	gcc -Wall -o diskmanager diskmanager.c

foosh: foosh.c diskutils.c header.h
	gcc -Wall -o foosh foosh.c

clean:
	rm -f diskmanager foosh *.o
