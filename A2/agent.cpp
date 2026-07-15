#include <bits/stdc++.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

using namespace std;

int activeCustomerId;
int ticketsLeft;
queue<int> customerQueue;
bool awaitingConfirmation = false;
unordered_map<int, pid_t> idToPid;

void printStatus() {
    cout << "Agent: Queue = ( ";
    queue<int> tmp = customerQueue;
    while (!tmp.empty()) {
        cout << tmp.front() << " ";
        tmp.pop();
    }
    cout << ") Available = " << ticketsLeft << "\n";
}

void agentSignalHandler(int sig) {

    if (sig == SIGUSR1 && awaitingConfirmation) {
        awaitingConfirmation = false;
        printStatus();

        if (!customerQueue.empty()) {
            activeCustomerId = customerQueue.front();
            customerQueue.pop();
            kill(idToPid[activeCustomerId], SIGUSR1);
        } else {
            cout << "Agent: Booking session over (no more customers available)\n";
            exit(0);
        }
        return;
    }

    if (sig == SIGUSR2) {
        waitpid(idToPid[activeCustomerId], nullptr, 0);

        if (customerQueue.empty()) {
            cout << "Agent: Booking session over (no more customers available)\n";
            exit(0);
        }

        printStatus();
        activeCustomerId = customerQueue.front();
        customerQueue.pop();
        kill(idToPid[activeCustomerId], SIGUSR1);
        return;
    }

    if (sig == SIGUSR1 && !awaitingConfirmation) {
        ifstream in("request.txt");
        if (!in.is_open()) return;

        int cid, req;
        in >> cid >> req;
        in.close();

        activeCustomerId = cid;

        if (req <= ticketsLeft) {
            ticketsLeft -= req;
            kill(idToPid[cid], SIGUSR1);
        } else {
            kill(idToPid[cid], SIGUSR2);
        }

        customerQueue.push(cid);

        if (ticketsLeft == 0) {
            cout << "Agent terminates customers";
            queue<int> rem = customerQueue;
            while (!rem.empty()) {
                int x = rem.front();
                rem.pop();
                cout << " " << x;
                kill(idToPid[x], SIGKILL);
            }
            cout << "\n\n";
            cout << "Agent: Booking session over (no more tickets available)\n";

            while (!customerQueue.empty()) {
                wait(nullptr);
                customerQueue.pop();
            }
            exit(0);
        }

        awaitingConfirmation = true;
        return;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "More number of arguments needed!!";
        return 1;
    }

    ticketsLeft = stoi(argv[1]);
    int customerCount = stoi(argv[2]);

    vector<int> ids(customerCount);
    for (int i = 0; i < customerCount; i++)
        ids[i] = i + 1;

    mt19937 rng(getpid());
    shuffle(ids.begin(), ids.end(), rng);

    for (int x : ids)
        customerQueue.push(x);

    for (int cid : ids) {
        pid_t pid = fork();
        if (pid == 0) {
            execlp("./customer", "customer",
                   to_string(cid).c_str(), nullptr);
        } else {
            idToPid[cid] = pid;
        }
    }

    sleep(1);

    signal(SIGUSR1, agentSignalHandler);
    signal(SIGUSR2, agentSignalHandler);

    printStatus();

    if (!customerQueue.empty()) {
        activeCustomerId = customerQueue.front();
        customerQueue.pop();
        kill(idToPid[activeCustomerId], SIGUSR1);
    }

    while (true) pause();
    return 0;
}
