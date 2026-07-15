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

int *MB, *MP;
int n_players, write_fd;

void print_board(int *MB, int *MP, int n_players);

void sigusr1(int sig) {
    print_board(MB, MP, n_players);

    int dupout = dup(1);
    close(1);
    dup(write_fd);

    cout << "ACK" << endl;
    cout.flush();

    close(1);
    dup(dupout);
}


void print_board(int *MB, int *MP, int n_players) {
    cout << "\033[H\033[J";

    for (int i = 0; i < n_players; i++) {
        if (MP[i] == 100) {
            char name = 'A' + i;
            cout << name << " ";
        }
    }
    cout << "\n";

    for (int row = 10; row >= 1; row--) {
        for (int i = 0; i < 10; i++) {
          cout << "+---";
        }
        cout << "+" << endl;

        int start = (row - 1) * 10 + 1;
        int end   = row * 10;

        if (row % 2) {
            for (int c = start; c <= end; c++) {
                string players = "";
                for (int p = 0; p < n_players; p++) {
                    if (MP[p] == c) {
                        players += char('A' + p);
                    }
                }
                if(c == 100) players = "";
                if (!players.empty())
                    cout << "|" << setw(3) << players;
                else
                    cout << "|" << setw(3) << c;
            }
        } else {
            for (int c = end; c >= start; c--) {
                string players = "";
                for (int p = 0; p < n_players; p++) {
                    if (MP[p] == c) {
                        players += char('A' + p);
                    }
                }
                if(c == 100) players = "";
                if (!players.empty())
                    cout << "|" << setw(3) << players;
                else
                    cout << "|" << setw(3) << c;
            }
        }
        cout << "|";

        cout << "   ";
        for (int c = start; c <= end; c++) {
            if (MB[c] != 0) {
                int to = c + MB[c];
                if (MB[c] < 0)
                    cout << "S(" << c << " -> " << to << ") ";
                else
                    cout << "L(" << c << " -> " << to << ") ";
            }
        }
        cout << "\n";
    }

    for (int i = 0; i < 10; i++) {
    cout << "+---";
    }
    cout << "+\n";
 
    for (int i = 0; i < n_players; i++) {
        if (MP[i] == 0) {
            char name = 'A' + i;
            cout << name << " ";
        }
    }
    cout << "\n";

    cout.flush();
}


int main(int argc, char **argv){
    signal(SIGUSR2, SIG_DFL);
    printf("Board has entered into the game.!!\n");
    if(argc != 3){
        printf("The number of arguments is a mis-match!!");
        exit(1);
    }

    n_players = atoi(argv[1]);
    write_fd = atoi(argv[2]);

    key_t key_MB = ftok("ludo.txt", 65);
    key_t key_MP = ftok("ludo.txt", 75);

    int shmid_MB = shmget(key_MB, 101 * sizeof(int), 0666);
    int shmid_MP = shmget(key_MP, (n_players + 1) * sizeof(int), 0666);

    if (shmid_MB < 0 || shmid_MP < 0) {
      perror("shmget failed");
      exit(1);
    }

    MB = (int*) shmat(shmid_MB, NULL, SHM_RDONLY);
    MP = (int*) shmat(shmid_MP, NULL, SHM_RDONLY);

    
    
    int dupout = dup(1);
    close(1);
    dup(write_fd);
    
    pid_t bp_pid = getpid();
    cout << bp_pid << endl;
    cout.flush();

    sleep(1);

    close(1);
    dup(dupout);
    
    print_board(MB, MP, n_players);

    close(1);
    dup(write_fd);
    cout << "ACK" << endl;
    cout.flush();
    close(1);
    dup(dupout);
    signal(SIGUSR1, sigusr1);
    
    while(true) pause();

    shmdt(MB);
    shmdt(MP);

    return 0;
}
