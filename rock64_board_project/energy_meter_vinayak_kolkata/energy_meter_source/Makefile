CC = gcc
CFLAGS = -Wall
LIBS = -lmodbus -lpthread -lcjson -lpaho-mqtt3c

TARGET = energymeter_reader

SRC = \
	main.c \
	config.c \
	mqtt.c \
	jsonify.c \
	boodskap.c \
	energy_meter_data_read.c

all:
	$(CC) -o $(TARGET) $(SRC) $(CFLAGS) $(LIBS)

run:
	./$(TARGET)

clean:
	rm -f $(TARGET)
