CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -Werror -std=c++17 -pthread -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

TARGETS := uaf_target uaf_fixed deadlock_target deadlock_fixed dangling_callback_target dangling_callback_fixed

all: $(TARGETS)

%: src/%.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f $(TARGETS) *.o

.PHONY: all clean
