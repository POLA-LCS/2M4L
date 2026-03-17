#pragma once

#include "lexer.hpp"
#include "node.hpp"

class Parser {
    Lexer lexer;
    Token next;
public:
    Parser(const std::string& source) noexcept
        : lexer(source) {
        next = lexer.getNext();
    }

    bool hasNext() const noexcept {
        return next.kind != END_OF_FILE;
    }

    void assertPropertyOverride(Ptr<NodeTag> tag, const std::string& prop) {
        if(tag->props.find(prop) != tag->props.end()) throw std::runtime_error(
            std::string("in tag ") + tag->name + ": '" + prop + "' property is being overriden"
        );
    }

    // ====== PROGRAM =========

    NodeTag Program() {
        auto head = std::make_shared<NodeTag>(false, "head");
        head->children.push_back(std::make_shared<NodeTag>(tag("meta").prop("charset", "UTF-8")));
        head->children.push_back(std::make_shared<NodeTag>(
            tag("meta")
            .prop("name", "viewport")
            .prop("content", "width=device-width, initial-scale=1.0")
        ));

        auto html = NodeTag(false, "html");
        html.prop("lang", "en");
        html.children.push_back(head);

        while(hasNext()) {
            auto node = Tag();
            if(auto tag_node = node->as<NodeTag>(); tag_node && tag_node->name == "body") {
                html.children.push_back(node);
            } else {
                head->children.push_back(node);
            }
        }
        return html;
    }

    // ====== Property =========

    Node Property() {
        auto name = consume(IDENTIFIER).str();
        if(next.kind == COLON) {
            consume(COLON);
            return std::make_shared<NodeProperty>(name, consume(STRING).unescape());
        }
        return std::make_shared<NodeProperty>(name);
    }

    void AddProperty(Ptr<NodeTag> tag, Ptr<NodeProperty> prop) {
        tag->props.insert(prop->name);
        if(prop->isBool) {
            tag->bool_props.insert(prop->name);
        } else {
            tag->str_props.insert({ prop->name, prop->value });
        }
    }

    bool CheckAddProperty(Ptr<NodeTag> tag) {
        if(next.kind == IDENTIFIER) {
            AddProperty(tag, Property()->as<NodeProperty>());
            return true;
        }
        return false;
    }

    // ====== ID =========

    void AddId(Ptr<NodeTag> tag) {
        assertPropertyOverride(tag, "id");
        tag->props.insert("id");
        tag->str_props.insert({ "id", consume(IDENTIFIER).str() });
    }

    bool CheckAddID(Ptr<NodeTag> tag) {
        if(next.kind == HASH) {
            advance();
            AddId(tag);
            return true;
        }
        return false;
    }

    // ====== ClassName =========

    void AddClass(Ptr<NodeTag> tag) {
        auto classname = consume(STRING).unescape();
        if(tag->str_props.find("class") == tag->str_props.end()) {
            tag->str_props["class"] = classname + ' ';
        } else {
            tag->str_props["class"].append(classname + ' ');
        }
    }

    bool CheckAddClass(Ptr<NodeTag> tag) {
        if(next.kind == DOT) {
            advance();
            AddClass(tag);
            return true;
        }
        return false;
    }

    // ====== Child Tag =========

    void AddChild(Ptr<NodeTag> tag) {
        tag->children.push_back(Tag());
    }

    bool CheckAddChild(Ptr<NodeTag> tag) {
        if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) {
            AddChild(tag);
            return true;
        }
        return false;
    }

    // ====== FormatContent =========

    void AddTextContent(Ptr<NodeTag> tag) {
        tag->children.push_back(std::make_shared<NodeTag>(consume(STRING).unescape()));
    }

    bool CheckAddTextContent(Ptr<NodeTag> tag) {
        if(next.kind == STRING) {
            AddTextContent(tag);
            return true;
        }
        return false;
    }

    // ====== Tag =========

    Node Tag() {
        if(next.kind == LEFT_PAREN) {
            return SterileTag();
        }
        return ParentTag();
    }

    Node SterileTag() {
        consume(LEFT_PAREN);
        Ptr<NodeTag> sterile_tag = std::make_shared<NodeTag>(true, consume(IDENTIFIER).str());
        while(hasNext() && next.kind != RIGHT_PAREN) {
            if(CheckAddID(sterile_tag)) continue;
            if(CheckAddProperty(sterile_tag)) continue;
            if(CheckAddClass(sterile_tag)) continue;
            throw std::runtime_error("Unexpected token in sterile tag: " + next.str());
        }
        consume(RIGHT_PAREN);
        return sterile_tag;
    }

    Node ParentTag() {
        consume(LEFT_BRACKET);
        Ptr<NodeTag> parent_tag = std::make_shared<NodeTag>(false, consume(IDENTIFIER).str());
        while(hasNext() && next.kind != RIGHT_BRACKET) {
            if(CheckAddID(parent_tag)) continue;
            if(CheckAddTextContent(parent_tag)) continue;
            if(CheckAddProperty(parent_tag)) continue;
            if(CheckAddClass(parent_tag)) continue;
            if(CheckAddChild(parent_tag)) continue;
            throw std::runtime_error("Unexpected token in parent tag: " + next.str());
        }
        consume(RIGHT_BRACKET);
        return parent_tag;
    }

    // ====== Consume =========

    Token advance() {
        return consume(next.kind);
    }

    Token consume(TokenKind kind) {
        if(next.kind != kind) throw std::runtime_error(
            std::string("Expected ") + TokenKindToString(kind) +
            " but got " + TokenKindToString(next.kind));
        Token current = next;
        next = lexer.getNext();
        return current;
    }
};
