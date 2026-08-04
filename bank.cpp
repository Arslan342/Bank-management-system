// ============================================================================
//  AL DIAMOND BANK — Console Banking System (Premium Edition)
//
//  Visual upgrades in this edition:
//    - ASCII banner / logo on startup
//    - Double-line boxed headers, boxed receipts, and a "bank card" balance view
//    - Richer color palette (accent gold, success green, alert red, muted gray)
//    - Formatted currency with thousand separators (Rs. 12,500)
//    - Masked CNIC/phone on card view for a "real bank" feel
//    - Success/failure tags: [OK] / [FAILED] / [!] 
//    - Smooth loading bars + typing intro + confirmation beep on success
//    - Everything centered to the console width, cls between screens
//
//  Data persistence (accounts.txt / transactions_<phone>.txt) is unchanged
//  from the original logic, so existing data files continue to work.
//
//  Build (Windows, MinGW):   g++ bank_system.cpp -o bank_system.exe
// ============================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <thread>
#include <chrono>
#include <windows.h>
#include <conio.h>
using namespace std;

// ------------------------------ Console helpers ----------------------------
HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

enum Color {
    GRAY = 8, BLUE = 9, GREEN = 10, CYAN = 11,
    RED = 12, MAGENTA = 13, GOLD = 14, WHITE = 15,
    DARK_GREEN = 2, DARK_CYAN = 3, DARK_GRAY = 7
};

void setColor(int color) { SetConsoleTextAttribute(hConsole, color); }
void resetColor() { SetConsoleTextAttribute(hConsole, WHITE); }

int getConsoleWidth() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(hConsole, &csbi))
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    return 80; // fallback
}

void printCentered(const string &text, int color = WHITE) {
    int width = getConsoleWidth();
    int pad = (width - (int)text.length()) / 2;
    if (pad < 0) pad = 0;
    setColor(color);
    cout << string(pad, ' ') << text << "\n";
    resetColor();
}

void printBlockCentered(const string &block, int color = WHITE) {
    stringstream ss(block);
    string line;
    while (getline(ss, line)) printCentered(line, color);
}

template <typename T>
void promptCentered(const string &label, T &value, int color = CYAN) {
    int width = getConsoleWidth();
    int pad = (width - (int)label.length() - 12) / 2;
    if (pad < 0) pad = 0;
    setColor(color);
    cout << string(pad, ' ') << label;
    resetColor();
    cin >> value;
}

string promptLineCentered(const string &label, int color = CYAN) {
    int width = getConsoleWidth();
    int pad = (width - (int)label.length() - 12) / 2;
    if (pad < 0) pad = 0;
    setColor(color);
    cout << string(pad, ' ') << label;
    resetColor();
    string val;
    getline(cin, val);
    return val;
}

void pauseCentered() {
    printCentered("Press any key to continue...", GRAY);
    (void)_getch();
}

void clearScreen() { system("cls"); }
void beepOk()  { Beep(1000, 90); Beep(1400, 110); }
void beepBad() { Beep(300, 180); }

// ------------------------------ Formatting helpers --------------------------
// Adds thousand separators: 125000 -> "125,000"
string formatMoney(long long amount) {
    bool neg = amount < 0;
    if (neg) amount = -amount;
    string s = to_string(amount);
    string result;
    int count = 0;
    for (int i = (int)s.length() - 1; i >= 0; --i) {
        result = s[i] + result;
        if (++count % 3 == 0 && i != 0) result = "," + result;
    }
    return (neg ? "-Rs. " : "Rs. ") + result;
}

// Masks a phone/cnic, keeping first 2 and last 2 digits visible
string maskDigits(const string &s) {
    if (s.length() <= 4) return s;
    string masked = s.substr(0, 2) + string(s.length() - 4, '*') + s.substr(s.length() - 2);
    return masked;
}

// ------------------------------ Decorative elements --------------------------
string repeatCh(int n, char ch) { return string(n, ch); }

