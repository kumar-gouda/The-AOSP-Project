CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -Werror -std=c++17 -pthread -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

TARGETS := uaf_target uaf_fixed deadlock_target deadlock_fixed dangling_callback_target dangling_callback_fixed
TSAN_DIR := build/make-tsan
TSAN_CXXFLAGS ?= -Wall -Wextra -Werror -std=c++17 -pthread -O1 -g -fsanitize=thread -fno-omit-frame-pointer

all: $(TARGETS)

%: src/%.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

tsan: $(addprefix $(TSAN_DIR)/,$(TARGETS))

$(TSAN_DIR)/%: src/%.cpp
	@mkdir -p $(TSAN_DIR)
	$(CXX) $(TSAN_CXXFLAGS) $< -o $@

clean:
	rm -f $(TARGETS) *.o
	rm -rf $(TSAN_DIR)

.PHONY: all tsan clean
