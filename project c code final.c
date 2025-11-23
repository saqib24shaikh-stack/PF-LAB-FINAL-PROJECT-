#include <stdio.h>
#include <string.h>

#define MAX_ACC 50
#define HIST_MAX 10
#define DAILY_LIMIT 50000.0
#define DATA_FILE "bankdata.txt"

struct Account {
    int accNumber; 
    char name[30];
    int pin; 
    float balance;
    float loan;
    int locked;
    int incorrectpins; 
    float todayWithdraw;
    char history[HIST_MAX][50];
    int hCount;
    int active;
};

struct Account accounts[MAX_ACC];
int totalAcc = 0;

void saveData() {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("Warning; Can not open data file to save.\n");
        return;
    }
    fprintf(fp, "%d\n", totalAcc);
    for (int i = 0; i < totalAcc; i++) {
        struct Account *a = &accounts[i];
        fprintf(fp, "%d %s %d %.2f %.2f %d %d %.2f %d\n",
            a->accNumber, a->name, a->pin, a->balance, a->loan,
            a->locked, a->incorrectpins, a->todayWithdraw, a->hCount);
        for (int j = 0; j < a->hCount; j++) {
            fprintf(fp, "%s\n", a->history[j]);
        }
    }
    fclose(fp);
}

void loadData() {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        totalAcc = 0;
        return;
    }
    int n;
    if (fscanf(fp, "%d\n", &n) != 1) { fclose(fp); return; }
    totalAcc = n;
    for (int i = 0; i < totalAcc; i++) {
        struct Account *a = &accounts[i];
        a->active = 1;
        fscanf(fp, "%d %s %d %f %f %d %d %f %d\n",
            &a->accNumber, a->name, &a->pin, &a->balance, &a->loan,
            &a->locked, &a->incorrectpins, &a->todayWithdraw, &a->hCount);
        for (int j = 0; j < a->hCount; j++) {
            fscanf(fp, " %[^\n]", a->history[j]);
        }
    }
    fclose(fp);
}

void HistoryAdd(struct Account *a, const char *msg) { 
    if (a->hCount < HIST_MAX) {
        strncpy(a->history[a->hCount], msg, 49);
        a->history[a->hCount][49] = '\0';
        a->hCount++;
    } else {
        for (int i = 1; i < HIST_MAX; i++) {
            strcpy(a->history[i-1], a->history[i]);
        }
        strncpy(a->history[HIST_MAX-1], msg, 49);
        a->history[HIST_MAX-1][49] = '\0';
    }
}

int ExistingName(const char *name) { 
    for (int i = 0; i < totalAcc; i++) {
        if (accounts[i].active == 1 && strcmp(accounts[i].name, name) == 0)
            return 1;
    }
    return 0;
}

int findByAccNo(int accNumber) {
    for (int i = 0; i < totalAcc; i++) {
        if (accounts[i].active == 1 && accounts[i].accNumber == accNumber)
            return i;
    }
    return -1;
}

void createAccount() {
    if (totalAcc >= MAX_ACC) {
        printf("not possible to create more accounts .\n");
        return;
    }
    char name[30];
    int pin;
    printf("\n Create Account \n");
    printf("Enter name: ");
    scanf("%s", name);
    if (ExistingName(name)) {
        printf("Name already used. Choose another.\n");
        return;
    }
    printf("Set pin: ");
    scanf("%d", &pin);
    struct Account a;
    a.accNumber = 1000 + totalAcc;
    strcpy(a.name, name);
    a.pin = pin;
    a.balance = 0.0f;
    a.loan = 0.0f;
    a.locked = 0;
    a.incorrectpins = 0;
    a.todayWithdraw = 0.0f;
    a.hCount = 0;
    a.active = 1;
    accounts[totalAcc] = a;
    totalAcc++;
    saveData();
    printf("Account created.\n");
    printf("account no = %d\n", a.accNumber);
}

