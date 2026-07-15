all: manager demon nomad

compile: manager.c cond.c
	gcc -o manager manager.c
	gcc -o demon demon.c
	gcc -o nomad nomad.c

manage: manager
	./manager

demorun:
	./demon 4 &
	./nomad 5

clean:
	rm -f manager demon nomad
