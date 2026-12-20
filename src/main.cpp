#include "Compressor.h"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <filesystem>
#include <vector>
#endif

using namespace std;

#ifdef _WIN32
int wmain(int argc, wchar_t* wideArgs[]) {
#else
int main(int argc, char* argv[]) {
#endif
    try {
#ifdef _WIN32
        // Keep Unicode filenames intact across the string-based CLI interface.
        vector<string> argv;
        for (int i = 0; i < argc; ++i) {
            argv.push_back(filesystem::path(wideArgs[i]).u8string());
        }
#endif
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
                // Since argv[2] contains --words, our input and output paths are now at indices 3 and 4.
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
            if (argc == 3) {
                string arg = argv[2];
                if (arg == "--steps" || arg == "--words") {
                    throw invalid_argument(
                        "Missing input path after " + arg + ". Expected: ./huff show " + arg + " <input>"
                    );
                }
                Compressor::showFile(argv[2], false);
                return 0;
            }
            if (argc == 4) {
                string option = argv[2];
                if (option == "--steps") {
                    if (string(argv[3]) == "--words") {
                        throw invalid_argument("Cannot combine --steps and --words in show.");
                    }
                    Compressor::showFile(argv[3], true);
                    return 0;
                }
                if (option == "--words") {
                    if (string(argv[3]) == "--steps") {
                        throw invalid_argument("Cannot combine --steps and --words in show.");
                    }
                    Compressor::showWordsReport(argv[3]);
                    return 0;
                }
                throw invalid_argument(
                    "Unknown show option '" + option + "'. Expected --steps or --words."
                );
            }
            if (argc == 5) {
                string first = argv[2];
                string second = argv[3];
                if ((first == "--steps" && second == "--words") ||
                    (first == "--words" && second == "--steps")) {
                    throw invalid_argument("Cannot combine --steps and --words in show.");
                }
            }
            throw invalid_argument(
                "Wrong arguments for show (got " + to_string(argc - 1) +
                "). Expected: ./huff show [--steps | --words] <input>"
            );
        }

        throw invalid_argument("Unknown command: " + command);
    } catch (const exception& e) {
        cerr << "Input error: " << e.what() << '\n';
        return 1;
    }
}