int LogIn() { 
    int accNumber;
    int pin;
    printf("\nEnter account number: ");
    scanf("%d", &accNumber);
    int idx = findByAccNo(accNumber);
    if (idx == -1) {
        printf("Account not found.\n");
        return -1;
    }
    struct Account *a = &accounts[idx];
    if (a->locked) {
        printf("Account locked. use forget pin to unlock.\n");
        return -1;
    }
    int attempts = 0; 
    for ( ; attempts < 3; attempts++) { 
        printf("Enter pin:");
        scanf("%d", &pin);
        if (pin == a->pin) {
            a->incorrectpins = 0;
            saveData();
            printf("Login done.");
            return idx;
        } else {
            a->incorrectpins++;
            printf("Wrong pin, Attempts left are: %d\n", 3 - (attempts + 1));
            if (a->incorrectpins >= 3) {
                a->locked = 1;
                saveData();
                printf("Account locked after 3 wrong attempts.\n");
                return -1;
            }
        }
    }
    saveData();
    return -1;
}

void Pinforgot() { 
    char name[30];
    printf("\n Reset PIN  \n");
    printf("Enter account name");
    scanf("%s", name);
    for (int i = 0; i < totalAcc; i++) {
        if (accounts[i].active && strcmp(accounts[i].name, name) == 0) {
            int newpin;
            printf("Enter new Pin:");
            scanf("%d", &newpin);
            accounts[i].pin = newpin;
            accounts[i].locked = 0;
            accounts[i].incorrectpins = 0;
            saveData();
            printf("Pin changed. can login now with new pin.\n");
            return;
        }
    }
    printf("No account found with that name.\n");
}

void deposit(int idx) {
    float money; // Renamed from amt
    printf("\nEnter amount to deposit: ");
    scanf("%f", &money);
    printf("1. Add to Balance\n2. Pay Loan "); 
    int choice; 
    scanf("%d", &choice);
    if (choice == 1) {
        accounts[idx].balance += money;
        HistoryAdd(&accounts[idx], "Deposited to balance");
        printf("Amount added to balance.\n");
    } else if (choice == 2) {
        if (accounts[idx].loan >= money) {
            accounts[idx].loan -= money;
            HistoryAdd(&accounts[idx], "Paid towards loan");
            printf("Loan decreased by %.2f\n", money);
        } else {
            float extra = money - accounts[idx].loan;
            if (accounts[idx].loan > 0) {
                HistoryAdd(&accounts[idx], "Paid full loan");
                accounts[idx].loan = 0;
            }
            accounts[idx].balance += extra;
            if (extra > 0) HistoryAdd(&accounts[idx], "Extra stored to balance");
            printf("Loan cleared and extra %.2f added to balance.\n", extra);
        }
    } else {
        printf("Invalid choice. Deposit cancelled.\n");
        return;
    }
    saveData();
}

void withdraw(int idx) {
    float money; 
    printf("\nEnter amount to withdraw: ");
    scanf("%f", &money);
    if (money > accounts[idx].balance) {
        printf(" balance not sufficient\n");
        return;
    }
    if (accounts[idx].todayWithdraw + money > DAILY_LIMIT) {
        printf("Daily withdrawal limit reached. You can withdraw up to %.2f more today.\n",
                DAILY_LIMIT - accounts[idx].todayWithdraw);
        return;
    }
    accounts[idx].balance -= money;
    accounts[idx].todayWithdraw += money;
    HistoryAdd(&accounts[idx], "Withdrawn money");
    saveData();
    printf("Withdraw completed, Remaining balance= %.2f\n", accounts[idx].balance);
}

void Moneysend(int idx) { 
    int toAccNumber; 
    float money; 
    printf("\nEnter receiver account number: ");
    scanf("%d", &toAccNumber);
    int toIdx = findByAccNo(toAccNumber);
    if (toIdx == -1) {
        printf("Receiver not found.\n");
        return;
    }
    printf("Enter amount to send: ");
    scanf("%f", &money);
    if (money > accounts[idx].balance) {
        printf("Not enough balance to send.\n");
        return;
    }
    accounts[idx].balance -= money;
    accounts[toIdx].balance += money;
    HistoryAdd(&accounts[idx], "Sent money to account");
    HistoryAdd(&accounts[toIdx], "Received money from account");
    saveData();
    printf("Amount transferred to %s (Acc %d).\n", accounts[toIdx].name, accounts[toIdx].accNumber);
}

