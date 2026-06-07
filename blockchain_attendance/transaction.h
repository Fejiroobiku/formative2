#ifndef TRANSACTION_H
#define TRANSACTION_H

#include "student.h"
#include "utils.h"

#define TX_FEE 1
#define MAX_UTXOS 1000
#define MAX_TRANSACTIONS 1000
#define MAX_HISTORY 100

// UTXO Structure
typedef struct UTXO {
    char tx_id[MAX_TX_ID_LEN];
    int output_index;
    char owner_id[MAX_STRING_LEN];
    int amount;
    struct UTXO *next;
} UTXO;

// UTXO Model
typedef struct {
    UTXO *utxos;
    int count;
} UTXOModel;

// Transaction Structure
typedef struct Transaction {
    char tx_id[MAX_TX_ID_LEN];
    char type[20];
    char from_student[MAX_STRING_LEN];
    char to_student[MAX_STRING_LEN];
    int amount;
    int fee;
    long timestamp;
    int nonce;
    struct Transaction *next;
} Transaction;

// Account Model
typedef struct Account {
    char student_id[MAX_STRING_LEN];
    int balance;
    int nonce;
    Transaction *history_head;
    int history_count;
    struct Account *next;
} Account;

typedef struct {
    Account *accounts;
    int count;
} AccountModel;

// Initialize UTXO model
void init_utxo_model(UTXOModel *model);

// Create reward transaction (UTXO)
void utxo_create_reward_transaction(UTXOModel *model, const char *student_id, 
                                     int reward_amount, long timestamp, Transaction *tx);

// Create spending transaction (UTXO)
int utxo_create_spending_transaction(UTXOModel *model, const char *from_student,
                                      const char *to_student, int amount, Transaction *tx);

// Apply transaction to UTXO model
int utxo_apply_transaction(UTXOModel *model, Transaction *tx);

// Get balance from UTXOs
int utxo_get_balance(UTXOModel *model, const char *student_id);

// Display UTXO set
void utxo_display_set(UTXOModel *model);

// Initialize Account model
void init_account_model(AccountModel *model);

// Create reward transaction (Account)
void account_create_reward_transaction(AccountModel *model, const char *student_id,
                                        int reward_amount, long timestamp, Transaction *tx);

// Create spending transaction (Account)
int account_create_spending_transaction(AccountModel *model, const char *from_student,
                                         const char *to_student, int amount, Transaction *tx);

// Apply transaction to Account model
int account_apply_transaction(AccountModel *model, Transaction *tx);

// Get balance from Account
int account_get_balance(AccountModel *model, const char *student_id);

// Print transaction history
void account_print_history(AccountModel *model, const char *student_id);

// Free transaction models
void free_utxo_model(UTXOModel *model);
void free_account_model(AccountModel *model);

#endif