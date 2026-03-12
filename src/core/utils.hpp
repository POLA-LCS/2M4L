#pragma once

#include <iostream>
#include <fstream>
#include <filesystem>

#define VERSION_STRING ("1.0.0 2026")

namespace fs = std::filesystem;

void displayVersion() {
    std::cout << "[SMAL v" << VERSION_STRING << ']' << std::endl;
}

void displayHelp() {
    displayVersion();
    std::cout << "  smal (--version | -v)        Displays the installed version" << '\n';
    std::cout << "  smal (--help | -h)           Displays this message" << '\n';
    std::cout << "  smal <in> <out> [options]    Watchs for changes and transpiles the 2M4L to HTML\n\n";
    std::cout << "[options]\n";
    std::cout << "    (--watch | -w)    Keep track of any file update and updates the output" << '\n';
    std::cout << std::endl;
}

void displayError(const clab::Exception& e, const std::string& message) {
    std::cout << "[ERROR] " << message << ":\n    " << e.what() << '\n' << std::endl;
    displayHelp();
}

void fileChecking(const fs::path& path, bool need_exists) {
    if(fs::is_directory(path)) {
        throw std::runtime_error("path is a directory");
    }

    if(need_exists && !fs::exists(path)) {
        throw std::runtime_error("path doesn't exists");
    }
}

std::string readFileContent(const std::ifstream& file) {
    return (std::stringstream() << file.rdbuf()).str();
}