// Double-line boxed header, centered.
void drawBox(const string &title, int color = CYAN) {
    int innerWidth = 58;
    printCentered("+" + repeatCh(innerWidth, '=') + "+", color);
    int pad = (innerWidth - (int)title.length()) / 2;
    if (pad < 0) pad = 0;
    string line = "|" + string(pad, ' ') + title + string(innerWidth - pad - (int)title.length(), ' ') + "|";
    printCentered(line, color);
    printCentered("+" + repeatCh(innerWidth, '=') + "+", color);
}

// A slim divider used inside sections.
void divider(int color = DARK_GRAY) {
    printCentered(repeatCh(58, '-'), color);
}

// Simple typing animation, centered.
void typeCentered(const string &text, int color = WHITE, int delayMs = 15) {
    int width = getConsoleWidth();
    int pad = (width - (int)text.length()) / 2;
    if (pad < 0) pad = 0;
    setColor(color);
    cout << string(pad, ' ');
    for (char c : text) {
        cout << c << flush;
        this_thread::sleep_for(chrono::milliseconds(delayMs));
    }
    cout << "\n";
    resetColor();
}

// Loading bar animation, centered.
void loadingBar(const string &label, int color = GREEN) {
    int width = getConsoleWidth();
    int barWidth = 28;
    string fullLabel = label + " [";
    int pad = (width - (int)fullLabel.length() - barWidth - 6) / 2;
    if (pad < 0) pad = 0;

    setColor(color);
    cout << string(pad, ' ') << label << " [";
    for (int i = 0; i < barWidth; i++) {
        cout << char(219) << flush; // solid block (renders fine in classic console codepage)
        this_thread::sleep_for(chrono::milliseconds(16));
    }
    cout << "] 100%\n";
    resetColor();
}

// Prints a boxed transaction receipt, centered.
void printReceipt(const string &type, const string &detail, long long amount,
                   long long newBalance, int color = GREEN) {
    cout << "\n";
    printCentered("+" + repeatCh(40, '-') + "+", color);
    printCentered("|" + string(13, ' ') + "TRANSACTION SLIP" + string(10, ' ') + "|", color);
    printCentered("+" + repeatCh(40, '-') + "+", color);
    printCentered(" Type      : " + type, WHITE);
    if (!detail.empty()) printCentered(" Detail    : " + detail, WHITE);
    printCentered(" Amount    : " + formatMoney(amount), GOLD);
    printCentered(" New Bal.  : " + formatMoney(newBalance), GOLD);
    printCentered(" Date/Time : " + [](){
        time_t now = time(0);
        char* dt = ctime(&now);
        string str(dt);
        if (!str.empty() && str.back() == '\n') str.pop_back();
        return str;
    }(), GRAY);
    printCentered(repeatCh(42, '-'), color);
    cout << "\n";
}

// ASCII banner shown on startup.
void printBanner() {
    printCentered(" _____  __       ____  _                                 _   ", GOLD);
    printCentered("/  _  \\/  |     /  _ \\(_)                                | |  ", GOLD);
    printCentered("| |_| |  |     | | | |_  __ _ _ __ ___   ___  _ __   __| |  ", GOLD);
    printCentered("|  _  |  |     | | | | |/ _` | '_ ` _ \\ / _ \\| '_ \\ / _` |  ", GOLD);
    printCentered("| | | |  |____ | |_| | | (_| | | | | | | (_) | | | | (_| |  ", GOLD);
    printCentered("|_| |_|_______(_)____/|_|\\__,_|_| |_| |_|\\___/|_| |_|\\__,_|  ", GOLD);
    printCentered("", WHITE);
    printCentered(">>>>>>>>>>>>>>>>>>>>>>  B A N K  <<<<<<<<<<<<<<<<<<<<<<", CYAN);
}

