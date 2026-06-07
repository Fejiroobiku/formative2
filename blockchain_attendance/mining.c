#include "mining.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int get_random_int(int min, int max) {
    return min + rand() % (max - min + 1);
}

void init_mining_simulator(MiningSimulator *simulator, AttendanceSystem *system) {
    simulator->system = system;
}

int solo_mine(MiningSimulator *simulator) {
    printf("\n");
    print_separator('=', 70);
    printf("👤 SOLO MINING MODE\n");
    print_separator('=', 70);
    printf("  Mining Difficulty: %d (requires %d leading zeros)\n", 
           simulator->system->difficulty, simulator->system->difficulty);
    printf("  Block Reward per block: %d tokens\n", BLOCK_REWARD);
    printf("  Pending blocks to mine: %d\n", get_pending_count(simulator->system));
    print_separator('-', 70);
    
    if (get_pending_count(simulator->system) == 0) {
        printf("  No pending blocks to mine.\n");
        return 0;
    }
    
    Block *confirmed_blocks[MAX_PENDING_BLOCKS];
    int confirmed = confirm_pending_blocks(simulator->system, confirmed_blocks);
    
    int total_reward = confirmed * BLOCK_REWARD;
    printf("\n📊 Solo Mining Summary:\n");
    printf("  Blocks confirmed: %d\n", confirmed);
    printf("  Total mining reward: %d tokens\n", total_reward);
    printf("  Mining reward per block: %d tokens\n", BLOCK_REWARD);
    print_separator('=', 70);
    
    return confirmed;
}

void pool_mine(MiningSimulator *simulator, int num_miners) {
    printf("\n");
    print_separator('=', 70);
    printf("👥 POOL MINING MODE\n");
    print_separator('=', 70);
    
    float POOL_FEE = 0.02;
    
    if (get_pending_count(simulator->system) == 0) {
        printf("  No pending blocks to mine.\n");
        return;
    }
    
    printf("  Number of miners: %d\n", num_miners);
    printf("  Pool fee: %.0f%%\n", POOL_FEE * 100);
    printf("  Blocks to mine: %d\n", get_pending_count(simulator->system));
    printf("  Block reward: %d tokens/block\n", BLOCK_REWARD);
    print_separator('-', 70);
    
    srand((unsigned int)time(NULL));
    
    typedef struct {
        char id[20];
        int attempts;
        float reward;
    } Miner;
    
    Miner *miners = (Miner*)malloc(num_miners * sizeof(Miner));
    int total_attempts = 0;
    
    for (int i = 0; i < num_miners; i++) {
        snprintf(miners[i].id, sizeof(miners[i].id), "Miner_%d", i+1);
        miners[i].attempts = get_random_int(10, 100);
        miners[i].reward = 0.0f;
        total_attempts += miners[i].attempts;
    }
    
    int total_blocks = get_pending_count(simulator->system);
    float total_reward = total_blocks * BLOCK_REWARD;
    float pool_fee_amount = total_reward * POOL_FEE;
    float reward_after_fee = total_reward - pool_fee_amount;
    
    for (int i = 0; i < num_miners; i++) {
        float share = (float)miners[i].attempts / total_attempts;
        miners[i].reward = reward_after_fee * share;
    }
    
    printf("\n  📊 REWARD DISTRIBUTION TABLE\n");
    printf("  %-12s %-10s %-10s %-18s\n", "Miner ID", "Attempts", "Share %", "Reward (tokens)");
    printf("  ");
    print_separator('-', 50);
    
    for (int i = 0; i < num_miners; i++) {
        float share_pct = (float)miners[i].attempts / total_attempts * 100;
        printf("  %-12s %-10d %-9.2f%% %-18.2f\n", 
               miners[i].id, miners[i].attempts, share_pct, miners[i].reward);
    }
    printf("  ");
    print_separator('-', 50);
    printf("  %-12s %-10s %-10s %-18.2f\n", "Pool Fee", "", "", pool_fee_amount);
    printf("  %-12s %-10d %-10s %-18.2f\n", "TOTAL", total_attempts, "100.00%", total_reward);
    print_separator('=', 70);
    
    printf("\n  ⛏ Mining blocks with pool hashrate...\n");
    Block *confirmed_blocks[MAX_PENDING_BLOCKS];
    confirm_pending_blocks(simulator->system, confirmed_blocks);
    
    free(miners);
}

