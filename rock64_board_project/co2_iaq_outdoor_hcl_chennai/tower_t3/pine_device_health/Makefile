# Compiler to use
CC = gcc

# Compiler flags
CFLAGS = -Wall -O2 -o.

# Linker flags
LDFLAGS = -lpaho-mqtt3c -lcjson -pthread

# Target executable name
TARGET = devicehealth

# Source files
SOURCES = main.c system_info.c jsonify.c mqtt.c device.c log.c 

# Object files (generated from source files)
OBJECTS = $(SOURCES:.c=.o)

# Header files
HEADERS = system_info.h device.h jsonify.h mqtt.h log.hy

# Default target
all: $(TARGET)

# Link object files to create the executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

# Compile source files to object files
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up object files and executable
clean:
	rm -f $(OBJECTS) $(TARGET)

# Phony targets (not associated with files)
.PHONY: all clean