void splashScreen() {
    clearScreen();
    cout << "\n";
    printBanner();
    cout << "\n";
    typeCentered("Trusted. Secure. Always with you.", GRAY, 22);
    cout << "\n";
    loadingBar("Initializing secure session", GREEN);
    loadingBar("Loading account records", GREEN);
    loadingBar("Verifying system integrity", GREEN);
    cout << "\n";
    printCentered("[OK] System ready.", GREEN);
    this_thread::sleep_for(chrono::milliseconds(500));
    clearScreen();
}

// ------------------------------ Data model ----------------------------------
struct Account {
    string name;
    string father_name;
    string cnic;
    string phone;
    int pin;
    long long balance;
};

vector<Account> accounts;
string loggedInPhone = ""; // phone of currently logged-in user, empty if none

// ------------------------------ Declarations ---------------------------------
void loadAccounts();
void saveAccounts();
void recordTransaction(const string &phone, const string &message);
void viewTransactions();
string getTime();

void bank_account();
void login_page();
void deposit_money();
void withdraw_money();
void funds_transfer();
void check_balance();

void forgot_pin();
void admin_panel();
void account_closing();
int findAccountIndex(const string &phone);

void mainMenu();
void userDashboard();

// ==============================================================================
int main() {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    loadAccounts();
    splashScreen();
    mainMenu();
    return 0;
}

// ==============================================================================
void mainMenu() {
    while (true) {
        clearScreen();
        cout << "\n";
        printBanner();
        cout << "\n";
        drawBox("MAIN MENU", CYAN);
        cout << "\n";
        printCentered("[1] Create a new account", WHITE);
        printCentered("[2] Login to existing account", WHITE);
        printCentered("[3] Forgot PIN", WHITE);
        printCentered("[4] Admin panel", WHITE);
        printCentered("[5] Exit", WHITE);
        cout << "\n";
        divider();

        int option;
        promptCentered("Choose an option: ", option, GOLD);

        if (option == 1) {
            clearScreen();
            bank_account();
            pauseCentered();
        } else if (option == 2) {
            clearScreen();
            login_page();
            pauseCentered();
        } else if (option == 3) {
            clearScreen();
            forgot_pin();
            pauseCentered();
        } else if (option == 4) {
            clearScreen();
            admin_panel();
        } else if (option == 5) {
            saveAccounts();
            clearScreen();
            cout << "\n";
            typeCentered("Thank you for banking with AL DIAMOND BANK.", GREEN, 20);
            printCentered("Goodbye!", GREEN);
            this_thread::sleep_for(chrono::milliseconds(800));
            break;
        } else {
            printCentered("[!] Invalid option. Try again.", RED);
            beepBad();
            pauseCentered();
        }

        while (!loggedInPhone.empty()) {
            userDashboard();
        }
    }
}

void userDashboard() {
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) {
        clearScreen();
        printCentered("[!] Your account could not be found (it may be deleted). Logging out.", RED);
        loggedInPhone = "";
        pauseCentered();
        return;
    }

    clearScreen();
    cout << "\n";
    drawBox("USER DASHBOARD", MAGENTA);
    printCentered("Welcome back, " + accounts[idx].name + "!", GOLD);
    printCentered("Card: " + maskDigits(accounts[idx].phone) + "   Balance: " + formatMoney(accounts[idx].balance), GRAY);
    cout << "\n";
    printCentered("[2] Deposit", WHITE);
    printCentered("[3] Withdraw", WHITE);
    printCentered("[4] Transfer Funds", WHITE);
    printCentered("[5] Check Balance", WHITE);
    printCentered("[6] View Transaction History", WHITE);
    printCentered("[7] Close Account (permanently)", WHITE);
    printCentered("[8] Logout", WHITE);
    cout << "\n";
    divider();

    char op;
    promptCentered("Choose an option: ", op, GOLD);
    clearScreen();

    switch (op) {
        case '2': deposit_money(); break;
        case '3': withdraw_money(); break;
        case '4': funds_transfer(); break;
        case '5': check_balance(); break;
        case '6': viewTransactions(); break;
        case '7': account_closing(); break;
        case '8':
            printCentered("Logging out...", GRAY);
            recordTransaction(loggedInPhone, "User logged out");
            loggedInPhone = "";
            break;
        default:
            printCentered("[!] Invalid option. Try again.", RED);
            beepBad();
    }

    if (!loggedInPhone.empty() || op == '8') pauseCentered();
}

