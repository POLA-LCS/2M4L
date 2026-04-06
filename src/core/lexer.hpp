#pragma once

#include <string>
#include <vector>
#include "token.hpp"

struct Lexer {
    uint64_t pos{};
    uint64_t col{};
    std::string source;
    uint64_t line_start{};
    std::vector<std::string> lines;
    Lexer() = default;

    Lexer(const std::string& source) noexcept
        : source(source) {
    }

    bool hasNext() const noexcept {
        return pos < source.length();
    }

    const char& current() const noexcept {
        return source[pos];
    }

    char advance() {
        char c = source[pos++];
        if(c == '\n') {
            line_start = pos;
            col = 0;
        } else {
            col++;
        }
        return c;
    }

    bool isAlpha() {
        return std::isalpha(current()) || current() == '_' || current() == '-';
    }

    Token getNext() {
        while(hasNext() && std::isspace(current())) {
            advance();
        }

        if(hasNext() && current() == '/') {
            if(pos + 1 < source.length() && source[pos + 1] == '*') {
                advance(); advance();
                while(hasNext() && !(current() == '*' && pos + 1 < source.length() && source[pos + 1] == '/')) {
                    advance();
                }
                if(hasNext()) { advance(); advance(); } // consume */
                return getNext();
            }
        }

        if(!hasNext()) return Token{ END_OF_FILE, "", col };

        uint64_t start_col = col;

        if(std::isdigit(current())) {
            const char* start_ptr = &source[pos];
            while(hasNext() && std::isdigit(current())) {
                advance();
            }
            return Token{ INTEGER, {start_ptr, static_cast<size_t>(&source[pos] - start_ptr)}, start_col };
        }

        if(isAlpha()) {
            const char* start_ptr = &source[pos];
            while(hasNext() && (std::isalpha(current()))) {
                advance();
            }

            const std::string_view initial_view(start_ptr, static_cast<size_t>(&source[pos] - start_ptr));
            if(keywords_set.count(std::string(initial_view))) {
                return Token{ KEYWORD, initial_view, start_col };
            }

            while(hasNext() && (std::isalnum(current()) || current() == '_' || current() == '-')) {
                advance();
            }
            return Token{ IDENTIFIER, std::string_view(start_ptr, static_cast<size_t>(&source[pos] - start_ptr)), start_col };
        }

        if(current() == '"') {
            advance(); // consume opening quote
            const char* string_ptr = &source[pos];
            while(hasNext() && current() != '"') {
                if(current() == '\\' && pos + 1 < source.length()) {
                    advance();
                }
                advance();
            }
            if(!hasNext()) {
                throw std::runtime_error("Unterminated string literal");
            }
            std::string_view val(string_ptr, &source[pos] - string_ptr);
            advance(); // consume closing quote
            return Token{ STRING, val, start_col };
        }

        const char* start_ptr = &source[pos];
        char c = advance();
        switch(c) {
            case '.': return Token{ DOT, {start_ptr, 1}, start_col };
            case '#': return Token{ HASH, {start_ptr, 1}, start_col };
            case ':': return Token{ COLON, {start_ptr, 1}, start_col };
            case '@': return Token{ AT, {start_ptr, 1}, start_col };
            case '[': return Token{ LEFT_BRACKET, {start_ptr, 1}, start_col };
            case ']': return Token{ RIGHT_BRACKET, {start_ptr, 1}, start_col };
            case '(': return Token{ LEFT_PAREN, {start_ptr, 1}, start_col };
            case ')': return Token{ RIGHT_PAREN, {start_ptr, 1}, start_col };
            case '{': return Token{ LEFT_CURLY, {start_ptr, 1}, start_col };
            case '}': return Token{ RIGHT_CURLY, {start_ptr, 1}, start_col };
            case '|': return Token{ PIPE, {start_ptr, 1}, start_col };
            case '$': return Token{ DOLLAR, {start_ptr, 1}, start_col };
            case ',': return Token{ COMMA, {start_ptr, 1}, start_col };
            case '=':
                if(pos < source.length() && source[pos] == '>') {
                    advance();
                    return Token{ ARROW, {start_ptr, 2}, start_col };
                }
                return Token{ EQUALS, {start_ptr, 1}, start_col };
        }

        throw std::runtime_error("Unexpected character: " + std::string(1, c));
    }
};