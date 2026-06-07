#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include "utils.h"

typedef struct Block {
    int index;
    long timestamp;
    char student_id[MAX_STRING_LEN];
    char student_name[MAX_STRING_LEN];
    char course[MAX_STRING_LEN];
    char attendance_status[MAX_STRING_LEN];
    int token_reward;
    char transaction_id[MAX_TX_ID_LEN];
    char previous_hash[MAX_HASH_LEN];
    int nonce;
    char hash[MAX_HASH_LEN];
    char signature[MAX_STRING_LEN];
    char public_key[MAX_STRING_LEN];
    struct Block *next;
} Block;

typedef struct {
    Block *head;
    Block *tail;
    int length;
    int difficulty;
} Blockchain;

// Initialize blockchain
void init_blockchain(Blockchain *chain, int difficulty);

// Create genesis block
void create_genesis_block(Blockchain *chain);

// Compute block hash
void compute_block_hash(Block *block, char *output);

// Mine block (proof of work)
int mine_block(Block *block, int difficulty);

// Add block to chain
int add_block(Blockchain *chain, Block *block);

// Get latest block
Block* get_latest_block(Blockchain *chain);

// Validate block
int is_block_valid(Block *block, int difficulty);

// Free blockchain
void free_blockchain(Blockchain *chain);

// Display blockchain
void display_blockchain(Blockchain *chain);

#endif