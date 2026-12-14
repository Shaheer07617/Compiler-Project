CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
citu: main.cpp lexer.cpp parser.cpp citu.hpp
	$(CXX) $(CXXFLAGS) main.cpp lexer.cpp parser.cpp -o citu
.PHONY: test
test: citu
	bash test.sh
