CC = clang
BREW_PREFIX := $(shell brew --prefix)
CFLAGS = -Wall -Wextra -O2 -I$(BREW_PREFIX)/include
LDFLAGS = -L$(BREW_PREFIX)/lib -lusb-1.0
TARGET = shanwan-xinput

all: $(TARGET)

$(TARGET): shanwan_xinput.c
	$(CC) $(CFLAGS) -o $(TARGET) shanwan_xinput.c $(LDFLAGS)

clean:
	rm -f $(TARGET)