void cloud_mine(MiningSimulator *simulator, int rental_duration, int hashrate) {
    printf("\n");
    print_separator('=', 70);
    printf("☁ CLOUD MINING MODE\n");
    print_separator('=', 70);
    
    float RENTAL_FEE_PER_ROUND = 10.0f;
    float MAINTENANCE_FEE_PCT = 0.05f;
    
    printf("  Rental Duration: %d rounds\n", rental_duration);
    printf("  Hashrate: %d attempts/round\n", hashrate);
    printf("  Rental Fee per round: %.0f tokens\n", RENTAL_FEE_PER_ROUND);
    printf("  Maintenance Fee: %.0f%% of gross earnings\n", MAINTENANCE_FEE_PCT * 100);
    printf("  Block Reward per block: %d tokens\n", BLOCK_REWARD);
    print_separator('-', 70);
    
    srand((unsigned int)time(NULL));
    
    float cumulative_gross = 0;
    float cumulative_fees = 0;
    float cumulative_net = 0;
    int warning_shown = 0;
    
    printf("\n  📊 ROUND-BY-ROUND BREAKDOWN\n");
    printf("  %-8s %-8s %-12s %-12s %-12s %-12s\n", 
           "Round", "Blocks", "Gross", "Rental Fee", "Maintenance", "Net");
    printf("  ");
    print_separator('-', 70);
    
    for (int round_num = 1; round_num <= rental_duration; round_num++) {
        float prob_per_attempt = 1.0f / (1 << (simulator->system->difficulty * 4));
        
        int blocks_found;
        float r = (float)rand() / RAND_MAX;
        if (r < 0.6) blocks_found = 0;
        else if (r < 0.85) blocks_found = 1;
        else blocks_found = 2;
        
        float gross_earnings = blocks_found * BLOCK_REWARD;
        float maintenance = gross_earnings * MAINTENANCE_FEE_PCT;
        float total_fees = RENTAL_FEE_PER_ROUND + maintenance;
        float net_earnings = gross_earnings - total_fees;
        
        cumulative_gross += gross_earnings;
        cumulative_fees += total_fees;
        cumulative_net += net_earnings;
        
        printf("  %-8d %-8d %-12.2f %-12.2f %-12.2f %-12.2f\n",
               round_num, blocks_found, gross_earnings, 
               RENTAL_FEE_PER_ROUND, maintenance, net_earnings);
        
        if (cumulative_net < 0 && !warning_shown) {
            printf("\n  ⚠ WARNING: Cumulative net profit is negative at round %d!\n", round_num);
            warning_shown = 1;
        }
    }
    
    printf("  ");
    print_separator('-', 70);
    printf("  %-8s %-8s %-12.2f %-12.2f %-12s %-12.2f\n", 
           "TOTAL", "", cumulative_gross, cumulative_fees, "", cumulative_net);
    print_separator('=', 70);
    
    printf("\n📊 Cloud Mining Summary:\n");
    printf("  Total Gross Earnings: %.2f tokens\n", cumulative_gross);
    printf("  Total Fees Paid: %.2f tokens\n", cumulative_fees);
    printf("    - Rental fees: %.2f tokens\n", rental_duration * RENTAL_FEE_PER_ROUND);
    printf("    - Maintenance fees: %.2f tokens\n", cumulative_fees - (rental_duration * RENTAL_FEE_PER_ROUND));
    printf("  Net Profit: %.2f tokens\n", cumulative_net);
    
    if (cumulative_net < 0) {
        printf("  ⚠ WARNING: This cloud mining rental is UNPROFITABLE!\n");
    } else {
        printf("  ✓ This cloud mining rental is profitable.\n");
    }
    print_separator('=', 70);
}