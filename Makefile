CC = gcc
CFLAGS = -Wall -Wextra -g -I./include $(shell /opt/homebrew/opt/mysql/bin/mysql_config --cflags)
LDFLAGS = -L/opt/homebrew/opt/mysql/lib -L/opt/homebrew/lib -lmysqlclient -lz -lssl -lcrypto -lresolv

# Directories
SRC_DIR = src
CLIENT_DIR = client
INCLUDE_DIR = include
BUILD_DIR = build
BIN_DIR = bin

# Source files
SERVER_SOURCES = $(wildcard $(SRC_DIR)/*.c)
CLIENT_SOURCES = $(wildcard $(CLIENT_DIR)/*.c)

# Object files
SERVER_OBJECTS = $(SERVER_SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
CLIENT_OBJECTS = $(CLIENT_SOURCES:$(CLIENT_DIR)/%.c=$(BUILD_DIR)/client_%.o)

# Executables
SERVER_BIN = $(BIN_DIR)/server
CLIENT_BIN = $(BIN_DIR)/client

# Default target
all: directories $(SERVER_BIN) $(CLIENT_BIN)

# Create directories
directories:
	@mkdir -p $(BUILD_DIR) $(BIN_DIR) data

# Server binary
$(SERVER_BIN): $(SERVER_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo " Server built successfully"

# Client binary
$(CLIENT_BIN): $(CLIENT_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo " Client built successfully"

# Compile server source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Compile client source files
$(BUILD_DIR)/client_%.o: $(CLIENT_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo " Cleaned build artifacts"

# Clean data files (use with caution!)
clean-data:
	rm -rf data
	@echo " Cleaned data files"

# Full clean
distclean: clean clean-data

# Run server
run-server: $(SERVER_BIN)
	./$(SERVER_BIN)

# Run client
run-client: $(CLIENT_BIN)
	./$(CLIENT_BIN)

# Run tests
test: directories
	$(CC) $(CFLAGS) -o $(BIN_DIR)/test_validation tests/test_validation.c $(LDFLAGS)
	@echo "--- Running Unit Tests ---"
	./$(BIN_DIR)/test_validation
	@echo "--------------------------"

# Help
help:
	@echo "Available targets:"
	@echo "  all          - Build both server and client (default)"
	@echo "  server       - Build only server"
	@echo "  client       - Build only client"
	@echo "  clean        - Remove build artifacts"
	@echo "  clean-data   - Remove data files"
	@echo "  distclean    - Remove everything"
	@echo "  run-server   - Build and run server"
	@echo "  run-client   - Build and run client"
	@echo "  help         - Show this help message"

.PHONY: all directories clean clean-data distclean run-server run-client test help
