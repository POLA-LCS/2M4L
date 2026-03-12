#pragma once

#include "lexer.hpp"
#include <vector>
#include <unordered_map>
#include <stdexcept>

struct Node {
    std::string tag{};
    std::string text;
    std::string id{};
    std::string classname{};
    std::unordered_map<std::string, std::string> properties{};
    std::vector<Node> childs{};
};

class Parser {
    Lexer lexer;
    Token next;

public:
    Parser(const std::string& source) noexcept {
        lexer = Lexer(source);
        next = lexer.getNext();
    }

    bool hasNext() const noexcept {
        return next.kind != END_OF_FILE;
    }

    Node Tag() {
        if(!hasNext()) return Node{};
        Node node;
        consume(LEFT_BRACKET);
        node.tag = consume(IDENTIFIER).value;

        switch(next.kind) {
            case STRING: // Raw content
                node.text = advance().value;
                break;
            case LEFT_BRACKET: // Tag
                node.childs.push_back(Tag());
                break;
            case IDENTIFIER: { // Property
                const std::string prop_id = std::string(advance().value);
                if(node.properties.find(prop_id) != node.properties.end()) throw std::runtime_error(
                    "Properties cannot be duplicated: " + node.id
                );
                consume(COLON);
                const std::string prop_value = std::string(consume(STRING).value);
                node.properties[prop_id] = prop_value;
                break;
            }
            case DOT: { // Class
                advance();
                if(next.kind == LEFT_PAREN) {
                    advance();
                    while(hasNext() && next.kind != RIGHT_PAREN) {
                        node.classname += IdClassId() + ' ';
                    }
                    consume(RIGHT_PAREN);
                } else {
                    node.classname += IdClassId() + ' ';
                }
                break;
            }
            case HASH: // Id
                advance();
                node.id = IdClassId();
                break;
        }
        consume(RIGHT_BRACKET);
        return node;
    }

    std::string IdClassId() {
        if(next.kind == STRING)
            return std::string(advance().value);
        return std::string(consume(IDENTIFIER).value);
    }

    Token consume(const TokenKind& kind) {
        Token actual = next;
        if(actual.kind != kind) throw std::runtime_error(
            std::string("Expected ") + TokenKindToString(kind) + " but " + TokenKindToString(actual.kind) + " was encountered"
        );
        next = lexer.getNext();
        return actual;
    }

    Token advance() {
        return consume(next.kind);
    }
};