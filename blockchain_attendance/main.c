#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <getopt.h>
#include "crypto.h"
#include "student.h"
#include "blockchain.h"
#include "transaction.h"
#include "attendance.h"
#include "mining.h"
#include "utils.h"

void print_banner() {
    printf("\n");
    print_separator('=', 70);
    printf("  🎓 BLOCKCHAIN-BASED ATTENDANCE SYSTEM with TOKEN MINING\n");
    printf("  Formative Assessment 2 - C Implementation\n");
    print_separator('=', 70);
}

void print_menu(int is_utxo) {
    printf("\n");
    print_separator('=', 70);
    printf("📋 MAIN MENU\n");
    print_separator('=', 70);
    printf("  1. Mark Attendance (adds to pending pool)\n");
    printf("  2. View Pending Pool\n");
    printf("  3. View Confirmed Attendance Records\n");
    printf("  4. View Student Balances\n");
    printf("  5. 👤 Solo Mining (confirm all pending blocks)\n");
    printf("  6. 👥 Pool Mining (simulate multiple miners)\n");
    printf("  7. ☁ Cloud Mining (rent mining power)\n");
    printf("  8. 💸 Transfer Tokens (spending transaction)\n");
    printf("  9. Register New Student\n");
    if (!is_utxo) {
        printf("  T. View Transaction History (Account Model)\n");
    }
    printf("  0. Exit\n");
    print_separator('-', 70);
}

