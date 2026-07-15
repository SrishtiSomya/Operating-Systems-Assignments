compile: manager.c timer.c launcher.c process.c queue.c sem_utils.c
	gcc -Wall -o manager manager.c queue.c sem_utils.c
	gcc -Wall -o timer timer.c sem_utils.c
	gcc -Wall -o launcher launcher.c queue.c sem_utils.c
	gcc -Wall -o process process.c queue.c sem_utils.c

run: compile
	./manager &
	sleep 1
	./timer &
	sleep 1
	./launcher

clean:
	rm -f manager timer launcher process

#sem_utils and queue do not generate any executable file.