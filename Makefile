CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
citu: main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp linker.cpp linker.hpp semantic.hpp codegen.hpp optimizer1.hpp optimizer2.hpp citu.hpp
	$(CXX) $(CXXFLAGS) main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp linker.cpp -o citu
.PHONY: test
test: citu
	bash test.sh
