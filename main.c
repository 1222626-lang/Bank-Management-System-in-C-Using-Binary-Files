#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FILE_NAME "accounts.dat"
#define TEMP_FILE "temp.dat"
#define LOG_FILE "transactions.txt"

typedef struct {
    int accountNumber;
    char name[50];
    float balance;
} Account;

// ========================
// Validate
// ========================
int isValidAccount(Account *acc) {
    if (acc->accountNumber < 1000 || acc->accountNumber > 999999)
        return 0;
    if (acc->balance < 0 || acc->balance > 100000000)
        return 0;
    return 1;
}

// ========================
// Generate Account Number
// ========================
int generateAccountNumber() {
    FILE *file = fopen(FILE_NAME, "rb");
    Account acc;
    int last = 1000;

    if (file == NULL)
        return last + 1;

    while (fread(&acc, sizeof(Account), 1, file)) {
        if (isValidAccount(&acc))
            last = acc.accountNumber;
    }

    fclose(file);
    return last + 1;
}

// ========================
// Log
// ========================
void logTransaction(char *type, int accNum, float amount) {
    FILE *log = fopen(LOG_FILE, "a");
    if (log == NULL) return;

    time_t now = time(NULL);
    fprintf(log, "%s | Acc:%d | %.2f | %s",
            type, accNum, amount, ctime(&now));

    fclose(log);
}

// ========================
// Find Account
// ========================
int findAccount(FILE *file, int accNum, Account *acc, long *pos) {
    rewind(file);
    while (fread(acc, sizeof(Account), 1, file)) {
        if (isValidAccount(acc) && acc->accountNumber == accNum) {
            *pos = ftell(file) - sizeof(Account);
            return 1;
        }
    }
    return 0;
}

// ========================
// Create
// ========================
void createAccount() {
    FILE *file = fopen(FILE_NAME, "ab");
    if (file == NULL) {
        printf("File error!\n");
        return;
    }

    Account acc;
    acc.accountNumber = generateAccountNumber();

    printf("Enter name: ");
    scanf(" %[^\n]", acc.name);

    printf("Initial balance: ");
    scanf("%f", &acc.balance);

    if (acc.balance < 0) {
        printf("Invalid amount!\n");
        fclose(file);
        return;
    }

    fwrite(&acc, sizeof(Account), 1, file);
    fclose(file);

    logTransaction("CREATE", acc.accountNumber, acc.balance);

    printf("Account created! #%d\n", acc.accountNumber);
}

// ========================
// Deposit
// ========================
void deposit() {
    FILE *file = fopen(FILE_NAME, "rb+");
    if (file == NULL) return;

    Account acc;
    int num;
    float amount;
    long pos;

    printf("Account number: ");
    scanf("%d", &num);

    if (findAccount(file, num, &acc, &pos)) {
        printf("Amount: ");
        scanf("%f", &amount);

        if (amount <= 0) {
            printf("Invalid amount!\n");
        } else {
            acc.balance += amount;
            fseek(file, pos, SEEK_SET);
            fwrite(&acc, sizeof(Account), 1, file);

            logTransaction("DEPOSIT", num, amount);
            printf("Done!\n");
        }
    } else {
        printf("Not found!\n");
    }

    fclose(file);
}

// ========================
// Withdraw
// ========================
void withdraw() {
    FILE *file = fopen(FILE_NAME, "rb+");
    if (file == NULL) return;

    Account acc;
    int num;
    float amount;
    long pos;

    printf("Account number: ");
    scanf("%d", &num);

    if (findAccount(file, num, &acc, &pos)) {
        printf("Amount: ");
        scanf("%f", &amount);

        if (amount <= 0 || acc.balance < amount) {
            printf("Invalid or insufficient!\n");
        } else {
            acc.balance -= amount;
            fseek(file, pos, SEEK_SET);
            fwrite(&acc, sizeof(Account), 1, file);

            logTransaction("WITHDRAW", num, amount);
            printf("Done!\n");
        }
    } else {
        printf("Not found!\n");
    }

    fclose(file);
}

