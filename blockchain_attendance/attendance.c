#include "attendance.h"
#include "crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void init_attendance_system(AttendanceSystem *system, void *tx_model, 
                            int is_utxo, int difficulty) {
    init_student_registry(&system->registry);
    system->transaction_model = tx_model;
    system->is_utxo_model = is_utxo;
    system->difficulty = difficulty;
    system->pending_count = 0;
    
    system->blockchain = (Blockchain*)malloc(sizeof(Blockchain));
    init_blockchain(system->blockchain, difficulty);
    
    for (int i = 0; i < MAX_PENDING_BLOCKS; i++) {
        system->pending_pool[i] = NULL;
    }
}

Block* mark_attendance(AttendanceSystem *system, const char *student_id,
                        const char *course, const char *status,
                        const char *signature, const char *public_key) {
    Student *student = get_student(&system->registry, student_id);
    if (!student) {
        printf("Error: Student %s not registered!\n", student_id);
        return NULL;
    }
    
    int token_reward = 0;
    char status_upper[MAX_STRING_LEN];
    safe_strcpy(status_upper, status, MAX_STRING_LEN);
    
    // Convert to uppercase
    for (int i = 0; status_upper[i]; i++) {
        status_upper[i] = toupper(status_upper[i]);
    }
    
    if (strcmp(status_upper, "PRESENT") == 0) {
        token_reward = 10;
    } else if (strcmp(status_upper, "LATE") == 0) {
        token_reward = 5;
    } else if (strcmp(status_upper, "ABSENT") == 0) {
        token_reward = 0;
    } else {
        printf("Error: Invalid status '%s'. Use PRESENT, LATE, or ABSENT.\n", status);
        return NULL;
    }
    
    char attendance_data[MAX_STRING_LEN];
    snprintf(attendance_data, sizeof(attendance_data), "%s:%s:%s:%ld",
             student_id, course, status_upper, get_current_timestamp());
    
    if (!verify_student_signature(&system->registry, student_id, attendance_data, signature)) {
        printf("Warning: Signature verification failed!\n");
    }
    
    char tx_id[MAX_TX_ID_LEN];
    generate_transaction_id(student_id, status_upper, get_current_timestamp(), tx_id);
    
    Block *new_block = (Block*)malloc(sizeof(Block));
    memset(new_block, 0, sizeof(Block));
    
    new_block->index = system->blockchain->length + system->pending_count;
    new_block->timestamp = get_current_timestamp();
    safe_strcpy(new_block->student_id, student_id, MAX_STRING_LEN);
    safe_strcpy(new_block->student_name, student->name, MAX_STRING_LEN);
    safe_strcpy(new_block->course, course, MAX_STRING_LEN);
    safe_strcpy(new_block->attendance_status, status_upper, MAX_STRING_LEN);
    new_block->token_reward = token_reward;
    safe_strcpy(new_block->transaction_id, tx_id, MAX_TX_ID_LEN);
    safe_strcpy(new_block->previous_hash, "", MAX_HASH_LEN);
    new_block->nonce = 0;
    safe_strcpy(new_block->hash, "", MAX_HASH_LEN);
    safe_strcpy(new_block->signature, signature, MAX_STRING_LEN);
    safe_strcpy(new_block->public_key, public_key, MAX_STRING_LEN);
    new_block->next = NULL;
    
    if (system->pending_count < MAX_PENDING_BLOCKS) {
        system->pending_pool[system->pending_count] = new_block;
        system->pending_count++;
        printf("✓ Attendance recorded for %s (%s) - %s - Reward: %d tokens - Added to pending pool\n",
               student->name, student_id, status_upper, token_reward);
        return new_block;
    } else {
        printf("Error: Pending pool is full!\n");
        free(new_block);
        return NULL;
    }
}

void display_pending_pool(AttendanceSystem *system) {
    printf("\n");
    print_separator('=', 70);
    printf("📋 PENDING ATTENDANCE BLOCKS (Awaiting Mining Confirmation)\n");
    print_separator('=', 70);
    
    if (system->pending_count == 0) {
        printf("  ⚠ No pending blocks.\n");
    } else {
        printf("  Total pending: %d blocks\n\n", system->pending_count);
        for (int i = 0; i < system->pending_count; i++) {
            Block *b = system->pending_pool[i];
            printf("  %d. %s (%s)\n", i+1, b->student_name, b->student_id);
            printf("     Course: %s | Status: %s | Reward: %d tokens\n",
                   b->course, b->attendance_status, b->token_reward);
            printf("     TX ID: %.16s...\n", b->transaction_id);
        }
    }
    print_separator('=', 70);
}

