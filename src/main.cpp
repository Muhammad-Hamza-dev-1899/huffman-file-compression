#include "Compressor.h"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            throw invalid_argument(
                "Missing command. Expected compress, decompress, or show."
            );
        }

        string command = argv[1];
        if (command == "compress") {
            if (argc == 4) {
                if (string(argv[2]) == "--words") {
                    throw invalid_argument(
                        "Missing output path after --words. Expected: ./huff compress --words <input> <output>"
                    );
                }
                Compressor::compressFile(argv[2], argv[3], false);
                return 0;
            }
            if (argc == 5) {
                string option = argv[2];
                if (option != "--words") {
                    throw invalid_argument(
                        "Unknown compress option '" + option + "'. Expected --words."
                    );
                }
                Compressor::compressFile(argv[3], argv[4], true);
                return 0;
            }
            throw invalid_argument(
                "Wrong arguments for compress (got " + to_string(argc - 1) +
                "). Expected: ./huff compress [--words] <input> <output>"
            );
        }

        if (command == "decompress") {
            if (argc != 4) {
                throw invalid_argument(
                    "Wrong arguments for decompress (got " + to_string(argc - 1) +
                    "). Expected: ./huff decompress <input> <output>"
                );
            }
            Compressor::decompressFile(argv[2], argv[3]);
            return 0;
        }

        if (command == "show") {
            if (argc != 3) {
                throw invalid_argument(
                    "Wrong arguments for show (got " + to_string(argc - 1) +
                    "). Expected: ./huff show <input>"
                );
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
