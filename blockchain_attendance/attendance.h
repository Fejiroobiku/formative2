#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#include "blockchain.h"
#include "student.h"
#include "transaction.h"

#define BLOCK_REWARD 50
#define MAX_PENDING_BLOCKS 100

typedef struct {
    StudentRegistry registry;
    void *transaction_model;
    int is_utxo_model;
    Blockchain *blockchain;
    Block *pending_pool[MAX_PENDING_BLOCKS];
    int pending_count;
    int difficulty;
} AttendanceSystem;

// Initialize attendance system
void init_attendance_system(AttendanceSystem *system, void *tx_model, 
                            int is_utxo, int difficulty);

// Mark attendance (adds to pending pool)
Block* mark_attendance(AttendanceSystem *system, const char *student_id,
                        const char *course, const char *status,
                        const char *signature, const char *public_key);

// Display pending pool
void display_pending_pool(AttendanceSystem *system);

// Display confirmed records
void display_confirmed_records(AttendanceSystem *system);

// Display balances
void display_balances(AttendanceSystem *system);

// Confirm pending blocks (mine them)
int confirm_pending_blocks(AttendanceSystem *system, Block **confirmed_blocks);

// Get pending count
int get_pending_count(AttendanceSystem *system);

// Free attendance system
void free_attendance_system(AttendanceSystem *system);

#endif