// ========================
// Transfer
// ========================
void transfer() {
    FILE *file = fopen(FILE_NAME, "rb+");
    if (file == NULL) return;

    Account s, r;
    int from, to;
    float amount;
    long posS, posR;

    printf("From: ");
    scanf("%d", &from);

    printf("To: ");
    scanf("%d", &to);

    if (!findAccount(file, from, &s, &posS) ||
        !findAccount(file, to, &r, &posR)) {
        printf("Account not found!\n");
        fclose(file);
        return;
    }

    printf("Amount: ");
    scanf("%f", &amount);

    if (amount <= 0 || s.balance < amount) {
        printf("Invalid amount!\n");
        fclose(file);
        return;
    }

    s.balance -= amount;
    r.balance += amount;

    fseek(file, posS, SEEK_SET);
    fwrite(&s, sizeof(Account), 1, file);

    fseek(file, posR, SEEK_SET);
    fwrite(&r, sizeof(Account), 1, file);

    logTransaction("TRANSFER_OUT", from, amount);
    logTransaction("TRANSFER_IN", to, amount);

    printf("Transfer done!\n");
    fclose(file);
}

// ========================
// Update
// ========================
void updateAccount() {
    FILE *file = fopen(FILE_NAME, "rb+");
    if (file == NULL) return;

    int num;
    Account acc;
    long pos;

    printf("Account number: ");
    scanf("%d", &num);

    if (findAccount(file, num, &acc, &pos)) {

        printf("Current name: %s\n", acc.name);
        printf("New name: ");
        scanf(" %[^\n]", acc.name);

        printf("New balance: ");
        scanf("%f", &acc.balance);

        if (acc.balance < 0) {
            printf("Invalid!\n");
        } else {
            fseek(file, pos, SEEK_SET);
            fwrite(&acc, sizeof(Account), 1, file);

            logTransaction("UPDATE", num, acc.balance);
            printf("Updated!\n");
        }

    } else {
        printf("Not found!\n");
    }

    fclose(file);
}

// ========================
// Delete
// ========================
void deleteAccount() {
    FILE *file = fopen(FILE_NAME, "rb");
    FILE *temp = fopen(TEMP_FILE, "wb");

    if (file == NULL || temp == NULL) return;

    int num, found = 0;
    Account acc;

    printf("Account number: ");
    scanf("%d", &num);

    while (fread(&acc, sizeof(Account), 1, file)) {
        if (isValidAccount(&acc)) {
            if (acc.accountNumber == num) {
                found = 1;
                logTransaction("DELETE", num, acc.balance);
                continue;
            }
            fwrite(&acc, sizeof(Account), 1, temp);
        }
    }

    fclose(file);
    fclose(temp);

    remove(FILE_NAME);
    rename(TEMP_FILE, FILE_NAME);

    if (found)
        printf("Deleted!\n");
    else
        printf("Not found!\n");
}

// ========================
// Display
// ========================
void displayAccounts() {
    FILE *file = fopen(FILE_NAME, "rb");
    if (file == NULL) {
        printf("No data.\n");
        return;
    }

    Account acc;

    printf("\n--- Accounts ---\n");

    while (fread(&acc, sizeof(Account), 1, file)) {
        if (isValidAccount(&acc)) {
            printf("Acc#: %d | Name: %s | Balance: %.2f\n",
                   acc.accountNumber, acc.name, acc.balance);
        }
    }

    fclose(file);
}

// ========================
// MAIN
// ========================
int main() {
    int ch;

    while (1) {
        printf("\n==== BANK SYSTEM ====\n");
        printf("1.Create\n2.Deposit\n3.Withdraw\n4.Transfer\n5.Show\n6.Update\n7.Delete\n0.Exit\n");
        printf("Choice: ");
        scanf("%d", &ch);

        switch (ch) {
            case 1: createAccount(); break;
            case 2: deposit(); break;
            case 3: withdraw(); break;
            case 4: transfer(); break;
            case 5: displayAccounts(); break;
            case 6: updateAccount(); break;
            case 7: deleteAccount(); break;
            case 0: exit(0);
            default: printf("Wrong!\n");
        }
    }
}
