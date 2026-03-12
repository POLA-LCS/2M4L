#pragma once

#include "lexer.hpp"
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <functional>

struct Node {
    bool sterile{};
    std::string tag{};
    std::string text;
    std::unordered_map<std::string, std::string> str_props{};
    std::unordered_set<std::string> bool_props{};
    std::vector<Node> childs{};
};

class Parser {
    Lexer lexer;
    Token next;
public:
    inline Parser(const std::string& source) noexcept {
        lexer = Lexer(source);
        next = lexer.getNext();
    }

    inline bool hasNext() const noexcept {
        return next.kind != END_OF_FILE;
    }

    void PropertyHandler(Node&);
    void CssTag(Node&);
    void IconTag(Node&);
    void ImgTag(Node&);

    void AnchorTag(Node&);

    Node Tag();
    std::string IdClassId();
    Token consume(const TokenKind&);

    inline Token advance() {
        return consume(next.kind);
    }
private:
    inline static const std::unordered_map<std::string, std::function<void(Parser*, Node&)>> sterile_macs = {
        {"css", &Parser::CssTag},
        {"icon", &Parser::IconTag},
        {"img", &Parser::ImgTag},
        {"image", &Parser::ImgTag},
    };

    inline static const std::unordered_map<std::string, std::function<void(Parser*, Node&)>> parent_macs = {
        {"a", &Parser::AnchorTag},
        {"link", &Parser::AnchorTag}
    };
};

void Parser::PropertyHandler(Node& node) {
    const std::string prop_id = std::string(advance().value);
    if(prop_id == "class") throw std::runtime_error(
        "class is a reserved property (use \".classname\" instead)"
    );
    if(
        (next.kind != COLON && node.bool_props.find(prop_id) != node.bool_props.end()) ||
        (next.kind == COLON && node.str_props.find(prop_id) != node.str_props.end())) {
        std::cout << "[WARNING] Property " + prop_id + " of " + node.tag + " is being repeated" << std::endl;
    }
    if(next.kind != COLON) {
        node.bool_props.insert(prop_id);
    } else {
        advance();
        const std::string prop_value = std::string(consume(STRING).value);
        node.str_props[prop_id] = prop_value;
    }
}

void Parser::CssTag(Node& node) {
    node.tag = "link";
    node.str_props["href"] = std::string(consume(STRING).value);
    node.str_props["rel"] = "stylesheet";
}

void Parser::IconTag(Node& node) {
    node.tag = "link";
    node.str_props["href"] = std::string(consume(STRING).value);
    node.str_props["type"] = "image/x-icon";
    node.str_props["rel"] = "shortcut icon";
}

void Parser::ImgTag(Node& node) {
    node.tag = "img";
    node.str_props["src"] = std::string(consume(STRING).value);
    if(next.kind == STRING) {
        node.str_props["alt"] = std::string(advance().value);
    }
    node.str_props["decoding"] = "async";
}

// Non-Sterile

void Parser::AnchorTag(Node& node) {
    node.tag = "a";
    node.text = std::string(consume(STRING).value);
    node.str_props["href"] = std::string(consume(STRING).value);
    if(next.kind == STRING) {
        const std::string target = std::string(consume(STRING).value);
        node.str_props["target"] = (target[0] == '@')
            ? target.substr(1)
            : '_' + target;
    }
}

std::string Parser::IdClassId() {
    if(next.kind == STRING)
        return std::string(advance().value);
    return std::string(consume(IDENTIFIER).value);
}

Token Parser::consume(const TokenKind& kind) {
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

Node Parser::Tag() {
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
    {
        auto sterile_it = sterile_macs.find(node.tag);
        if(sterile_it != sterile_macs.end()) {
            if(!node.sterile) throw std::runtime_error(
                node.tag + " tag must be sterile"
            );
            sterile_it->second(this, node);
        } else {
            auto parent_it = parent_macs.find(node.tag);
            if(parent_it != sterile_macs.end()) {
                if(node.sterile) throw std::runtime_error(
                    node.tag + " tag must be non-sterile"
                );
                parent_it->second(this, node);
            }
        }
    }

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
                PropertyHandler(node);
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
                if(node.str_props.find("id") != node.str_props.end()) throw std::runtime_error(
                    "Only one ID is allowed in each tag"
                );
                node.str_props["id"] = IdClassId();
                break;
            default:
                throw std::runtime_error("Unexpected token in tag: " + std::string(next.value));
        }
    }

    consume(node.sterile ? RIGHT_PAREN : RIGHT_BRACKET);
    if(!classname.empty())
        node.str_props["class"] = classname;
    return node;
}