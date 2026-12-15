#include "linker.hpp"
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

extern char** environ;
namespace native {
namespace fs = std::filesystem;

// Pass each argument separately so spaces and shell punctuation remain literal.
// Write to a temporary file before replacing a successful earlier build.
static void invoke(std::string stage, std::vector<std::string> args,
                   const std::string& output) {
    const auto temp = output + ".tmp." + std::to_string(getpid());
    args.insert(args.end(), {"-o",temp});
    std::vector<char*> argv;
    for (auto& arg : args) argv.push_back(arg.data());
    argv.push_back(nullptr);
    pid_t pid;
    int error = posix_spawnp(&pid,argv[0],nullptr,nullptr,argv.data(),environ);
    if (error) throw std::runtime_error(stage+": cannot start g++: "+std::strerror(error));
    int status;
    pid_t result;
    do { result = waitpid(pid,&status,0); } while (result<0 && errno==EINTR);
    if (result<0 || !WIFEXITED(status) || WEXITSTATUS(status)!=0) {
        fs::remove(temp);
        throw std::runtime_error(stage+" failed for "+output);
    }
    try { fs::rename(temp,output); }
    catch (...) { fs::remove(temp); throw; }
    std::cout << stage << " complete: " << output << '\n';
}

void compileObject(const std::string& base) {
    invoke("Object generation",{"g++","-std=c++17","-O0","-c",base+".cpp"},base+".o");
}

void linkExecutable(const std::string& base) {
    if (!fs::is_regular_file(base+".o"))
        throw std::runtime_error("Missing object: "+base+".o");
    // The driver supplies startup files and the C++ standard library.
    invoke("Linking",{"g++",base+".o"},base);
}
}
