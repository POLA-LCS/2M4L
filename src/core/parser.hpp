#pragma once

#include "lexer.hpp"
#include "node.hpp"

class Parser {
    Lexer lexer;
    Token next;
    std::string base_dir;

    struct Component {
        std::string name;
        bool isParent;
        Node template_node;

        struct Arg {
            std::string name;
            std::optional<std::string> default_val;
        };
        std::vector<Arg> args;
    };
    std::unordered_map<std::string, Component> components;

    std::string parseInterpolatedString() {
        std::string combined;
        while(hasNext()) {
            bool isCurly = (next.kind == LEFT_CURLY);
            if(next.kind == STRING) {
                combined += consume(STRING).unescape();
            } else if(next.kind == INTEGER) {
                combined += consume(INTEGER).str();
            } else if(next.kind == LEFT_CURLY) {
                consume(LEFT_CURLY);
                std::string key;
                if(next.kind == INTEGER) key = consume(INTEGER).str();
                else if(next.kind == DOLLAR) key = consume(DOLLAR).str();
                else key = consume(IDENTIFIER).str();
                consume(RIGHT_CURLY);
                combined += "{" + key + "}";
            } else {
                break;
            }

            // Solo seguimos concatenando si el actual fue un bloque {} 
            // o si el siguiente es un bloque {}, permitiendo "a" "b" como tokens separados.
            if(!(isCurly || (hasNext() && next.kind == LEFT_CURLY))) {
                break;
            }
        }
        return combined;
    }

