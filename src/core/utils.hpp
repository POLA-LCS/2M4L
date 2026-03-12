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
    std::cout << "  smal (--version | -v)   Displays the installed version" << '\n';
    std::cout << "  smal (--help | -h)      Displays this message" << '\n';
    std::cout << "  smal <input> <output>   Watchs for changes and transpiles the 2M4L to HTML" << '\n';
    std::cout << std::endl;
}

void displayError(const clab::Exception& e, const std::string& message) {
    std::cout << "[ERROR] " << message << ":\n    " << e.what() << '\n' << std::endl;
    displayHelp();
}

std::string getFileContent(const fs::path& path) {
    if (fs::is_directory(path)) {
        throw std::runtime_error("path is a directory");
    }

    if (!fs::exists(path)) {
        throw std::runtime_error("path doesn't exists");
    }

    std::ifstream file(path);
    return (std::stringstream() << file.rdbuf()).str();
}