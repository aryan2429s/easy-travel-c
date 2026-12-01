CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -Ibackend -Ifrontend -Itest
LDFLAGS = -lm

SRC = backend/storage.c \
      backend/auth.c \
      backend/crowd_engine.c \
      backend/concession.c \
      backend/travel_planner.c \
      frontend/ui.c \
      frontend/passenger_view.c \
      frontend/driver_view.c \
      frontend/conductor_view.c \
      frontend/admin_view.c \
      test/test_suite.c \
      main.c

TARGET = easy_travel.exe

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

test: $(TARGET)
	./$(TARGET) --test

.PHONY: all clean test
