#pragma once

#include "lexer.hpp"
#include "node.hpp"

class Parser {
    Lexer lexer;
    Token next;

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
            if(next.kind == KEYWORD) {
                if(next.str() == "def") DefineComponent();
                else if(next.str() == "use") ParseImport();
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
            if(next.kind == LEFT_CURLY) {
                consume(LEFT_CURLY);
                std::string key;
                if(next.kind == INTEGER) key = consume(INTEGER).str();
                else if(next.kind == DOLLAR) key = consume(DOLLAR).str();
                else key = consume(IDENTIFIER).str();
                consume(RIGHT_CURLY);
                return std::make_shared<NodeProperty>(name, "{" + key + "}");
            } else {
                return std::make_shared<NodeProperty>(name, consume(STRING).unescape());
            }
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
        consume(KEYWORD); // use
        std::string path = consume(STRING).unescape();
        consume(ARROW);
        consume(LEFT_BRACKET);
        std::vector<std::string> to_import;
        while(hasNext() && next.kind != RIGHT_BRACKET) {
            to_import.push_back(consume(IDENTIFIER).str());
            if(next.kind == COMMA) consume(COMMA);
        }
        consume(RIGHT_BRACKET);

        // Leer y parsear el archivo externo
        std::ifstream file(path);
        if(!file.is_open()) throw std::runtime_error("Could not import file: " + path);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        Parser externalParser(content);
        // Ejecutar un ciclo limitado para recoger definiciones
        while(externalParser.hasNext()) {
            if(externalParser.next.kind == KEYWORD && externalParser.next.str() == "def") {
                externalParser.DefineComponent();
            } else {
                externalParser.advance();
            }
        }

        for(const auto& name : to_import) {
            if(externalParser.components.count(name)) {
                this->components[name] = externalParser.components[name];
            } else throw std::runtime_error("Component '" + name + "' not found in " + path);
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
        consume(KEYWORD);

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
        comp.template_node = nodes[0]; // Simplificación: el primer nodo manda para el placeholder de hijos

        if(comp.isParent && !findChildrenPlaceholder(comp.template_node)) {
            throw std::runtime_error("Parent component '" + comp.name + "' (defined with $) must include a children placeholder '{$}' in its body.");
        }

        // Soporte para múltiples raíces en macros guardando el vector de la expansión original si fuera necesario
        // Para simplificar esta arquitectura, permitimos que template_node sea la raíz y CopyAndSubstitute maneje el resto
        components[comp.name] = comp;
    }

    std::vector<Node> CopyAndSubstitute(Node node, const std::unordered_map<std::string, Node>& args, const std::vector<Node>& children_slot = {}) {
        if(auto ph = node->as<NodePlaceholder>()) {
            if(ph->name == "$") return children_slot;
            if(args.count(ph->name)) return { args.at(ph->name) };
            return { node };
        }

        if(auto prop = node->as<NodeProperty>()) {
            if(prop->value.size() > 2 && prop->value.front() == '{' && prop->value.back() == '}') {
                std::string key = prop->value.substr(1, prop->value.size() - 2);
                if(args.count(key)) {
                    auto valNode = args.at(key);
                    if(auto txt = valNode->as<NodeTag>(); txt && txt->isContent) {
                        return { std::make_shared<NodeProperty>(prop->name, txt->name) };
                    }

                }
            }
            return { std::make_shared<NodeProperty>(prop->name, prop->value) };
        }

        if(auto tag = node->as<NodeTag>()) {
            auto new_tag = std::make_shared<NodeTag>(*tag);
            new_tag->children.clear();

            for(auto& [k, v] : new_tag->str_props) {
                if(v.size() > 2 && v.front() == '{' && v.back() == '}') {
                    std::string key = v.substr(1, v.size() - 2);
                    if(args.count(key)) {
                        if(auto txt = args.at(key)->as<NodeTag>(); txt && txt->isContent)
                            v = txt->name;
                    }
                }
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

                    if(next.kind == STRING) val = std::make_shared<NodeTag>(consume(STRING).unescape());
                    else if(next.kind == INTEGER) val = std::make_shared<NodeTag>(consume(INTEGER).str());
                    else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) {
                        auto res = Tag();
                        val = res.empty() ? nullptr : res[0];
                    } else if(next.kind == LEFT_CURLY) {
                        consume(LEFT_CURLY);
                        std::string key;
                        if(next.kind == INTEGER) key = consume(INTEGER).str();
                        else if(next.kind == DOLLAR) key = consume(DOLLAR).str();
                        else key = consume(IDENTIFIER).str();
                        consume(RIGHT_CURLY);
                        val = std::make_shared<NodeTag>("{" + key + "}");
                    } else {
                        throw std::runtime_error("Expected value (String, Integer, or Tag) for argument '" + arg_name + "'");
                    }
                    args[arg_name] = val;
                } else {

                    args[arg_name] = std::make_shared<NodeTag>("true");
                }
                continue;
            }

            Node val;
            if(next.kind == STRING) val = std::make_shared<NodeTag>(consume(STRING).unescape());
            else if(next.kind == INTEGER) val = std::make_shared<NodeTag>(consume(INTEGER).str());
            else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) {
                auto res = Tag();
                val = res.empty() ? nullptr : res[0];
            } else {
                advance();
                continue;
            }

            if(positional_index < comp.args.size()) {
                args[comp.args[positional_index++].name] = val;
            } else {
                if(!comp.isParent) {
                    throw std::runtime_error("Sterile component " + name + " cannot have children/content.");
                }
                collected_children.push_back(val);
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

        // Si hay clases extra o IDs que no fueron mapeados, los inyectamos en el primer nodo tangible
        if(auto tag_node = result_nodes[0]->as<NodeTag>()) {
            if(!collected_classes.empty()) {
                if(tag_node->str_props.find("class") == tag_node->str_props.end()) {
                    tag_node->str_props["class"] = collected_classes;
                } else {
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