// ==============================================================================
void bank_account() {
    drawBox("CREATE NEW ACCOUNT", GREEN);
    cout << "\n";
    Account acc;
    cin.ignore();

    acc.name = promptLineCentered("Enter your full name: ");
    acc.father_name = promptLineCentered("Enter your father's name: ");

    while (true) {
        cout << "\n";
        string cnic = promptLineCentered("Enter your CNIC (13 digits, numbers only): ");
        acc.cnic = cnic;
        if (acc.cnic.length() == 13) break;
        printCentered("[!] Invalid CNIC. Try again.", RED);
    }

    while (true) {
        string phone = promptLineCentered("\nEnter your active phone number (11 digits): ");
        acc.phone = phone;
        if (acc.phone.length() == 11) {
            if (findAccountIndex(acc.phone) == -1) break;
            else printCentered("[!] Phone already registered. Use another number or login.", RED);
        } else {
            printCentered("[!] Invalid phone number. Try again.", RED);
        }
    }

    while (true) {
        int pin;
        cout << "\n";
        promptCentered("Create a 4-digit PIN: ", pin, GOLD);
        acc.pin = pin;
        if (acc.pin >= 1000 && acc.pin <= 9999) break;
        printCentered("[!] PIN must be 4 digits.", RED);
    }

    acc.balance = 1000; // initial balance
    accounts.push_back(acc);
    saveAccounts();
    recordTransaction(acc.phone, "Account created with initial balance " + formatMoney(1000));

    cout << "\n";
    loadingBar("Creating your account", GREEN);
    beepOk();
    printCentered("[OK] Account successfully created! Please login to continue.", GREEN);
    printCentered("Welcome bonus credited: " + formatMoney(1000), GOLD);
}

// ==============================================================================
void login_page() {
    drawBox("LOGIN", CYAN);
    cout << "\n";
    string phone;
    int entered_pin;
    promptCentered("Enter your phone number: ", phone, GOLD);
    promptCentered("Enter your PIN: ", entered_pin, GOLD);

    cout << "\n";
    loadingBar("Authenticating", CYAN);

    int idx = findAccountIndex(phone);
    if (idx != -1 && accounts[idx].pin == entered_pin) {
        beepOk();
        printCentered("[OK] Login successful! Welcome " + accounts[idx].name + "!", GREEN);
        loggedInPhone = phone;
        recordTransaction(phone, "User logged in");
    } else {
        beepBad();
        printCentered("[FAILED] Invalid phone or PIN.", RED);
    }
}

// ==============================================================================
void deposit_money() {
    drawBox("DEPOSIT", GREEN);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) { loggedInPhone = ""; return; }

    long long deposit_amount;
    promptCentered("Enter your deposit amount: ", deposit_amount, GOLD);

    if (deposit_amount > 0) {
        accounts[idx].balance += deposit_amount;
        cout << "\n";
        loadingBar("Processing deposit", GREEN);
        beepOk();
        printReceipt("Deposit", "", deposit_amount, accounts[idx].balance, GREEN);
        recordTransaction(loggedInPhone, "Deposited " + formatMoney(deposit_amount));
        saveAccounts();
    } else {
        beepBad();
        printCentered("[!] Invalid amount.", RED);
    }
}