void loan(int idx) { 
    float money; 
    printf("\nEnter loan amount required: ");
    scanf("%f", &money);
    accounts[idx].loan += money;
    accounts[idx].balance += money;
    HistoryAdd(&accounts[idx], "Loan taken");
    saveData();
    printf("Loan added. Current loan: %.2f\n", accounts[idx].loan);
}

void interest(int idx) { 
    float rate = 5.0f;
    float interest = accounts[idx].balance * rate / 100.0f;
    accounts[idx].balance += interest;
    HistoryAdd(&accounts[idx], "Interest added");
    saveData();
    printf("Interest %.2f added in balance.\n", interest);
}

void History(int idx) { 
    printf("\n Last Transactions made \n");
    struct Account *a = &accounts[idx];
    if (a->hCount == 0) printf("No transactions yet.\n");
    for (int i = 0; i < a->hCount; i++) {
        printf("%d. %s\n", i+1, a->history[i]);
    }
}

void deleteProfile(int idx) {
    accounts[idx].active = 0;
    HistoryAdd(&accounts[idx], "Account deleted");
    saveData();
    printf("Account deleted.\n");
}

void status(int idx) { 
    struct Account *a = &accounts[idx];
    printf("\n Account Status \n");
    printf("Account No: %d\nName: %s\nBalance: %.2f\nLoan: %.2f\n",
            a->accNumber, a->name, a->balance, a->loan);
    printf("Locked: %s\n", a->locked ? "Yes" : "No");
    printf("Withdrawn today: %.2f\n", a->todayWithdraw);
    if (a->balance < 1000.0f) {
        printf(" balance is less than 1000.\n");
    }
}

void resetDailyWithdrawals() {
    for (int i = 0; i < totalAcc; i++) {
        accounts[i].todayWithdraw = 0.0f;
    }
    saveData();
    printf("Daily withdrawals reset for all accounts.\n");
}

int main() {
    loadData();
    int choice;
    while (1) {
        printf("\n WELCOME TO SAQIB BANK \n");
        printf("1. Create Account\n");
        printf("2. Login\n");
        printf("3. Forget pin \n");
        printf("4. Reset Daily Withdrawals\n");
        printf("5. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        if (choice == 1) {
            createAccount();
        } else if (choice == 2) {
            int idx = LogIn();
            if (idx != -1) {
                int opt;
                while (1) {
                    printf("\n Account Menu for %s (Acc %d) \n", accounts[idx].name, accounts[idx].accNumber);
                    printf("1. Deposit \n");
                    printf("2. Withdraw\n");
                    printf("3. Send Money to other user\n");
                    printf("4. Take Loan\n");
                    printf("5. Check Balance\n");
                    printf("6. Transaction History\n");
                    printf("7. Delete Profile\n");
                    printf("8. Logout\n");
                    printf("Enter option:");
                    scanf("%d", &opt);
                    if (opt == 1) deposit(idx);
                    else if (opt == 2) withdraw(idx);
                    else if (opt == 3) Moneysend(idx);
                    else if (opt == 4) loan(idx);
                    else if (opt == 5) status(idx);
                    else if (opt == 6) History(idx);
                    else if (opt == 7) { deleteProfile(idx); break; }
                    else if (opt == 8) break;
                    else printf("Option not Valid\n");
                }
            }
        } else if (choice ==3) {
            Pinforgot();
        } else if (choice== 4) {
            resetDailyWithdrawals();
        } else if (choice==5) {
            printf("Saving data and exiting.\n");
            saveData();
            break;
        } else {
            printf("choice not valid.\n");
        }
    }
    return 0;
}
