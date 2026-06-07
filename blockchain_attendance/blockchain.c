#include "blockchain.h"
#include "crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void compute_block_hash(Block *block, char *output) {
    char buffer[1024];
    snprintf(buffer, sizeof(buffer), 
             "%d:%ld:%s:%s:%s:%s:%d:%s:%s:%d",
             block->index, block->timestamp, block->student_id,
             block->student_name, block->course, block->attendance_status,
             block->token_reward, block->transaction_id, block->previous_hash,
             block->nonce);
    sha256_string(buffer, output);
}

int mine_block(Block *block, int difficulty) {
    char target[MAX_HASH_LEN];
    int attempts = 0;
    
    // Create target string (difficulty leading zeros)
    memset(target, '0', difficulty);
    target[difficulty] = '\0';
    
    while (1) {
        compute_block_hash(block, block->hash);
        
        // Check if hash meets difficulty
        if (strncmp(block->hash, target, difficulty) == 0) {
            break;
        }
        
        block->nonce++;
        attempts++;
        
        // Safety limit
        if (attempts > 1000000) {
            printf("Warning: Mining exceeded 1,000,000 attempts\n");
            break;
        }
    }
    
    return attempts;
}

int is_block_valid(Block *block, int difficulty) {
    char computed_hash[MAX_HASH_LEN];
    char target[MAX_HASH_LEN];
    
    // Check difficulty
    memset(target, '0', difficulty);
    target[difficulty] = '\0';
    
    if (strncmp(block->hash, target, difficulty) != 0) {
        return 0;
    }
    
    // Verify hash matches block content
    compute_block_hash(block, computed_hash);
    return strcmp(block->hash, computed_hash) == 0;
}

void init_blockchain(Blockchain *chain, int difficulty) {
    chain->head = NULL;
    chain->tail = NULL;
    chain->length = 0;
    chain->difficulty = difficulty;
    create_genesis_block(chain);
}

void create_genesis_block(Blockchain *chain) {
    Block *genesis = (Block*)malloc(sizeof(Block));
    memset(genesis, 0, sizeof(Block));
    
    genesis->index = 0;
    genesis->timestamp = get_current_timestamp();
    safe_strcpy(genesis->student_id, "GENESIS", MAX_STRING_LEN);
    safe_strcpy(genesis->student_name, "GENESIS", MAX_STRING_LEN);
    safe_strcpy(genesis->course, "GENESIS", MAX_STRING_LEN);
    safe_strcpy(genesis->attendance_status, "GENESIS", MAX_STRING_LEN);
    genesis->token_reward = 0;
    safe_strcpy(genesis->transaction_id, "0", MAX_TX_ID_LEN);
    safe_strcpy(genesis->previous_hash, "0", MAX_HASH_LEN);
    genesis->nonce = 0;
    safe_strcpy(genesis->hash, "", MAX_HASH_LEN);
    
    compute_block_hash(genesis, genesis->hash);
    
    genesis->next = NULL;
    chain->head = genesis;
    chain->tail = genesis;
    chain->length = 1;
}

int add_block(Blockchain *chain, Block *block) {
    if (!is_block_valid(block, chain->difficulty)) {
        return 0;
    }
    
    // Update previous hash
    Block *latest = get_latest_block(chain);
    safe_strcpy(block->previous_hash, latest->hash, MAX_HASH_LEN);
    
    // Recompute hash with correct previous hash
    compute_block_hash(block, block->hash);
    
    if (!is_block_valid(block, chain->difficulty)) {
        return 0;
    }
    
    block->next = NULL;
    chain->tail->next = block;
    chain->tail = block;
    chain->length++;
    
    return 1;
}

Block* get_latest_block(Blockchain *chain) {
    return chain->tail;
}

void free_blockchain(Blockchain *chain) {
    Block *current = chain->head;
    while (current) {
        Block *next = current->next;
        free(current);
        current = next;
    }
    chain->head = NULL;
    chain->tail = NULL;
    chain->length = 0;
}

void display_blockchain(Blockchain *chain) {
    printf("\n");
    print_separator('=', 70);
    printf("CONFIRMED BLOCKCHAIN\n");
    print_separator('=', 70);
    
    Block *current = chain->head;
    int count = 0;
    while (current) {
        if (current->index > 0) {
            printf("  Block #%d: %s - %s - %s - Reward: %d tokens\n",
                   current->index, current->student_name, current->course,
                   current->attendance_status, current->token_reward);
            printf("    Hash: %.16s... (Nonce: %d)\n", current->hash, current->nonce);
            count++;
        }
        current = current->next;
    }
    
    if (count == 0) {
        printf("  No confirmed attendance records yet.\n");
    }
    print_separator('=', 70);
}