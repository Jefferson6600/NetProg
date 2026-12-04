CXX      = g++
CXXFLAGS = -Wall -Wextra -Wpedantic -O2 -std=c++17
TARGET   = daytime_udp
SRC      = daytime_udp.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
