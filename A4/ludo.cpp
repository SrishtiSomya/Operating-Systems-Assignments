#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <cstdlib>
#include <fstream>
#include <signal.h>

using namespace std;

void fillMB(int *MB)
{
    ifstream file("ludo.txt");
    if (!file)
    {
        cout << "File Not Found" << endl;
        exit(0);
    }
    char type;
    int start, end;
    while (file >> type)
    {
        if (type == 'E')
        {
            break;
        }
        else
        {
            file >> start >> end;
            MB[start] = end - start;
        }
    }
    file.close();
    return;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        printf("The number of arguments is a mis-match!!");
        exit(1);
    }

    int n_players = atoi(argv[1]);

    key_t key_MB = ftok("ludo.txt", 65);
    key_t key_MP = ftok("ludo.txt", 75);

    int shmid_MB = shmget(key_MB, 101 * sizeof(int), IPC_CREAT | IPC_EXCL | 0666);
    int shmid_MP = shmget(key_MP, (n_players + 1) * sizeof(int), IPC_CREAT | IPC_EXCL | 0666);

    if (shmid_MB < 0 || shmid_MP < 0)
    {
        perror("shmget failed");
        exit(1);
    }

    int *MB = (int *)shmat(shmid_MB, NULL, 0);
    int *MP = (int *)shmat(shmid_MP, NULL, 0);

    for (int i = 0; i <= 100; i++)
        MB[i] = 0;
    for (int i = 0; i < n_players; i++)
        MP[i] = 0;
    MP[n_players] = n_players;
    fillMB(MB);
    int fd[2];
    pipe(fd);
    printf("Let the game beginnn !!\n");
    pid_t bpid, ppid;
    bpid = fork();
    if (bpid == 0)
    {
        string fd_str = to_string(fd[1]);
        execlp("xterm", "xterm","-T","Board", "-fs", "10", "-geometry", "80x30+1700+100", "-bg", "#003200", "-e", "./board", argv[1], fd_str.c_str(), NULL);
        perror("execlp failed");
        exit(1);
    }
    /* Because of execlp the child process has been now replaced. This part of code is being run by the parent process only. */
    int dupin = dup(0);
    close(0);
    dup(fd[0]);
    int bp_pid;
    cin >> bp_pid;
    close(0);
    dup(dupin);

    ppid = fork();
    if (ppid == 0)
    {
        string fd_str = to_string(fd[1]);
        string bp_pid_str = to_string(bp_pid);
        execlp("xterm", "xterm", "-T", "Players", "-fs", "10", "-geometry", "60x20+1700+1000", "-bg", "#333333", "-e", "./players", argv[1], fd_str.c_str(), bp_pid_str.c_str(), NULL);
        perror("execlp failed");
        exit(1);
    }
    close(0);
    dup(fd[0]);
    int pp_pid;
    cin >> pp_pid;
    close(0);
    dup(dupin);
 
    close(0);
    dup(fd[0]);
    string ack;
    cin >> ack;
    cout << "Initialization complete\n";
    close(0);
    dup(dupin);
 
 
int delay_ms = 0;
bool autoplay = false;
string cmd;
int quitted = 0;
while (MP[n_players] > 0) {

    if (!autoplay) {
        cout << "-> ";
        cin >> cmd;

        if (cmd == "next") {
            // single move
        }
        else if (cmd == "quit") {
            quitted = 1;
            break;
        }
        else if (cmd == "delay") {
            cin >> delay_ms;
            cout << "Delay set to " << delay_ms << " ms\n";
            continue;
        }
        else if (cmd == "autoplay") {
            autoplay = true;
            cout << "Autoplay started\n";
        }
        else {
            cout << "Unknown command\n";
            continue;
        }
    }
    else {
        usleep(delay_ms * 1000);
    }
    if(!quitted) kill(pp_pid, SIGUSR1);
    close(0);
    dup(fd[0]);
    cin >> ack;
    close(0);
    dup(dupin);
}
 
kill(pp_pid, SIGINT);

cout << "Hit return to end the game...";
cin.ignore();
cin.get();


kill(pp_pid, SIGUSR2);
waitpid(ppid, NULL, 0);
 
kill(bp_pid, SIGUSR2);
waitpid(bpid, NULL, 0);

shmdt(MB);
shmdt(MP);

 
shmctl(shmid_MB, IPC_RMID, NULL);
shmctl(shmid_MP, IPC_RMID, NULL);


  return 0;
}


 