int main(int argc, char *argv[]) {
    int difficulty = 2;
    int use_utxo = 1;
    
    int opt;
    while ((opt = getopt(argc, argv, "d:m:")) != -1) {
        switch (opt) {
            case 'd':
                difficulty = atoi(optarg);
                if (difficulty < 1) difficulty = 1;
                if (difficulty > 4) difficulty = 4;
                break;
            case 'm':
                if (strcmp(optarg, "account") == 0) {
                    use_utxo = 0;
                }
                break;
        }
    }
    
    print_banner();
    printf("⚙ Configuration:\n");
    printf("  Mining Difficulty: %d (requires %d leading zeros)\n", difficulty, difficulty);
    printf("  Transaction Model: %s\n", use_utxo ? "UTXO" : "ACCOUNT");
    printf("  Transaction Fee: %d token per transaction\n", TX_FEE);
    printf("  Block Mining Reward: %d tokens/block\n", BLOCK_REWARD);
    print_separator('=', 70);
    
    void *tx_model;
    if (use_utxo) {
        UTXOModel *utxo = (UTXOModel*)malloc(sizeof(UTXOModel));
        init_utxo_model(utxo);
        tx_model = utxo;
    } else {
        AccountModel *account = (AccountModel*)malloc(sizeof(AccountModel));
        init_account_model(account);
        tx_model = account;
    }
    
    AttendanceSystem system;
    init_attendance_system(&system, tx_model, use_utxo, difficulty);
    
    printf("\n📝 Registering sample students...\n");
    register_student(&system.registry, "S001", "Alice Johnson", "pub_key_alice");
    register_student(&system.registry, "S002", "Bob Smith", "pub_key_bob");
    register_student(&system.registry, "S003", "Carol Davis", "pub_key_carol");
    register_student(&system.registry, "S004", "David Wilson", "pub_key_david");
    register_student(&system.registry, "S005", "Emma Brown", "pub_key_emma");
    
    display_students(&system.registry);
    
    MiningSimulator miner;
    init_mining_simulator(&miner, &system);
    
    char choice[10];
    char input[100];
    
    while (1) {
        print_menu(use_utxo);
        printf("\nEnter choice: ");
        if (fgets(choice, sizeof(choice), stdin) == NULL) break;
        choice[strcspn(choice, "\n")] = '\0';
        
        if (strcmp(choice, "1") == 0) {
            printf("\n--- Mark Attendance ---\n");
            char student_id[MAX_STRING_LEN], course[MAX_STRING_LEN], status[MAX_STRING_LEN];
            
            printf("Student ID: ");
            if (fgets(student_id, sizeof(student_id), stdin) == NULL) break;
            student_id[strcspn(student_id, "\n")] = '\0';
            
            if (!student_exists(&system.registry, student_id)) {
                printf("Error: Student %s not found! Register first (option 9).\n", student_id);
                continue;
            }
            
            printf("Course (e.g., CS101): ");
            if (fgets(course, sizeof(course), stdin) == NULL) break;
            course[strcspn(course, "\n")] = '\0';
            
            printf("Status options: PRESENT (10 tokens), LATE (5 tokens), ABSENT (0 tokens)\n");
            printf("Status: ");
            if (fgets(status, sizeof(status), stdin) == NULL) break;
            status[strcspn(status, "\n")] = '\0';
            
            for (int i = 0; status[i]; i++) {
                status[i] = toupper(status[i]);
            }
            
            if (strcmp(status, "PRESENT") != 0 && strcmp(status, "LATE") != 0 && 
                strcmp(status, "ABSENT") != 0) {
                printf("Error: Invalid status! Use PRESENT, LATE, or ABSENT.\n");
                continue;
            }
            
            char signature[MAX_STRING_LEN];
            char data[MAX_STRING_LEN];
            snprintf(data, sizeof(data), "%s:%s:%s:%ld", 
                     student_id, course, status, get_current_timestamp());
            sha256_string(data, signature);
            
            mark_attendance(&system, student_id, course, status, signature, "mock_pub_key");
            
        } else if (strcmp(choice, "2") == 0) {
            display_pending_pool(&system);
            
        } else if (strcmp(choice, "3") == 0) {
            display_confirmed_records(&system);
            
        } else if (strcmp(choice, "4") == 0) {
            display_balances(&system);
            
        } else if (strcmp(choice, "5") == 0) {
            if (get_pending_count(&system) == 0) {
                printf("\n⚠ No pending blocks to mine. Mark some attendance first (option 1).\n");
            } else {
                solo_mine(&miner);
            }
            
        } else if (strcmp(choice, "6") == 0) {
            if (get_pending_count(&system) == 0) {
                printf("\n⚠ No pending blocks to mine. Mark some attendance first (option 1).\n");
            } else {
                printf("Number of miners (default 3): ");
                if (fgets(input, sizeof(input), stdin) == NULL) break;
                int num = 3;
                if (strlen(input) > 1) {
                    num = atoi(input);
                    if (num < 1) num = 1;
                    if (num > 10) num = 10;
                }
                pool_mine(&miner, num);
            }
            
        } else if (strcmp(choice, "7") == 0) {
            int duration = 3;
            int hashrate = 50;
            
            printf("Rental duration (1-5 rounds, default 3): ");
            if (fgets(input, sizeof(input), stdin) == NULL) break;
            if (strlen(input) > 1) {
                duration = atoi(input);
                if (duration < 1) duration = 1;
                if (duration > 5) duration = 5;
            }
            
            printf("Hashrate (attempts/round, default 50): ");
            if (fgets(input, sizeof(input), stdin) == NULL) break;
            if (strlen(input) > 1) {
                hashrate = atoi(input);
                if (hashrate < 1) hashrate = 1;
            }
            
            cloud_mine(&miner, duration, hashrate);
            
        } else if (strcmp(choice, "8") == 0) {
            printf("\n--- Transfer Tokens ---\n");
            char from_id[MAX_STRING_LEN], to_id[MAX_STRING_LEN];
            int amount;
            
            printf("From Student ID: ");
            if (fgets(from_id, sizeof(from_id), stdin) == NULL) break;
            from_id[strcspn(from_id, "\n")] = '\0';
            
            printf("To Student ID: ");
            if (fgets(to_id, sizeof(to_id), stdin) == NULL) break;
            to_id[strcspn(to_id, "\n")] = '\0';
            
            if (!student_exists(&system.registry, from_id)) {
                printf("Error: Student %s not found!\n", from_id);
                continue;
            }
            if (!student_exists(&system.registry, to_id)) {
                printf("Error: Student %s not found!\n", to_id);
                continue;
            }
            
            printf("Amount to transfer: ");
            if (fgets(input, sizeof(input), stdin) == NULL) break;
            amount = atoi(input);
            if (amount <= 0) {
                printf("Amount must be positive!\n");
                continue;
            }
            
            Transaction tx;
            memset(&tx, 0, sizeof(Transaction));
            int success = 0;
            
            if (use_utxo) {
                if (utxo_create_spending_transaction((UTXOModel*)tx_model, 
                                                       from_id, to_id, amount, &tx)) {
                    if (utxo_apply_transaction((UTXOModel*)tx_model, &tx)) {
                        success = 1;
                    }
                }
            } else {
                if (account_create_spending_transaction((AccountModel*)tx_model,
                                                         from_id, to_id, amount, &tx)) {
                    if (account_apply_transaction((AccountModel*)tx_model, &tx)) {
                        success = 1;
                    }
                }
            }
            
            if (success) {
                printf("✅ Transaction successful!\n");
                printf("   %d tokens transferred from %s to %s\n", amount, from_id, to_id);
                printf("   Fee: %d token\n", TX_FEE);
                printf("   TX ID: %.16s...\n", tx.tx_id);
            } else {
                printf("❌ Transaction failed: Insufficient balance or funds!\n");
                int balance = use_utxo ? utxo_get_balance((UTXOModel*)tx_model, from_id)
                                       : account_get_balance((AccountModel*)tx_model, from_id);
                printf("   Your current balance: %d tokens\n", balance);
                printf("   Required: %d tokens (amount + fee)\n", amount + TX_FEE);
            }
            
        } else if (strcmp(choice, "9") == 0) {
            printf("\n--- Register New Student ---\n");
            char student_id[MAX_STRING_LEN], name[MAX_STRING_LEN];
            
            printf("Student ID: ");
            if (fgets(student_id, sizeof(student_id), stdin) == NULL) break;
            student_id[strcspn(student_id, "\n")] = '\0';
            
            if (student_exists(&system.registry, student_id)) {
                printf("Student %s already exists!\n", student_id);
                continue;
            }
            
            printf("Student Name: ");
            if (fgets(name, sizeof(name), stdin) == NULL) break;
            name[strcspn(name, "\n")] = '\0';
            
            if (strlen(name) == 0) {
                printf("Name cannot be empty!\n");
                continue;
            }
            
            char pub_key[MAX_STRING_LEN];
            snprintf(pub_key, sizeof(pub_key), "pub_key_%s", student_id);
            register_student(&system.registry, student_id, name, pub_key);
            printf("✅ Student %s (%s) registered successfully!\n", student_id, name);
            
        } else if (strcmp(choice, "T") == 0 || strcmp(choice, "t") == 0) {
            if (!use_utxo) {
                char student_id[MAX_STRING_LEN];
                printf("\n--- View Transaction History ---\n");
                printf("Student ID: ");
                if (fgets(student_id, sizeof(student_id), stdin) == NULL) break;
                student_id[strcspn(student_id, "\n")] = '\0';
                account_print_history((AccountModel*)tx_model, student_id);
            } else {
                printf("Invalid choice!\n");
            }
            
        } else if (strcmp(choice, "0") == 0) {
            printf("\n👋 Exiting Blockchain Attendance System...\n");
            printf("Final Summary:\n");
            display_confirmed_records(&system);
            display_balances(&system);
            break;
            
        } else {
            printf("Invalid choice! Please enter 0-9.\n");
        }
    }
    
    if (use_utxo) {
        free_utxo_model((UTXOModel*)tx_model);
        free(tx_model);
    } else {
        free_account_model((AccountModel*)tx_model);
        free(tx_model);
    }
    free_attendance_system(&system);
    
    return 0;
}