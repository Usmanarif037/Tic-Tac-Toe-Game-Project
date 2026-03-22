#include <iostream>
#include <winsock2.h>
#include <thread>
#include <limits>
#include <string>
#include <ctime>
#pragma comment(lib,"ws2_32.lib")
using namespace std;

SOCKET sock;
bool multiplayer = false;
bool running = true;
bool myTurn = false;

char board[9] = { '1','2','3','4','5','6','7','8','9' };

void resetBoard() {
    for (int i = 0; i < 9; i++) board[i] = '1' + i;
}

void showBoard() {
    system("cls");
    cout << "======= TIC TAC TOE =======\n\n";
    cout << board[0] << " | " << board[1] << " | " << board[2] << endl;
    cout << "--+---+--\n";
    cout << board[3] << " | " << board[4] << " | " << board[5] << endl;
    cout << "--+---+--\n";
    cout << board[6] << " | " << board[7] << " | " << board[8] << endl;

    if (multiplayer)
        cout << "\nType message anytime and press ENTER to chat\n";
}

bool validMove(int pos) {
    return pos >= 0 && pos < 9 && board[pos] != 'X' && board[pos] != 'O';
}

bool checkWin(char p) {
    int w[8][3] = {
        {0,1,2},{3,4,5},{6,7,8},
        {0,3,6},{1,4,7},{2,5,8},
        {0,4,8},{2,4,6}
    };
    for (int i = 0; i < 8; i++)
        if (board[w[i][0]] == p && board[w[i][1]] == p && board[w[i][2]] == p)
            return true;
    return false;
}

bool draw() {
    for (int i = 0; i < 9; i++)
        if (board[i] != 'X' && board[i] != 'O') return false;
    return true;
}

/* ---------------- AI ---------------- */

int minimax(bool ai) {
    if (checkWin('O')) return 10;
    if (checkWin('X')) return -10;
    if (draw()) return 0;

    if (ai) {
        int best = -1000;
        for (int i = 0; i < 9; i++) {
            if (validMove(i)) {
                board[i] = 'O';
                best = max(best, minimax(false));
                board[i] = '1' + i;
            }
        }
        return best;
    }
    else {
        int best = 1000;
        for (int i = 0; i < 9; i++) {
            if (validMove(i)) {
                board[i] = 'X';
                best = min(best, minimax(true));
                board[i] = '1' + i;
            }
        }
        return best;
    }
}

void aiMove() {
    int best = -1000, move = -1;
    for (int i = 0; i < 9; i++) {
        if (validMove(i)) {
            board[i] = 'O';
            int score = minimax(false);
            board[i] = '1' + i;
            if (score > best) { best = score; move = i; }
        }
    }
    if (move != -1) board[move] = 'O';
}

/* ------------- NETWORK RECEIVE ------------- */

void receiveThread() {
    char buffer[1024];
    while (running) {
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) { running = false; break; }

        buffer[bytes] = '\0';

        if (buffer[0] == 'M') {
            int pos = buffer[1] - '0';
            board[pos] = 'O';
            myTurn = true;
            showBoard();
            cout << "\nOpponent played " << pos + 1 << "\n";
        }
        else if (buffer[0] == 'C') {
            cout << "\nFriend: " << (buffer + 1) << endl;
        }
    }
}

/* ------------- CHAT THREAD ------------- */

void chatThread() {
    string msg;
    while (running) {
        getline(cin, msg);
        if (!running) break;
        if (msg.empty()) continue;
        string data = "C" + msg;
        send(sock, data.c_str(), (int)data.size(), 0);
    }
}

/* ------------- MULTIPLAYER GAME ------------- */

void multiplayerGame() {
    resetBoard();
    thread r(receiveThread);
    thread c(chatThread);

    while (running) {
        showBoard();

        if (myTurn) {
            int move;
            cout << "Your move (1-9): ";
            cin >> move;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }

            move--;

            if (!validMove(move)) {
                cout << "Invalid move!\n";
                continue;
            }

            board[move] = 'X';
            char data[3] = { 'M', (char)(move + '0'), '\0' };
            send(sock, data, sizeof(data), 0);

            if (checkWin('X')) { showBoard(); cout << "You Win!\n"; running = false; }
            else if (draw()) { showBoard(); cout << "Draw!\n"; running = false; }

            myTurn = false;
        }
    }

    if (r.joinable()) r.join();
    if (c.joinable()) c.join();
}

/* ------------- OFFLINE GAME ------------- */

void offlineGame() {
    resetBoard();

    while (true) {
        showBoard();

        int move;
        cout << "Your move (1-9): ";
        cin >> move;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        move--;
        if (!validMove(move)) { cout << "Invalid!\n"; continue; }

        board[move] = 'X';

        if (checkWin('X')) { showBoard(); cout << "You Win!\n"; break; }
        if (draw()) { showBoard(); cout << "Draw!\n"; break; }

        aiMove();

        if (checkWin('O')) { showBoard(); cout << "Computer Wins!\n"; break; }
        if (draw()) { showBoard(); cout << "Draw!\n"; break; }
    }
}

/* ------------- MAIN MENU ------------- */

int main() {
    cout << "1. Host Game\n2. Join Game\n3. Play Offline vs AI\nChoice: ";
    int choice; cin >> choice; cin.ignore();

    if (choice == 3) {
        offlineGame();
        return 0;
    }

    multiplayer = true;

    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);

    if (choice == 1) {
        SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(54000);
        addr.sin_addr.s_addr = INADDR_ANY;

        bind(server, (sockaddr*)&addr, sizeof(addr));
        listen(server, 1);
        cout << "Waiting for player...\n";

        sock = accept(server, NULL, NULL);
        myTurn = true;
        closesocket(server);
    }
    else {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(54000);

        string ip;
        cout << "Enter host IP: ";
        getline(cin, ip);

        addr.sin_addr.s_addr = inet_addr(ip.c_str());

        if (connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
            cout << "Connection failed\n";
            return 0;
        }

        myTurn = false;
    }

    multiplayerGame();

    closesocket(sock);
    WSACleanup();
    return 0;
}