// ==============================================================================
void withdraw_money() {
    drawBox("WITHDRAW", MAGENTA);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) { loggedInPhone = ""; return; }

    long long withdraw_amount;
    promptCentered("Enter your withdraw amount: ", withdraw_amount, GOLD);

    if (withdraw_amount > 0 && withdraw_amount <= accounts[idx].balance) {
        accounts[idx].balance -= withdraw_amount;
        cout << "\n";
        loadingBar("Processing withdrawal", MAGENTA);
        beepOk();
        printReceipt("Withdrawal", "", withdraw_amount, accounts[idx].balance, MAGENTA);
        recordTransaction(loggedInPhone, "Withdrew " + formatMoney(withdraw_amount));
        saveAccounts();
    } else {
        beepBad();
        printCentered("[!] Insufficient balance or invalid amount.", RED);
    }
}

// ==============================================================================
void funds_transfer() {
    drawBox("TRANSFER FUNDS", CYAN);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) { loggedInPhone = ""; return; }

    string receiverPhone;
    promptCentered("Enter receiver's phone number: ", receiverPhone, GOLD);

    int ridx = findAccountIndex(receiverPhone);
    if (ridx == -1) {
        beepBad();
        printCentered("[!] Receiver not found.", RED);
        return;
    }
    if (receiverPhone == loggedInPhone) {
        beepBad();
        printCentered("[!] Cannot transfer to your own account.", RED);
        return;
    }

    long long fund_amount;
    promptCentered("Enter amount to transfer: ", fund_amount, GOLD);

    if (fund_amount > 0 && fund_amount <= accounts[idx].balance) {
        accounts[idx].balance -= fund_amount;
        accounts[ridx].balance += fund_amount;
        cout << "\n";
        loadingBar("Processing transfer", CYAN);
        beepOk();
        printReceipt("Transfer Sent", "To: " + accounts[ridx].name + " (" + maskDigits(receiverPhone) + ")",
                     fund_amount, accounts[idx].balance, CYAN);
        recordTransaction(loggedInPhone, "Transferred " + formatMoney(fund_amount) + " to " + receiverPhone);
        recordTransaction(receiverPhone, "Received " + formatMoney(fund_amount) + " from " + loggedInPhone);
        saveAccounts();
    } else {
        beepBad();
        printCentered("[!] Invalid or insufficient balance.", RED);
    }
}

// ==============================================================================
void check_balance() {
    drawBox("ACCOUNT BALANCE", GREEN);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) { loggedInPhone = ""; return; }

    // "Bank card" style summary
    printCentered("+" + repeatCh(40, '=') + "+", GOLD);
    printCentered("|" + string(40, ' ') + "|", GOLD);
    printCentered("|   AL DIAMOND BANK" + string(21, ' ') + "|", GOLD);
    printCentered("|" + string(40, ' ') + "|", GOLD);
    string nameLine = "   " + accounts[idx].name;
    printCentered("|" + nameLine + string(40 - nameLine.length(), ' ') + "|", WHITE);
    string phoneLine = "   " + maskDigits(accounts[idx].phone);
    printCentered("|" + phoneLine + string(40 - phoneLine.length(), ' ') + "|", WHITE);
    printCentered("|" + string(40, ' ') + "|", GOLD);
    string balLine = "   " + formatMoney(accounts[idx].balance);
    printCentered("|" + balLine + string(40 - balLine.length(), ' ') + "|", GREEN);
    printCentered("|" + string(40, ' ') + "|", GOLD);
    printCentered("+" + repeatCh(40, '=') + "+", GOLD);

    recordTransaction(loggedInPhone, "Checked balance: " + formatMoney(accounts[idx].balance));
}

// ==============================================================================
void viewTransactions() {
    drawBox("TRANSACTION HISTORY", CYAN);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    string filename = "transactions_" + loggedInPhone + ".txt";
    ifstream file(filename);
    if (!file) {
        printCentered("[!] No transaction history found.", RED);
        return;
    }
    string line;
    int count = 0;
    while (getline(file, line)) {
        printCentered(line, (count % 2 == 0) ? WHITE : GRAY);
        count++;
    }
    file.close();
    cout << "\n";
    divider();
    printCentered(to_string(count) + " record(s) shown.", GOLD);
}

