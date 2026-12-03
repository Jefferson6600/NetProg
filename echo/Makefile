CXX      = g++
CXXFLAGS = -Wall -Wextra -Wpedantic -O2 -std=c++17
TARGET   = echo_tcp_server
SRC      = echo_tcp_server.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
