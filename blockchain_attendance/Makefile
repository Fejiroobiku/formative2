CC = gcc
CFLAGS = -Wall -Wextra -O2 -g
LDFLAGS = -lm

TARGET = blockchain_attendance
SRCS = main.c crypto.c utils.c student.c blockchain.c transaction.c attendance.c mining.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

run_utxo: $(TARGET)
	./$(TARGET) -m utxo -d 2

run_account: $(TARGET)
	./$(TARGET) -m account -d 2

run_difficulty3: $(TARGET)
	./$(TARGET) -d 3

help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all           - Build the program (default)"
	@echo "  clean         - Remove object files and executable"
	@echo "  run           - Run with default settings"
	@echo "  run_utxo      - Run with UTXO model, difficulty 2"
	@echo "  run_account   - Run with Account model, difficulty 2"
	@echo "  run_difficulty3 - Run with difficulty 3"
	@echo ""
	@echo "Or run directly: ./$(TARGET) [options]"
	@echo "Options:"
	@echo "  -d <1-4>      - Set mining difficulty (default: 2)"
	@echo "  -m <utxo|account> - Select transaction model (default: utxo)"

.PHONY: all clean run run_utxo run_account run_difficulty3 help