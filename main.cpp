#include <Windows.h>
#include <climits>
#include <conio.h>
#include <cstdlib>
#include <errhandlingapi.h>
#include <handleapi.h>
#include <iostream>
#include <minwindef.h>
#include <processthreadsapi.h>
#include <synchapi.h>
#include <sys/stat.h>
#include <winbase.h>
#include <winerror.h>
using namespace std;
#include <string>
#include <fstream>

struct BankAccount{
    int accountNumber;
    int balance;
};
BankAccount Account;
const char MUTEX_NAME[256] = "Local\\%zakharov%Mutex";
HANDLE hMutex;

bool LoadAccount(){
    ifstream file("account.bin", ios::binary);
    if (!file.is_open()){
        cout << "\n\nLoad account error;\n\n";
        return false;
    }

    file.read(reinterpret_cast<char*>(&Account), sizeof(Account));
    file.close();

    return true;
}
bool SaveAccount(){
    ofstream file("account.bin", ios::binary);
    if (!file.is_open()){
        cout << "\n\nSave account error;\n\n";
        return false;
    }

    file.write(reinterpret_cast<char*>(&Account), sizeof(Account));
    file.close();

    return true;
}

bool CatchMutex(){
    DWORD dwWait = WaitForSingleObject(hMutex, 3000);
    if (dwWait == WAIT_OBJECT_0){
        return true;
    }
    if (dwWait == WAIT_ABANDONED){
        LoadAccount();
        if (Account.balance < 0 || Account.balance > UINT_MAX){
            Account.balance = 10000;
            cout << "\n\nUnexpected error; Balance has restored;\n";
            return true;
        }
        if (Account.accountNumber <=0 || Account.accountNumber > UINT_MAX){
            Account.accountNumber = 10001;
            cout << "\n\nUnexpected error; Account Number has restored;\n";
            return true;
        }
    }
    if (dwWait == WAIT_TIMEOUT){
        cout << "Waiting time is expired; Operation closed";
        return false;
    }
    return false;
}
void ReleaseMutexAll(){
    ReleaseMutex(hMutex);
}

bool TopUp(int money){
    if (!CatchMutex() || !LoadAccount()){
        ReleaseMutexAll();
        return false;
    }

    if (money <= 0){
        SaveAccount();
        ReleaseMutexAll();
        return false;
    }
    if (Account.balance + money > UINT_MAX){
        SaveAccount();
        ReleaseMutexAll();
        return false;
    }
    Account.balance += money;
    SaveAccount();
    ReleaseMutexAll();
    return true;
}
bool TopUp(int money, bool isModded){

    if (money <= 0) return false;
    if (Account.balance + money > UINT_MAX) return false;
    Account.balance += money;

    return true;
}

bool WithDraw(int money){
    if (!CatchMutex() || !LoadAccount()){
        ReleaseMutexAll();
        return false;
    }

    if (money <= 0){
        cout << "\nWithdraw can't be negative or zero";
        SaveAccount();
        ReleaseMutexAll();
        return false;
    }
    if (Account.balance >= money){
        Account.balance -= money;
        SaveAccount();
        ReleaseMutexAll();
        return true;
    }
    else{
        cout << "\nDo not enought money on your balance";
        SaveAccount();
        ReleaseMutexAll();
        return false;
    }
}
bool WithDraw(int money, bool isModded){
    if (money <= 0) return false;
    if (Account.balance >= money){
        Account.balance -= money;
        return true;
    }
    else return false;

    return true;
}
void ShowBalance(){
    if (!CatchMutex() || !LoadAccount()){
        ReleaseMutexAll();
        return;
    }

    cout << "\nYour balance now: " << Account.balance << "\n\n\nPress any key to continue...";

    ReleaseMutexAll();
}
int LoadBalance(){
    if (!CatchMutex() || !LoadAccount()) return -1;

    ReleaseMutexAll();
    return Account.balance;
}
int LoadBalance(bool isModded){
    return Account.balance;
}
void RandomOperations(){
    srand(GetCurrentThreadId());
    ofstream file("operations.txt", ios::app);

    cout << "Operation in progress...";
    for (int i = 0; i < 20; i++) {

        string operation;
        int index = 1 + rand() % 2;

        int before;
        bool status;
        int after;

        switch (index) {
            case 1:
                if (!CatchMutex() || !LoadAccount()) continue;

                before = LoadBalance(true);
                status = TopUp(100 + rand() % 1001, true);
                after = LoadBalance(true);

                SaveAccount();
                ReleaseMutexAll();

                operation = "PID: " + to_string(GetCurrentProcessId()) + " | "
                    + "Balance before: " + to_string(before) + " | "
                    + "Top Up" + " | "
                    + "Status: " + to_string(status) + " | "
                    + "Balance now: " + to_string(after) + " | "
                    + "Operation amount: " + to_string(after - before) + "\n";
                if (!status) operation = "Opearion Decied (TopUp)\n";

                if (!file.is_open()){
                    cout << "\n\nOpen file error\n";
                    return;
                }
                file.write(operation.data(), operation.size());
                file.flush();

                break;
            case 2:
                if (!CatchMutex() || !LoadAccount()) continue;

                before = LoadBalance(true);
                status = WithDraw(100 + rand() % 1001, true);
                after = LoadBalance(true);

                SaveAccount();
                ReleaseMutexAll();

                operation = "PID: " + to_string(GetCurrentProcessId()) + " | "
                    + "Balance before: " + to_string(before) + " | "
                    + "WithDraw" + " | "
                    + "Status: " + to_string(status) + " | "
                    + "Balance now: " + to_string(after) + " | "
                    + "Operation amount: " + to_string(before - after) + "\n";
                if (!status) operation = "Opearion Decied (WithDraw)\n";

                if (!file.is_open()){
                    cout << "\n\nOpen file error\n";
                    return;
                }
                file.write(operation.data(), operation.size());
                file.flush();

                break;
        }
        Sleep(100 + rand() % 501);
    }
    file.close();

}

int main(){
    hMutex = CreateMutexA(NULL, FALSE, MUTEX_NAME);
    if (hMutex == NULL){
        cout << "Error: Mutex are not created";
        return 1;
    }

    if (!LoadAccount()){
        Account.balance = 10000;
        Account.accountNumber = 10001;
    }
    while (true) {
        string input;
        system("cls");
        cout << "1. Check balance"
            << "\n2. Top up balance"
            << "\n3. Withdraw money"
            << "\n4. Random top up and withdraw"
            << "\n\nPress 'E' to exit\n";

        switch (_getch()) {
            case '1':
                system("cls");
                ShowBalance();
                _getch();
                break;
            case '2':
                system("cls");
                cout << "Enter count of top up: ";
                cin >> input;
                if (TopUp(stoi(input))){
                    cout << "\nSucessfull top up";
                }
                else{
                    cout << "Top up can't be negative or zero";
                }
                ShowBalance();
                _getch();
                break;
            case '3':
                system("cls");
                cout << "Enter count of withdraw: ";
                cin >> input;
                if (WithDraw(stoi(input))){
                    cout << "\nSucessfull withdraw";
                }
                ShowBalance();
                _getch();
                break;
            case '4':
                system("cls");
                RandomOperations();
                break;
            case 'e':
                SaveAccount();
                ReleaseMutexAll();
                CloseHandle(hMutex);
                return 0;
        }
    }

    SaveAccount();
    ReleaseMutexAll();
    CloseHandle(hMutex);
    cin.get();
    return 0;
}
