#pragma once

#include "lexer.hpp"
#include <vector>
#include <unordered_map>
#include <stdexcept>

struct Node {
    bool sterile{};
    std::string tag{};
    std::string text;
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
        std::string classname;
        if(next.kind == LEFT_PAREN) {
            consume(LEFT_PAREN);
            node.sterile = true;
        } else {
            consume(LEFT_BRACKET);
        }
        node.tag = consume(IDENTIFIER).value;

        while(hasNext() && next.kind != (node.sterile ? RIGHT_PAREN : RIGHT_BRACKET)) {
            switch(next.kind) {
                case STRING: // Raw content
                    node.text += advance().value;
                    break;
                case LEFT_BRACKET:
                case LEFT_PAREN: // Tag
                    if(node.sterile) throw std::runtime_error(
                        "Tag: " + node.tag + " is a sterile tag and cannot have children"
                    );
                    node.childs.push_back(Tag());
                    break;
                case IDENTIFIER: { // Property
                    const std::string prop_id = std::string(advance().value);
                    if(prop_id == "class") throw std::runtime_error(
                        "class is a reserved property (use \".classname\" instead)"
                    );
                    if(node.properties.find(prop_id) != node.properties.end()) throw std::runtime_error(
                        "Properties cannot be duplicated: " + prop_id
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
                            classname += IdClassId() + ' ';
                        }
                        consume(RIGHT_PAREN);
                    } else {
                        classname += IdClassId() + ' ';
                    }
                    break;
                }
                case HASH: // Id
                    advance();
                    if(node.properties.find("id") != node.properties.end()) throw std::runtime_error(
                        "Only one ID is allowed in each tag"
                    );
                    node.properties["id"] = IdClassId();
                    break;
                default:
                    throw std::runtime_error("Unexpected token in tag: " + std::string(next.value));
            }
        }

        consume(node.sterile ? RIGHT_PAREN : RIGHT_BRACKET);
        if(!classname.empty())
            node.properties["class"] = classname;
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
            std::string("Expected ") + TokenKindToString(kind) + " but " + TokenKindToString(actual.kind) + " was encountered\n" +
            "pos: " + std::to_string(lexer.pos) + " line: " + (
                lexer.lines.empty() ? lexer.source.substr(0, lexer.pos) : lexer.lines.back()
                )
        );
        next = lexer.getNext();
        return actual;
    }

    Token advance() {
        return consume(next.kind);
    }
};