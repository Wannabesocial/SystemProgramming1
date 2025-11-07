# C compiler we use
CXX = gcc

CXXFLAGS = -Iinclude

# Output filename after compilation 
MANAGER = fss_manager

WORKER = worker

CONSOLE = fss_console

# Directory for object files
OBJ_DIR = obj

# Derectory for LOGS
LOGS_DIR = logs

# Directory for FIFOs
FIFOs_DIR = tools

# Source files (without ffc_manager.c)
SRC = src/link_list.c\
		src/queue.c\
		src/utils.c\
		src/ipc.c\
		src/log.c\
		src/worker_info.c\
		src/modifier.c\
		src/console.c

# Create object file names for each source file
OBJ = $(SRC:src/%.c=$(OBJ_DIR)/%.o)

# Main target
all: $(MANAGER) $(WORKER) $(CONSOLE) $(FIFOs_DIR)

# Create the directory that will keep the FIFOs files (ffs_in, ffs_out)
$(FIFOs_DIR):
	mkdir -p $(FIFOs_DIR)

# Build (fss_manager) executable
$(MANAGER): fss_manager.c $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(MANAGER) fss_manager.c $(OBJ)

# Build (worker) executable
$(WORKER): worker.c $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(WORKER) worker.c $(OBJ)

# Build (fss_console) executable
$(CONSOLE): fss_console.c $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(CONSOLE) fss_console.c $(OBJ)

# Build object files (without server.c)
$(OBJ_DIR)/%.o: src/%.c
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Run (ffs_manager) executable
run: $(MANAGER)
	./$(MANAGER)

# Clean up object files and executables
clean:
	rm -rf $(MANAGER) $(WORKER) $(CONSOLE) $(OBJ_DIR) $(FIFOs_DIR)/* $(FIFOs_DIR)