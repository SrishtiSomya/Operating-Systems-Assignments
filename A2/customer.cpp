#include <bits/stdc++.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

using namespace std;

int bookingCount = 0;     // number of bookings done
int myId;                 // customer ID
bool awaitingResponse = false;   // waiting for agent reply

void onSigUsr1(int) {
    // booking success
    if (awaitingResponse) {
        cout << string(10, ' ') << "Customer   " << myId
             << ": Booking " << bookingCount << " successful\n\n";

        awaitingResponse = false;
        kill(getppid(), SIGUSR1);
        return;
    }

    // leave condition
    if (bookingCount >= 2 || (bookingCount == 1 && rand() % 2)) {
        cout << string(10, ' ') << "Customer   " << myId
             << " leaves the booking system\n\n";

        kill(getppid(), SIGUSR2);
        exit(0);
    }

    // send new request
    int requestedTickets = rand() % 4 + 1;
    ofstream outFile("request.txt");
    outFile << myId << " " << requestedTickets << "\n";
    outFile.close();

    cout << string(10, ' ') << "Customer   " << myId
         << ": Request for " << requestedTickets << " tickets\n";

    bookingCount++;
    awaitingResponse = true;
    kill(getppid(), SIGUSR1);
}

void onSigUsr2(int) {
    cout << string(10, ' ') << "Customer   " << myId
         << ": Booking " << bookingCount << " failed\n\n";

    awaitingResponse = false;
    kill(getppid(), SIGUSR1);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "More number of arguments needed!!";
        return 1;
    }

    myId = stoi(argv[1]);
    srand(getpid());

    signal(SIGUSR1, onSigUsr1);
    signal(SIGUSR2, onSigUsr2);

    while (true) pause();
    return 0;
}
