#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <fstream>
using namespace std;

int n, s;
vector<int> isFinal;
vector<vector<int>> transitions;
int fd[101][2];
vector<int> id_to_pid;

void handle_sigint(int)
{
    signal(SIGINT, SIG_IGN);
    int dupout = dup(1);

    close(1);
    dup(dupout);
    cout << "\n\t\t\t+++ Coordinator going to terminate all state processes\n";
    fflush(stdout);

    for (int i = 0; i < n; i++)
    {
        close(1);
        dup(fd[i][1]);
        cout << "Q\n";
        fflush(stdout);
    }

    for (int i = 0; i < n; i++)
        waitpid(id_to_pid[i], NULL, 0);

    close(1);
    dup(dupout);
    cout << "\t\t\t\t\t\t\t+++ Coordinator: Bye\n";
    fflush(stdout);

    exit(0);
}

void read_file(string file_name)
{
    ifstream fin(file_name);
    if (!fin)
    {
        cout << "Could not find the file!!\n";
        exit(1);
    }

    fin >> s >> n;
    isFinal.assign(n, 0);
    transitions.assign(n, vector<int>(s));

    for (int i = 0; i < n; i++)
    {
        int q;
        char type;
        fin >> q >> type;
        isFinal[q] = (type == 'F');
        for (int j = 0; j < s; j++)
            fin >> transitions[q][j];
    }
}

void user_loop()
{
    int dupin = dup(0);
    int dupout = dup(1);

    while (1)
    {
        close(0); dup(dupin);
        close(1); dup(dupout);

        string str;
        cout << "Enter next string: ";
        getline(cin, str);               

        cout << "0";
        fflush(stdout);

        close(1);
        dup(fd[0][1]);
        cout << "T\n";
        fflush(stdout);

        for (int i = 0; i <= (int)str.size(); i++)
        {
            close(0);
            dup(fd[n][0]);

            string line;
            getline(cin, line);          
            int q = stoi(line);

            char sigma = (i == str.size()) ? '#' : str[i];

            close(1);
            dup(fd[q][1]);
            cout << sigma << "\n";
            fflush(stdout);

            if (sigma == '#' || sigma < 'a' || sigma >= 'a' + s)
                break;
        }
        sleep(1);
    }
}

void state_loop(int state)
{
    close(0);
    dup(fd[state][0]);

    string line;
    getline(cin, line);
    int myFinal = stoi(line);

    vector<int> myTrans(s);
    for (int i = 0; i < s; i++)
    {
        getline(cin, line);
        myTrans[i] = stoi(line);
    }

    int dupout = dup(1);
    signal(SIGINT, SIG_IGN);

    while (1)
    {
        close(0);
        dup(fd[state][0]);

        string cmd;
        getline(cin, cmd);               

        if (cmd == "Q")
        {
            close(1);
            dup(dupout);
            cout << "\t\t\t\t\t\t++++ State " << state << " is going to quit\n";
            fflush(stdout);
            exit(0);
        }

        if (cmd != "T")
            continue;

        close(1);
        dup(fd[n][1]);
        cout << state << "\n";
        fflush(stdout);

        close(0);
        dup(fd[state][0]);

        getline(cin, line);              
        char sigma = line[0];

        if (sigma == '#')
        {
            close(1);
            dup(dupout);
            if (myFinal) cout << " ACCEPT\n";
            else cout << " REJECT\n";
            fflush(stdout);
            continue;
        }

        if (sigma < 'a' || sigma >= 'a' + s)
        {
            close(1);
            dup(dupout);
            cout << "INVALID INPUT SYMBOL: " << sigma << "\n";
            fflush(stdout);
            continue;
        }

        int next = myTrans[sigma - 'a'];

        close(1);
        dup(dupout);
        cout << " -- " << sigma << " --> " << next << " ";
        fflush(stdout);

        close(1);
        dup(fd[next][1]);
        cout << "T\n";
        fflush(stdout);
    }
}

int main(int argc, char **argv)
{
    string file_name = "dfa.txt";
    if (argc == 2)
        file_name = argv[1];

    read_file(file_name);

    for (int i = 0; i <= n; i++)
        pipe(fd[i]);

    id_to_pid.resize(n);

    for (int i = 0; i < n; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            state_loop(i);
            exit(0);
        }
        else{
            id_to_pid[i] = pid;
            #ifdef _VERBOSE
            if (isFinal[i])
                cout << "\t\t\t\t\t\t    +++ Final state " << i << " created\n";
            else
                cout << "\t\t\t\t\t\t+++ Non-final state " << i << " created\n";
            fflush(stdout);
            #endif
        }
    }
    #ifdef _VERBOSE
    cout << "\t\t\t\t+++ Coordinator: " << n << " state processes are created\n";
    cout << "\t\t\t\t\t   +++ Coordinator: Going to user loop\n";
    fflush(stdout);
    #endif
    sleep(1);
    int dupout = dup(1);
    for (int i = 0; i < n; i++)
    {
        close(1);
        dup(fd[i][1]);

        cout << isFinal[i] << "\n";
        for (int j = 0; j < s; j++)
            cout << transitions[i][j] << "\n";
        fflush(stdout);
    }

    signal(SIGINT, handle_sigint);
    close(1);
    dup(dupout);

    user_loop();
}
