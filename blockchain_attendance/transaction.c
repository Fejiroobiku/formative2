#include "transaction.h"
#include "crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ============================================================
// UTXO MODEL IMPLEMENTATION
// ============================================================

void init_utxo_model(UTXOModel *model) {
    model->utxos = NULL;
    model->count = 0;
}

static UTXO* find_utxo(UTXOModel *model, const char *tx_id, int output_index) {
    UTXO *current = model->utxos;
    char key[MAX_TX_ID_LEN + 10];
    snprintf(key, sizeof(key), "%s:%d", tx_id, output_index);
    
    while (current) {
        char current_key[MAX_TX_ID_LEN + 10];
        snprintf(current_key, sizeof(current_key), "%s:%d", current->tx_id, current->output_index);
        if (strcmp(current_key, key) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static void add_utxo(UTXOModel *model, const char *tx_id, int output_index, 
                      const char *owner_id, int amount) {
    UTXO *new_utxo = (UTXO*)malloc(sizeof(UTXO));
    safe_strcpy(new_utxo->tx_id, tx_id, MAX_TX_ID_LEN);
    new_utxo->output_index = output_index;
    safe_strcpy(new_utxo->owner_id, owner_id, MAX_STRING_LEN);
    new_utxo->amount = amount;
    new_utxo->next = model->utxos;
    model->utxos = new_utxo;
    model->count++;
}

static void remove_utxo(UTXOModel *model, const char *tx_id, int output_index) {
    UTXO *current = model->utxos;
    UTXO *prev = NULL;
    char key[MAX_TX_ID_LEN + 10];
    snprintf(key, sizeof(key), "%s:%d", tx_id, output_index);
    
    while (current) {
        char current_key[MAX_TX_ID_LEN + 10];
        snprintf(current_key, sizeof(current_key), "%s:%d", current->tx_id, current->output_index);
        if (strcmp(current_key, key) == 0) {
            if (prev) {
                prev->next = current->next;
            } else {
                model->utxos = current->next;
            }
            free(current);
            model->count--;
            return;
        }
        prev = current;
        current = current->next;
    }
}

void utxo_create_reward_transaction(UTXOModel *model, const char *student_id, 
                                     int reward_amount, long timestamp, Transaction *tx) {
    (void)model;
    char timestamp_str[32];
    snprintf(timestamp_str, sizeof(timestamp_str), "%ld", timestamp);
    generate_transaction_id(student_id, "reward", timestamp, tx->tx_id);
    
    safe_strcpy(tx->type, "reward", 20);
    safe_strcpy(tx->from_student, "", MAX_STRING_LEN);
    safe_strcpy(tx->to_student, student_id, MAX_STRING_LEN);
    
    int net_amount = reward_amount - TX_FEE;
    if (net_amount < 0) net_amount = 0;
    tx->amount = net_amount;
    tx->fee = (reward_amount < TX_FEE) ? reward_amount : TX_FEE;
    tx->timestamp = timestamp;
    tx->nonce = 0;
    tx->next = NULL;
}

int utxo_create_spending_transaction(UTXOModel *model, const char *from_student,
                                      const char *to_student, int amount, Transaction *tx) {
    // Collect available UTXOs for sender
    UTXO *selected[MAX_UTXOS];
    int selected_count = 0;
    int total = 0;
    
    UTXO *current = model->utxos;
    while (current && selected_count < MAX_UTXOS) {
        if (strcmp(current->owner_id, from_student) == 0) {
            selected[selected_count] = current;
            total += current->amount;
            selected_count++;
            if (total >= amount + TX_FEE) {
                break;
            }
        }
        current = current->next;
    }
    
    if (total < amount + TX_FEE) {
        return 0;
    }
    
    // Create transaction
    char nonce_str[32];
    snprintf(nonce_str, sizeof(nonce_str), "%ld", time(NULL));
    char data[MAX_STRING_LEN];
    snprintf(data, sizeof(data), "%s:%s:%d:%s", from_student, to_student, amount, nonce_str);
    sha256_string(data, tx->tx_id);
    
    safe_strcpy(tx->type, "spend", 20);
    safe_strcpy(tx->from_student, from_student, MAX_STRING_LEN);
    safe_strcpy(tx->to_student, to_student, MAX_STRING_LEN);
    tx->amount = amount;
    tx->fee = TX_FEE;
    tx->timestamp = time(NULL);
    tx->nonce = 0;
    tx->next = NULL;
    
    return 1;
}

int utxo_apply_transaction(UTXOModel *model, Transaction *tx) {
    if (strcmp(tx->type, "reward") == 0) {
        if (tx->amount > 0) {
            add_utxo(model, tx->tx_id, 0, tx->to_student, tx->amount);
        }
        return 1;
    } 
    else if (strcmp(tx->type, "spend") == 0) {
        UTXO *current = model->utxos;
        int collected = 0;
        
        while (current && collected < tx->amount + tx->fee) {
            if (strcmp(current->owner_id, tx->from_student) == 0) {
                collected += current->amount;
                remove_utxo(model, current->tx_id, current->output_index);
            }
            current = current->next;
        }
        
        if (tx->amount > 0) {
            add_utxo(model, tx->tx_id, 0, tx->to_student, tx->amount);
        }
        
        int change = collected - (tx->amount + tx->fee);
        if (change > 0) {
            add_utxo(model, tx->tx_id, 1, tx->from_student, change);
        }
        return 1;
    }
    return 0;
}

int utxo_get_balance(UTXOModel *model, const char *student_id) {
    int balance = 0;
    UTXO *current = model->utxos;
    while (current) {
        if (strcmp(current->owner_id, student_id) == 0) {
            balance += current->amount;
        }
        current = current->next;
    }
    return balance;
}

void utxo_display_set(UTXOModel *model) {
    printf("\n");
    print_separator('=', 70);
    printf("UTXO SET (Unspent Transaction Outputs)\n");
    print_separator('=', 70);
    
    if (model->count == 0) {
        printf("  No UTXOs available.\n");
    } else {
        printf("  %-15s %-5s %-12s %-8s\n", "TX ID (first 8)", "Idx", "Owner", "Amount");
        print_separator('-', 50);
        UTXO *current = model->utxos;
        while (current) {
            printf("  %.8s %-5d %-12s %-8d\n", 
                   current->tx_id, current->output_index, 
                   current->owner_id, current->amount);
            current = current->next;
        }
    }
    print_separator('=', 70);
}

// ============================================================
// ACCOUNT MODEL IMPLEMENTATION
// ============================================================

static Account* find_account(AccountModel *model, const char *student_id) {
    Account *current = model->accounts;
    while (current) {
        if (strcmp(current->student_id, student_id) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static Account* create_account(AccountModel *model, const char *student_id) {
    Account *new_account = (Account*)malloc(sizeof(Account));
    safe_strcpy(new_account->student_id, student_id, MAX_STRING_LEN);
    new_account->balance = 0;
    new_account->nonce = 0;
    new_account->history_head = NULL;
    new_account->history_count = 0;
    new_account->next = model->accounts;
    model->accounts = new_account;
    model->count++;
    return new_account;
}

static void add_transaction_history(Account *account, Transaction *tx) {
    Transaction *new_tx = (Transaction*)malloc(sizeof(Transaction));
    memcpy(new_tx, tx, sizeof(Transaction));
    new_tx->next = account->history_head;
    account->history_head = new_tx;
    account->history_count++;
}

void init_account_model(AccountModel *model) {
    model->accounts = NULL;
    model->count = 0;
}

void account_create_reward_transaction(AccountModel *model, const char *student_id,
                                        int reward_amount, long timestamp, Transaction *tx) {
    Account *acc = find_account(model, student_id);
    if (!acc) {
        acc = create_account(model, student_id);
    }
    
    generate_transaction_id(student_id, "reward", timestamp, tx->tx_id);
    
    safe_strcpy(tx->type, "reward", 20);
    safe_strcpy(tx->from_student, "", MAX_STRING_LEN);
    safe_strcpy(tx->to_student, student_id, MAX_STRING_LEN);
    
    int net_amount = reward_amount - TX_FEE;
    if (net_amount < 0) net_amount = 0;
    tx->amount = net_amount;
    tx->fee = (reward_amount < TX_FEE) ? reward_amount : TX_FEE;
    tx->timestamp = timestamp;
    tx->nonce = acc->nonce;
    tx->next = NULL;
}

int account_create_spending_transaction(AccountModel *model, const char *from_student,
                                         const char *to_student, int amount, Transaction *tx) {
    Account *from_acc = find_account(model, from_student);
    if (!from_acc) {
        from_acc = create_account(model, from_student);
    }
    
    if (from_acc->balance < amount + TX_FEE) {
        return 0;
    }
    
    char nonce_str[32];
    snprintf(nonce_str, sizeof(nonce_str), "%d", from_acc->nonce);
    char data[MAX_STRING_LEN];
    snprintf(data, sizeof(data), "%s:%s:%d:%s", from_student, to_student, amount, nonce_str);
    sha256_string(data, tx->tx_id);
    
    safe_strcpy(tx->type, "spend", 20);
    safe_strcpy(tx->from_student, from_student, MAX_STRING_LEN);
    safe_strcpy(tx->to_student, to_student, MAX_STRING_LEN);
    tx->amount = amount;
    tx->fee = TX_FEE;
    tx->timestamp = time(NULL);
    tx->nonce = from_acc->nonce;
    tx->next = NULL;
    
    return 1;
}

int account_apply_transaction(AccountModel *model, Transaction *tx) {
    if (strcmp(tx->type, "reward") == 0) {
        Account *acc = find_account(model, tx->to_student);
        if (!acc) {
            acc = create_account(model, tx->to_student);
        }
        
        if (tx->nonce != acc->nonce) {
            return 0;
        }
        
        acc->balance += tx->amount;
        acc->nonce++;
        add_transaction_history(acc, tx);
        return 1;
    }
    else if (strcmp(tx->type, "spend") == 0) {
        Account *from_acc = find_account(model, tx->from_student);
        Account *to_acc = find_account(model, tx->to_student);
        
        if (!from_acc) from_acc = create_account(model, tx->from_student);
        if (!to_acc) to_acc = create_account(model, tx->to_student);
        
        if (tx->nonce != from_acc->nonce) {
            return 0;
        }
        if (from_acc->balance < tx->amount + tx->fee) {
            return 0;
        }
        
        from_acc->balance -= (tx->amount + tx->fee);
        to_acc->balance += tx->amount;
        from_acc->nonce++;
        
        add_transaction_history(from_acc, tx);
        add_transaction_history(to_acc, tx);
        return 1;
    }
    return 0;
}

int account_get_balance(AccountModel *model, const char *student_id) {
    Account *acc = find_account(model, student_id);
    return acc ? acc->balance : 0;
}

void account_print_history(AccountModel *model, const char *student_id) {
    Account *acc = find_account(model, student_id);
    
    printf("\n");
    print_separator('=', 70);
    printf("TRANSACTION HISTORY for Student: %s\n", student_id);
    print_separator('=', 70);
    
    if (!acc || acc->history_count == 0) {
        printf("  No transactions found.\n");
    } else {
        printf("  %-8s %-15s %-40s %-6s\n", "Type", "TX ID (first 8)", "Details", "Nonce");
        print_separator('-', 70);
        
        Transaction *current = acc->history_head;
        while (current) {
            if (strcmp(current->type, "reward") == 0) {
                printf("  %-8s %.8s %-40s %-6d\n", 
                       "REWARD", current->tx_id, 
                       "Credited tokens", current->nonce);
            } else {
                char details[50];
                snprintf(details, sizeof(details), "%d tokens to %s (fee: %d)", 
                         current->amount, current->to_student, current->fee);
                printf("  %-8s %.8s %-40s %-6d\n", 
                       "SPEND", current->tx_id, details, current->nonce);
            }
            current = current->next;
        }
    }
    print_separator('=', 70);
}

void free_utxo_model(UTXOModel *model) {
    UTXO *current = model->utxos;
    while (current) {
        UTXO *next = current->next;
        free(current);
        current = next;
    }
    model->utxos = NULL;
    model->count = 0;
}

void free_account_model(AccountModel *model) {
    Account *current = model->accounts;
    while (current) {
        Transaction *tx_current = current->history_head;
        while (tx_current) {
            Transaction *tx_next = tx_current->next;
            free(tx_current);
            tx_current = tx_next;
        }
        Account *next = current->next;
        free(current);
        current = next;
    }
    model->accounts = NULL;
    model->count = 0;
}