// ==============================================================================
void forgot_pin() {
    drawBox("FORGOT PIN - VERIFY ACCOUNT", GOLD);
    cout << "\n";
    string phone, cnic;
    promptCentered("Enter your registered phone number: ", phone, CYAN);
    int idx = findAccountIndex(phone);
    if (idx == -1) {
        beepBad();
        printCentered("[!] Phone not found.", RED);
        return;
    }

    promptCentered("Enter your CNIC (13 digits): ", cnic, CYAN);
    if (cnic != accounts[idx].cnic) {
        beepBad();
        printCentered("[!] CNIC does not match.", RED);
        return;
    }

    int newPin;
    while (true) {
        promptCentered("Enter new 4-digit PIN: ", newPin, GOLD);
        if (newPin >= 1000 && newPin <= 9999) break;
        printCentered("[!] PIN must be 4 digits.", RED);
    }

    accounts[idx].pin = newPin;
    saveAccounts();
    recordTransaction(phone, "PIN reset using forgot PIN flow");
    cout << "\n";
    beepOk();
    printCentered("[OK] PIN successfully reset. You can now login with new PIN.", GREEN);
}

// ==============================================================================
void admin_panel() {
    clearScreen();
    drawBox("ADMIN LOGIN", RED);
    cout << "\n";
    const string ADMIN_PASS = "admin123"; // change as needed
    string pass;
    promptCentered("Enter admin password: ", pass, GOLD);
    if (pass != ADMIN_PASS) {
        beepBad();
        printCentered("[FAILED] Wrong password.", RED);
        pauseCentered();
        return;
    }

    while (true) {
        clearScreen();
        drawBox("ADMIN PANEL", RED);
        cout << "\n";
        printCentered("[1] View all accounts", WHITE);
        printCentered("[2] Search account by phone", WHITE);
        printCentered("[3] Delete account by phone", WHITE);
        printCentered("[4] Reset user's PIN", WHITE);
        printCentered("[5] View total bank balance", WHITE);
        printCentered("[6] Exit admin panel", WHITE);
        cout << "\n";
        divider();

        int aopt;
        promptCentered("Choose: ", aopt, GOLD);
        cout << "\n";

        if (aopt == 1) {
            printCentered("--- All Accounts (" + to_string(accounts.size()) + ") ---", CYAN);
            divider();
            for (auto &acc : accounts) {
                printCentered(acc.name + "  |  " + maskDigits(acc.phone) + "  |  CNIC:" + maskDigits(acc.cnic) +
                              "  |  " + formatMoney(acc.balance), WHITE);
            }
            pauseCentered();
        } else if (aopt == 2) {
            string phone;
            promptCentered("Enter phone: ", phone, GOLD);
            int idx = findAccountIndex(phone);
            if (idx == -1) { beepBad(); printCentered("[!] Not found.", RED); }
            else {
                auto &acc = accounts[idx];
                printCentered(acc.name + " | Father: " + acc.father_name, WHITE);
                printCentered("CNIC: " + acc.cnic + " | Balance: " + formatMoney(acc.balance), WHITE);
            }
            pauseCentered();
        } else if (aopt == 3) {
            string phone;
            promptCentered("Enter phone to delete: ", phone, GOLD);
            int idx = findAccountIndex(phone);
            if (idx == -1) { beepBad(); printCentered("[!] Not found.", RED); pauseCentered(); continue; }
            char conf;
            promptCentered("Are you sure? This will delete account and history (y/n): ", conf, RED);
            if (conf == 'y' || conf == 'Y') {
                string tfile = "transactions_" + phone + ".txt";
                remove(tfile.c_str());
                accounts.erase(accounts.begin() + idx);
                saveAccounts();
                beepOk();
                printCentered("[OK] Account deleted.", GREEN);
                if (loggedInPhone == phone) loggedInPhone = "";
            } else {
                printCentered("Cancelled.", GRAY);
            }
            pauseCentered();
        } else if (aopt == 4) {
            string phone;
            promptCentered("Enter user's phone to reset PIN: ", phone, GOLD);
            int idx = findAccountIndex(phone);
            if (idx == -1) { beepBad(); printCentered("[!] Not found.", RED); pauseCentered(); continue; }
            int newPin;
            promptCentered("Enter new 4-digit PIN: ", newPin, GOLD);
            if (newPin < 1000 || newPin > 9999) { beepBad(); printCentered("[!] Invalid PIN.", RED); pauseCentered(); continue; }
            accounts[idx].pin = newPin;
            saveAccounts();
            recordTransaction(phone, "Admin reset PIN for user");
            beepOk();
            printCentered("[OK] PIN reset.", GREEN);
            pauseCentered();
        } else if (aopt == 5) {
            long long total = 0;
            for (auto &acc : accounts) total += acc.balance;
            printCentered("Total money across all accounts: " + formatMoney(total), GOLD);
            pauseCentered();
        } else if (aopt == 6) {
            printCentered("Exiting admin panel.", GRAY);
            break;
        } else {
            beepBad();
            printCentered("[!] Invalid option.", RED);
            pauseCentered();
        }
    }
}

