#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>

enum TokenKind {
    END_OF_FILE,
    DOT,
    HASH,
    COLON,
    AT,
    INTEGER,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_CURLY,
    RIGHT_CURLY,
    IDENTIFIER,
    STRING,
    PIPE,
    DOLLAR,
    EQUALS,
    ARROW,
    COMMA,
    DEF,
    USE,
};

static const std::unordered_map<std::string, TokenKind> keywords_map = {
    {"def", DEF}, {"use", USE}
};

struct Token {
    TokenKind kind{ END_OF_FILE };
    std::string_view value;
    uint64_t col{};

    std::string str() const noexcept {
        return std::string(value);
    }

    std::string unescape() const {
        std::string res;
        res.reserve(value.size());
        for(size_t i = 0; i < value.size(); ++i) {
            if(value[i] == '\\' && i + 1 < value.size()) {
                switch(value[++i]) {
                    case 'n': res += '\n'; break;
                    case 't': res += '\t'; break;
                    case 'r': res += '\r'; break;
                    case '"': res += '"'; break;
                    case '\\': res += '\\'; break;
                    default: res += value[i]; break;
                }
            } else {
                res += value[i];
            }
        }
        return res;
    }
};

inline const char* TokenKindToString(const TokenKind& kind) {
    switch(kind) {
        case END_OF_FILE: return "END_OF_FILE";
        case DOT: return "DOT";
        case HASH: return "HASH";
        case COLON: return "COLON";
        case AT: return "AT";
        case INTEGER: return "INTEGER";
        case LEFT_BRACKET: return "LEFT_BRACKET";
        case RIGHT_BRACKET: return "RIGHT_BRACKET";
        case LEFT_PAREN: return "LEFT_PAREN";
        case RIGHT_PAREN: return "RIGHT_PAREN";
        case LEFT_CURLY: return "LEFT_CURLY";
        case RIGHT_CURLY: return "RIGHT_CURLY";
        case IDENTIFIER: return "IDENTIFIER";
        case STRING: return "STRING";
        case PIPE: return "PIPE";
        case DOLLAR: return "DOLLAR";
        case EQUALS: return "EQUALS";
        case ARROW: return "ARROW";
        case COMMA: return "COMMA";
        case DEF: return "DEF";
        case USE: return "USE";
        default: break;
    }
    return "<UNREGISTERED KIND>";
}