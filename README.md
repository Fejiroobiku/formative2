# Blockchain-Based Attendance System with Mining
A C implementation of a blockchain attendance system where marking attendance generates token transactions that must be confirmed through mining (Proof-of-Work) before being added to the chain.
## Overview
This project simulates a blockchain-based attendance tracking system. Students earn tokens based on their attendance status, and these transactions are processed using two different transaction models (UTXO and Account-based). All transactions require mining to be confirmed on the blockchain.
## Features
- **Attendance Tracking**:   - PRESENT → 10 tokens  - LATE → 5 tokens  - ABSENT → 0 tokens- **Two Transaction Models**: UTXO and Account-based balance systems- **Three Mining Modes**:  - Solo Mining  - Pool Mining (2% fee)  - Cloud Mining (rental-based)- **Proof-of-Work**: Configurable difficulty (1–4 leading zeros)- **Transaction Fee**: 1 token per transaction
## Requirements
- GCC compiler- Make
## Quick Start
```bash# Clone and buildcd blockchain_attendancemake clean && make
# Run with default settings (UTXO model, difficulty 2)./blockchain_attendance
# Run with Account model./blockchain_attendance -m account
# Run with difficulty 3./blockchain_attendance -d 3
# Run with Account model and difficulty 4./blockchain_attendance -m account -d 4Usage
Mark attendance → Block added to pending pool
Mine (Solo / Pool / Cloud) → Block confirmed, tokens credited
View balances → See earned tokens
Transfer tokens → Send tokens to other students
File Structureblockchain_attendance/├── main.c
  # Main menu & CLI├── crypto.c/h
 # SHA-256 hashing├── blockchain.c/h   # Block & chain management├── transaction.c/h  # UTXO & Account models├── attendance.c/h   # Pending pool & attendance├── mining.c/h       # Solo/Pool/Cloud mining├── student.c/h      # Student registry├── utils.c/h        # Helper functions└── Makefile         # Build configurationDemo OutputStudent Balances after mining:  S001 (Alice): 9 tokens  S002 (Bob):   4 tokens
Solo Mining: 342 attempts, nonce=342Pool
 Mining: 3 miners, 2% fee, hash rate distributionCloud Mining: 3 rounds, net profit calculationCommand Line Optionsbash-d <1-4>   # Mining difficulty (default: 2)-m <model> # Transaction model: utxo or account (default: utxo)Clean Buildbashmake cleanmake
