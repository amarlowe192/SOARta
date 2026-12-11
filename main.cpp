// main.cpp - command-line entry point for SOARta.
//
//   usage: soarta <scenario-file>
//
// Exit codes: 0 = success, 1 = usage / file / input error, 2 = dependency cycle.
#include <fstream>
#include <iostream>

#include "Dispatcher.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "usage: soarta <scenario-file>\n";
        return 1;
    }
    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "error: cannot open scenario file '" << argv[1] << "'\n";
        return 1;
    }
    return runSoarta(in, argv[1], std::cout, std::cerr);
}
