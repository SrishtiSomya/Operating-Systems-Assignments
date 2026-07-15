#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <cstdlib>
#include <fstream>
#include <ctime>
#include <signal.h>

using namespace std;

int next_player, bp_pid, n_players;
int player_id = -1;
vector<int> players_pids;
map<int, int> id_to_pid;
int *MB, *MP;
 
int make_move();
void sigusr1_child(int sig){
    int pos = make_move();

    kill(bp_pid, SIGUSR1);

    if (pos == 100) {
        exit(0);
    }
    return;
}

void sigusr1_parent(int sig){
    int count = 0;

    while (count < n_players) {
        if (MP[next_player] != 100)
            break;
        next_player = (next_player + 1) % n_players;
        count++;
    }

    int next_pid = players_pids[next_player];
    kill(next_pid, SIGUSR1);

    next_player = (next_player + 1) % n_players;
}

void sigusr2_child(int sig){
    cout << "Player " << (char)('A' + player_id) << " exited. " << endl; 
    exit(0);
}

void sigint(int sig){
    cout << "Terminating all players...\n";

    for(int pid: players_pids){
        kill(pid, SIGUSR2);
    }

    for(int pid: players_pids){
        waitpid(pid, NULL, 0);
    }
    return;
}


int make_move() {
    int p = player_id;
    char player = 'A' + p;
    int pos = MP[p];
    
    cout << "Player " << player << " at " << pos << ": ";
    if (pos == 100) return pos;

    int m = 0;
    string s = "";
    while (true) {
        int d1 = rand() % 6 + 1;
        int count = 0;

        if (d1 != 6) {
            m = d1;
            s += to_string(d1);
            s += " + ";
            break;
        }
        count++;
        int d2 = rand() % 6 + 1;

        if (d2 != 6) {
            m = d1 + d2;
            s += to_string(6);
            s += " + ";
            s += to_string(d2);
            s += " + ";
            break;
        }
        count++;
        
        int d3 = rand() % 6 + 1;
        
        if (d3 != 6) {
            m = d1 + d2 + d3;
            s += "6 + 6 + ";
            s += to_string(d3);
            s += " + ";
            count++;
            break;
        }
        
        s += "6 + 6 + 6 X";
        // triple 6 → cancel and retry
    }

    s[s.size() - 2] = ' ';
    cout << s << endl;
    int nextpos = pos + m;

    if (nextpos > 100) {
        cout << "Move not permitted (cannot go beyond 100)" << "\n";
        cout << string(40, '*') << endl;
        return pos;
    }

    while (nextpos >= 1 && nextpos <= 100 && MB[nextpos] != 0) {
        if(MB[nextpos] > 0){
            cout << "Ladder at cell " << nextpos << ". Jump to " << MB[nextpos] + nextpos << endl;
        }
        else{
            cout << "Snake at cell " << nextpos << ". Jump to " << MB[nextpos] + nextpos << endl;
        }
        nextpos += MB[nextpos];
    }

    if (nextpos > 100) {
        cout << "Move not permitted (cannot go beyond 100)" << endl;
        cout << string(40, '*') << endl;
        return pos;
    }

    for (int i = 0; i < n_players; i++) {
        if (i != p && MP[i] == nextpos && nextpos != 100) {
            char occ = 'A' + i;
            cout << "Move not permitted (cell already occupied by " << occ <<  " )" << endl;
            cout << string(40, '*') << endl;
            return pos;
        }
    }


    MP[p] = nextpos;
    
    if (nextpos == 100) {
        MP[n_players]--;
        cout << "Player " << player << " exited with rank = " << n_players - MP[n_players] << endl;
    }
    else{
        cout << "Player " << player << " moves to cell " << nextpos  << endl;
    }
 
    cout << string(40, '*') << endl;
    return nextpos;
}

int main(int argc, char **argv){
    printf("Players have entered into the game.!!\n");
    int write_fd;
    if(argc == 4){
       n_players = atoi(argv[1]);
       write_fd = atoi(argv[2]);
       bp_pid = atoi(argv[3]);
    }
    else{
        printf("The number of arguments is a mis-match!!");
        exit(1);
    } 
    key_t key_MB = ftok("ludo.txt", 65);
    key_t key_MP = ftok("ludo.txt", 75);

    int shmid_MB = shmget(key_MB, 101 * sizeof(int), 0666);
    int shmid_MP = shmget(key_MP, (n_players + 1) * sizeof(int), 0666);

    if (shmid_MB < 0 || shmid_MP < 0) {
      perror("shmget failed");
      exit(1);
    }

    MB = (int*) shmat(shmid_MB, NULL, SHM_RDONLY);
    MP = (int*) shmat(shmid_MP, NULL, 0);

    int pp_pid = getpid();

    int dupout = dup(1);
    close(1);
    dup(write_fd);

    cout << pp_pid << endl;
    cout.flush();

    close(1);
    dup(dupout);
    
    signal(SIGUSR1, sigusr1_parent);
    next_player = 0;
    
    for(int i = 0; i < n_players; i++){
        if(getpid() == pp_pid) {
            pid_t p_pid = fork();
            if(p_pid == 0){
                player_id = i;
                srand(time(NULL) ^ getpid());
                signal(SIGUSR1, sigusr1_child);
                signal(SIGUSR2, sigusr2_child);
                cout << "Player " << char('A'+i) << " has entered into the game." << endl;
                while (true) pause();
                exit(0);
            }
            else{
                 signal(SIGINT, sigint);
                 players_pids.push_back(p_pid);
                 id_to_pid[i] = p_pid;
            }
        }
    }

    sleep(1);
    while(1) pause();

    shmdt(MB);
    shmdt(MP);

    return 0;
}