void display_confirmed_records(AttendanceSystem *system) {
    printf("\n");
    print_separator('=', 70);
    printf("✅ CONFIRMED ATTENDANCE RECORDS (On-Chain)\n");
    print_separator('=', 70);
    
    Block *current = system->blockchain->head;
    int count = 0;
    while (current) {
        if (current->index > 0) {
            int valid = is_block_valid(current, system->difficulty);
            printf("  Block #%d: %s (%s)\n", current->index, current->student_name, current->student_id);
            printf("    Course: %s | Status: %s | Reward: %d tokens\n",
                   current->course, current->attendance_status, current->token_reward);
            printf("    Hash: %.16s... | Valid: %s\n", current->hash, valid ? "✓" : "✗");
            count++;
        }
        current = current->next;
    }
    
    if (count == 0) {
        printf("  No confirmed attendance records yet.\n");
    }
    print_separator('=', 70);
}

void display_balances(AttendanceSystem *system) {
    printf("\n");
    print_separator('=', 70);
    printf("💰 STUDENT TOKEN BALANCES\n");
    print_separator('=', 70);
    
    for (int i = 0; i < system->registry.count; i++) {
        int balance;
        if (system->is_utxo_model) {
            balance = utxo_get_balance((UTXOModel*)system->transaction_model, 
                                        system->registry.students[i].student_id);
        } else {
            balance = account_get_balance((AccountModel*)system->transaction_model,
                                           system->registry.students[i].student_id);
        }
        printf("  %s (%s): %d tokens\n", 
               system->registry.students[i].student_id,
               system->registry.students[i].name, balance);
    }
    print_separator('=', 70);
    
    if (system->is_utxo_model) {
        utxo_display_set((UTXOModel*)system->transaction_model);
    }
}

int confirm_pending_blocks(AttendanceSystem *system, Block **confirmed_blocks) {
    if (system->pending_count == 0) {
        printf("No pending blocks to confirm.\n");
        return 0;
    }
    
    printf("\n");
    print_separator('=', 70);
    printf("🪙 MINING %d BLOCKS\n", system->pending_count);
    print_separator('=', 70);
    
    int confirmed_count = 0;
    
    for (int i = 0; i < system->pending_count; i++) {
        Block *block = system->pending_pool[i];
        
        printf("\n--- Processing block for %s ---\n", block->student_name);
        
        if (block->token_reward > 0) {
            Transaction tx;
            memset(&tx, 0, sizeof(Transaction));
            
            if (system->is_utxo_model) {
                utxo_create_reward_transaction((UTXOModel*)system->transaction_model,
                                                block->student_id, block->token_reward,
                                                block->timestamp, &tx);
                if (utxo_apply_transaction((UTXOModel*)system->transaction_model, &tx)) {
                    safe_strcpy(block->transaction_id, tx.tx_id, MAX_TX_ID_LEN);
                    printf("  ✓ Reward transaction created: %d tokens (fee: %d)\n",
                           block->token_reward, tx.fee);
                }
            } else {
                account_create_reward_transaction((AccountModel*)system->transaction_model,
                                                   block->student_id, block->token_reward,
                                                   block->timestamp, &tx);
                if (account_apply_transaction((AccountModel*)system->transaction_model, &tx)) {
                    safe_strcpy(block->transaction_id, tx.tx_id, MAX_TX_ID_LEN);
                    printf("  ✓ Reward transaction created: %d tokens (fee: %d)\n",
                           block->token_reward, tx.fee);
                }
            }
        } else {
            printf("  No reward for ABSENT attendance\n");
        }
        
        int attempts = mine_block(block, system->difficulty);
        printf("  ⛏ Mining: %d attempts, nonce=%d\n", attempts, block->nonce);
        printf("  Hash: %.20s...\n", block->hash);
        
        block->previous_hash[0] = '\0';
        if (add_block(system->blockchain, block)) {
            confirmed_blocks[confirmed_count] = block;
            confirmed_count++;
            printf("  ✓ Block #%d confirmed! Mining reward: %d tokens\n", 
                   block->index, BLOCK_REWARD);
        }
    }
    
    for (int i = 0; i < confirmed_count; i++) {
        for (int j = 0; j < system->pending_count; j++) {
            if (system->pending_pool[j] == confirmed_blocks[i]) {
                for (int k = j; k < system->pending_count - 1; k++) {
                    system->pending_pool[k] = system->pending_pool[k + 1];
                }
                system->pending_pool[system->pending_count - 1] = NULL;
                system->pending_count--;
                break;
            }
        }
    }
    
    printf("\n");
    print_separator('=', 70);
    printf("✅ Mining complete! Confirmed %d blocks\n", confirmed_count);
    print_separator('=', 70);
    
    return confirmed_count;
}

int get_pending_count(AttendanceSystem *system) {
    return system->pending_count;
}

void free_attendance_system(AttendanceSystem *system) {
    for (int i = 0; i < system->pending_count; i++) {
        if (system->pending_pool[i]) {
            free(system->pending_pool[i]);
        }
    }
    free_blockchain(system->blockchain);
    free(system->blockchain);
}