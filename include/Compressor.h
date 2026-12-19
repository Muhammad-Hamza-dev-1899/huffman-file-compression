#ifndef COMPRESSOR_H
#define COMPRESSOR_H

#include <string>

class Compressor {
public:
    static void compressFile(const std::string& inputPath, const std::string& outputPath, bool wordMode = false);
    static void decompressFile(const std::string& inputPath, const std::string& outputPath);
    static void showFile(const std::string& inputPath, bool showSteps = false);
    static void showWordsReport(const std::string& inputPath);
};

#endif
