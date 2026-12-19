#include "Compressor.h"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            throw invalid_argument("Missing command. Expected: show <input>");
        }

        string command = argv[1];
        if (command == "show") {
            if (argc != 3) {
                throw invalid_argument("Wrong arguments for show. Expected: ./huff show <input>");
            }
            Compressor::showFile(argv[2]);
            return 0;
        }

        throw invalid_argument("Unknown command: " + command);
    } catch (const exception& e) {
        cerr << "Input error: " << e.what() << '\n';
        return 1;
    }
}