    std::string interpolate(std::string val, const std::unordered_map<std::string, Node>& args) {
        size_t start_pos = 0;
        while((start_pos = val.find('{', start_pos)) != std::string::npos) {
            size_t end_pos = val.find('}', start_pos);
            if(end_pos == std::string::npos) break;
            std::string key = val.substr(start_pos + 1, end_pos - start_pos - 1);
            if(args.count(key)) {
                if(auto nodeVal = args.at(key)) {
                    if(auto txt = nodeVal->as<NodeTag>()) {
                        if(txt->isContent || txt->name == "true") {
                            std::string replacement = txt->isContent ? txt->name : "true";
                            val.replace(start_pos, end_pos - start_pos + 1, replacement);
                            start_pos += replacement.length();
                            continue;
                        }
                    }
                }
            }
            start_pos = end_pos + 1;
        }
        return val;
    }

public:
    Parser(const std::string& source, const std::string& base_dir = ".") noexcept
        : lexer(source), base_dir(base_dir) {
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
            if(next.kind == DEF || next.kind == USE) {
                if(next.kind == DEF) DefineComponent();
                else ParseImport();
                continue;
            }
            auto nodes = Tag();
            for(auto& node : nodes) {
                if(auto tag_node = node->as<NodeTag>(); tag_node && tag_node->name == "body") {
                    html.children.push_back(node);
                } else {
                    head->children.push_back(node);
                }
            }
        }
        return html;
    }

    Node Property() {
        auto name = consume(IDENTIFIER).str();
        if(next.kind == COLON) {
            consume(COLON);
            return std::make_shared<NodeProperty>(name, parseInterpolatedString());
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

    void AddChild(Ptr<NodeTag> tag) {
        auto nodes = Tag();
        for(auto& n : nodes) tag->children.push_back(n);
    }

    bool CheckAddChild(Ptr<NodeTag> tag) {
        if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN || next.kind == LEFT_CURLY) {
            AddChild(tag);
            return true;
        }
        return false;
    }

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

    void ParseImport() {
        consume(USE);
        std::string path_str = consume(STRING).unescape();
        std::filesystem::path full_path = std::filesystem::path(base_dir) / path_str;

        consume(ARROW);
        consume(LEFT_BRACKET);
        std::vector<std::string> to_import;
        while(hasNext() && next.kind != RIGHT_BRACKET) {
            to_import.push_back(consume(IDENTIFIER).str());
            if(next.kind == COMMA) consume(COMMA);
        }
        consume(RIGHT_BRACKET);

        std::ifstream file(full_path);
        if(!file.is_open()) throw std::runtime_error("Could not import file: " + full_path.string());
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        Parser externalParser(content, full_path.parent_path().string());
        while(externalParser.hasNext()) {
            if(externalParser.next.kind == DEF) {
                externalParser.DefineComponent();
            } else {
                externalParser.advance();
            }
        }

        for(const auto& name : to_import) {
            if(externalParser.components.count(name)) {
                this->components[name] = externalParser.components[name];
            } else throw std::runtime_error("Component '" + name + "' not found in " + path_str);
        }
    }

    bool findChildrenPlaceholder(Node node) {
        if(!node) return false;

        if(auto ph = node->as<NodePlaceholder>()) {
            if(ph->name == "$") return true;
        }

        if(auto tag = node->as<NodeTag>()) {
            for(const auto& [key, val] : tag->str_props) {
                if(val == "{$}") return true;
            }
            for(const auto& child : tag->children) {
                if(findChildrenPlaceholder(child)) return true;
            }
        }
        return false;
    }

    void DefineComponent() {
        consume(DEF);

        Component comp;
        comp.name = consume(IDENTIFIER).str();

        comp.isParent = (next.kind == DOLLAR);
        if(comp.isParent) consume(DOLLAR);

        if(next.kind == LEFT_PAREN) {
            consume(LEFT_PAREN);
            while(hasNext() && next.kind != RIGHT_PAREN) {
                Component::Arg arg;
                arg.name = consume(IDENTIFIER).str();

                if(next.kind == COLON) {
                    consume(COLON);
                    if(next.kind == STRING) arg.default_val = consume(STRING).unescape();
                    else if(next.kind == INTEGER) arg.default_val = consume(INTEGER).str();
                    else throw std::runtime_error("Default value for argument '" + arg.name + "' must be string or integer");
                }
                comp.args.push_back(arg);

                if(next.kind == COMMA) {
                    consume(COMMA);
                    if(next.kind == RIGHT_PAREN) throw std::runtime_error("Trailing comma in component argument list for '" + comp.name + "'");
                } else if(next.kind != RIGHT_PAREN) {
                    throw std::runtime_error("Expected ',' or ')' after argument '" + arg.name + "' in component definition '" + comp.name + "'");
                }
            }
            consume(RIGHT_PAREN);
        }

        consume(ARROW);
        auto nodes = Tag();
        if(nodes.empty()) throw std::runtime_error("Component definition cannot be empty");
        comp.template_node = nodes[0];

        if(comp.isParent && !findChildrenPlaceholder(comp.template_node)) {
            throw std::runtime_error("Parent component '" + comp.name + "' (defined with $) must include a children placeholder '{$}' in its body.");
        }

        components[comp.name] = comp;
    }

    std::vector<Node> CopyAndSubstitute(Node node, const std::unordered_map<std::string, Node>& args, const std::vector<Node>& children_slot = {}) {
        if(auto ph = node->as<NodePlaceholder>()) {
            if(ph->name == "$") return children_slot;
            if(args.count(ph->name)) return { args.at(ph->name) };
            return { node };
        }

        if(auto prop = node->as<NodeProperty>()) {
            return { std::make_shared<NodeProperty>(prop->name, interpolate(prop->value, args)) };
        }

        if(auto tag = node->as<NodeTag>()) {
            auto new_tag = std::make_shared<NodeTag>(*tag);
            new_tag->children.clear();

            for(auto& [k, v] : new_tag->str_props) {
                v = interpolate(v, args);
            }

            for(auto& child : tag->children) {
                auto subs = CopyAndSubstitute(child, args, children_slot);
                new_tag->children.insert(new_tag->children.end(), subs.begin(), subs.end());
            }
            return { new_tag };
        }
        return { node };
    }

    std::vector<Node> InstantiateComponent(const std::string& name, bool sterileContext) {
        if(components.find(name) == components.end()) {
            throw std::runtime_error("Component '" + name + "' not found");
        }

        Component& comp = components[name];

        if(comp.isParent && sterileContext) {
            throw std::runtime_error("Component '" + name + "' is a Parent component (defined with $), but was called as a sterile tag (). Use [] instead.");
        }
        if(!comp.isParent && !sterileContext) {
            throw std::runtime_error("Component '" + name + "' is a Sterile component, but was called as a parent tag []. Use () instead.");
        }

        std::unordered_map<std::string, Node> args;
        std::vector<Node> collected_children;
        size_t positional_index = 0;
        std::string collected_classes;

        while(hasNext()) {
            if(sterileContext && next.kind == RIGHT_PAREN) break;
            if(!sterileContext && next.kind == RIGHT_BRACKET) break;

            if(next.kind == DOT) {
                advance();
                auto classname = consume(STRING).unescape();
                collected_classes += classname + " ";
                continue;
            }

            if(next.kind == IDENTIFIER) {
                std::string arg_name = consume(IDENTIFIER).str();
                if(next.kind == COLON) {
                    consume(COLON);
                    Node val;
                    if(next.kind == STRING || next.kind == INTEGER || next.kind == LEFT_CURLY) {
                        val = std::make_shared<NodeTag>(parseInterpolatedString());
                    } else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) {
                        auto res = Tag();
                        val = res.empty() ? nullptr : res[0];
                    } else {
                        throw std::runtime_error("Expected value (String, Integer, Placeholder or Tag) for argument '" + arg_name + "'");
                    }
                    args[arg_name] = val;
                } else {

                    args[arg_name] = std::make_shared<NodeTag>("true");
                }
                continue;
            }

            std::vector<Node> vals;
            if(next.kind == STRING || next.kind == INTEGER || next.kind == LEFT_CURLY) {
                vals.push_back(std::make_shared<NodeTag>(parseInterpolatedString()));
            } else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) {
                vals = Tag();
            } else {
                throw std::runtime_error("Unexpected token in component arguments: " + next.str());
            }

            for(auto& val : vals) {
                if(positional_index < comp.args.size()) {
                    args[comp.args[positional_index++].name] = val;
                } else {
                    if(!comp.isParent) {
                        throw std::runtime_error("Sterile component " + name + " cannot have children/content.");
                    }
                    collected_children.push_back(val);
                }
            }
        }

        consume(sterileContext ? RIGHT_PAREN : RIGHT_BRACKET);

        for(const auto& arg_def : comp.args) {
            if(args.find(arg_def.name) == args.end()) {
                if(arg_def.default_val.has_value()) {
                    args[arg_def.name] = std::make_shared<NodeTag>(arg_def.default_val.value());
                } else {
                    throw std::runtime_error("Missing required argument '" + arg_def.name + "' for component " + name);
                }
            }
        }

        auto result_nodes = CopyAndSubstitute(comp.template_node, args, collected_children);

        if(result_nodes.empty()) return {};

        if(auto tag_node = result_nodes[0]->as<NodeTag>()) {
            if(!collected_classes.empty()) {
                if(tag_node->str_props.find("class") == tag_node->str_props.end()) {
                    tag_node->str_props["class"] = collected_classes;
                } else {
                    if(!tag_node->str_props["class"].empty() && tag_node->str_props["class"].back() != ' ') {
                        tag_node->str_props["class"] += ' ';
                    }
                    tag_node->str_props["class"].append(collected_classes);
                }
            }
        }
        return result_nodes;
    }

    std::vector<Node> Tag() {
        if(next.kind == LEFT_CURLY) {
            consume(LEFT_CURLY);
            std::string key;
            if(next.kind == DOLLAR) key = consume(DOLLAR).str();
            else if(next.kind == INTEGER) key = consume(INTEGER).str();
            else key = consume(IDENTIFIER).str();
            consume(RIGHT_CURLY);
            return { std::make_shared<NodePlaceholder>(key) };
        }

        if(next.kind == LEFT_PAREN) {
            return SterileTag();
        }
        return ParentTag();
    }

    std::vector<Node> SterileTag() {
        consume(LEFT_PAREN);
        auto name = consume(IDENTIFIER).str();
        if(components.count(name)) return InstantiateComponent(name, true);

        Ptr<NodeTag> sterile_tag = std::make_shared<NodeTag>(true, name);
        while(hasNext() && next.kind != RIGHT_PAREN) {
            if(CheckAddID(sterile_tag)) continue;
            if(CheckAddProperty(sterile_tag)) continue;
            if(CheckAddClass(sterile_tag)) continue;
            throw std::runtime_error("Unexpected token in sterile tag: " + next.str());
        }
        consume(RIGHT_PAREN);
        return { sterile_tag };
    }

    std::vector<Node> ParentTag() {
        consume(LEFT_BRACKET);
        auto name = consume(IDENTIFIER).str();
        if(components.count(name)) return InstantiateComponent(name, false);

        Ptr<NodeTag> parent_tag = std::make_shared<NodeTag>(false, name);
        while(hasNext() && next.kind != RIGHT_BRACKET) {
            if(CheckAddID(parent_tag)) continue;
            if(CheckAddTextContent(parent_tag)) continue;
            if(CheckAddProperty(parent_tag)) continue;
            if(CheckAddClass(parent_tag)) continue;
            if(CheckAddChild(parent_tag)) continue;
            throw std::runtime_error("Unexpected token in parent tag: " + next.str());
        }
        consume(RIGHT_BRACKET);
        return { parent_tag };
    }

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
