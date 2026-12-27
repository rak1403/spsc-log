CXX      := g++
COMMON   := -std=c++14 -Wall -Wextra -Iinclude -pthread
SRCS     := $(wildcard src/*.cpp)

asan:
	$(CXX) $(COMMON) -O1 -g -fsanitize=address,undefined $(TEST) $(SRCS) -o build_asan

tsan:
	$(CXX) $(COMMON) -O1 -g -fsanitize=thread $(TEST) $(SRCS) -o build_tsan

release:
	$(CXX) $(COMMON) -O3 -DNDEBUG $(TEST) $(SRCS) -o build_release

clean:
	rm -f build_asan build_tsan build_release
