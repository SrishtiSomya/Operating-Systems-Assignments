compile:
	gcc -Wall -pthread -o manager manager.c

run1: compile
	./manager 5 15 25

run2: compile
	./manager 8 16 32

clean:
	rm -f manager

.PHONY: compile run1 run2 clean
