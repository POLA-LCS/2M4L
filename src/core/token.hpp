#pragma once

#include <cstdint>

enum TokenKind {
    END_OF_FILE,
    DOT,
    HASH,
    COLON,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_PAREN,
    RIGHT_PAREN,
    IDENTIFIER,
    STRING,
};

struct Token {
    TokenKind kind{ END_OF_FILE };
    std::string_view value;
    uint64_t col{};
};

const char* TokenKindToString(const TokenKind& kind) {
    switch (kind) {
        case END_OF_FILE: return "END_OF_FILE";
        case DOT: return "DOT";
        case HASH: return "HASH";
        case COLON: return "COLON";
        case LEFT_BRACKET: return "LEFT_BRACKET";
        case RIGHT_BRACKET: return "RIGHT_BRACKET";
        case LEFT_PAREN: return "LEFT_PAREN";
        case RIGHT_PAREN: return "RIGHT_PAREN";
        case IDENTIFIER: return "IDENTIFIER";
        case STRING: return "STRING";
        default: break;
    }
    return "<UNREGISTERED KIND>";
}