// ==============================================================================
void account_closing() {
    drawBox("CLOSE ACCOUNT", RED);
    cout << "\n";
    if (loggedInPhone.empty()) return;
    int idx = findAccountIndex(loggedInPhone);
    if (idx == -1) { loggedInPhone = ""; return; }

    char c;
    promptCentered("Are you sure you want to permanently close your account? (y/n): ", c, RED);
    if (c == 'y' || c == 'Y') {
        recordTransaction(loggedInPhone, "Account closed by user");
        string tfile = "transactions_" + loggedInPhone + ".txt";
        remove(tfile.c_str());
        accounts.erase(accounts.begin() + idx);
        saveAccounts();
        cout << "\n";
        loadingBar("Closing account", RED);
        beepOk();
        printCentered("[OK] Your account has been permanently deleted.", GREEN);
        loggedInPhone = "";
    } else {
        printCentered("Account closing cancelled.", GRAY);
    }
}

// ==============================================================================
void recordTransaction(const string &phone, const string &message) {
    ofstream file("transactions_" + phone + ".txt", ios::app);
    file << "[" << getTime() << "] " << message << endl;
    file.close();
}

// ==============================================================================
string getTime() {
    time_t now = time(0);
    char* dt = ctime(&now);
    string str(dt);
    if (!str.empty() && str.back() == '\n') str.pop_back();
    return str;
}

// ==============================================================================
void saveAccounts() {
    ofstream file("accounts.txt");
    for (auto &acc : accounts) {
        file << acc.name << "," << acc.father_name << "," << acc.cnic << ","
             << acc.phone << "," << acc.pin << "," << acc.balance << endl;
    }
    file.close();
}

// ==============================================================================
void loadAccounts() {
    accounts.clear();
    ifstream file("accounts.txt");
    string line;
    while (getline(file, line)) {
        Account acc;
        size_t pos = 0;
        vector<string> parts;
        while ((pos = line.find(',')) != string::npos) {
            parts.push_back(line.substr(0, pos));
            line.erase(0, pos + 1);
        }
        parts.push_back(line);
        if (parts.size() == 6) {
            acc.name = parts[0];
            acc.father_name = parts[1];
            acc.cnic = parts[2];
            acc.phone = parts[3];
            acc.pin = stoi(parts[4]);
            acc.balance = stoll(parts[5]);
            accounts.push_back(acc);
        }
    }
    file.close();
}

// ==============================================================================
int findAccountIndex(const string &phone) {
    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].phone == phone) return (int)i;
    }
    return -1;
}
