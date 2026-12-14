CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
citu: main.cpp lexer.cpp citu.hpp
	$(CXX) $(CXXFLAGS) main.cpp lexer.cpp -o citu
.PHONY: test
test: citu
	bash test.sh
