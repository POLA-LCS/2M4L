#pragma once

#include "lexer.hpp"
#include "node.hpp"

class Parser {
    Lexer lexer;
    Token next;

    struct Component {
        std::string name;
        bool isParent; // Defined by the presence of $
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
            if(next.kind == IDENTIFIER && next.str() == "def") {
                DefineComponent();
                continue;
            }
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
        if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN || next.kind == LEFT_CURLY) {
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

    // ====== Components =========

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
        consume(IDENTIFIER); // consume 'def'

        Component comp;
        comp.name = consume(IDENTIFIER).str();

        comp.isParent = (next.kind == DOLLAR);
        if(comp.isParent) consume(DOLLAR);

        // Parse optional arguments: `([args])`
        if(next.kind == LEFT_PAREN) {
            consume(LEFT_PAREN);
            while(hasNext() && next.kind != RIGHT_PAREN) { // Loop as long as we are not at the end of the arg list
                Component::Arg arg;
                arg.name = consume(IDENTIFIER).str();

                if(next.kind == COLON) {
                    consume(COLON);
                    if(next.kind == STRING) arg.default_val = consume(STRING).unescape();
                    else if(next.kind == INTEGER) arg.default_val = consume(INTEGER).str();
                    else throw std::runtime_error("Default value for argument '" + arg.name + "' must be string or integer");
                }
                comp.args.push_back(arg);

                // After an argument, we expect either a comma or the closing parenthesis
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
        comp.template_node = Tag();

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
            if(prop->value.size() > 2 && prop->value.front() == '{' && prop->value.back() == '}') {
                std::string key = prop->value.substr(1, prop->value.size() - 2);
                if(args.count(key)) {
                    auto valNode = args.at(key);
                    if(auto txt = valNode->as<NodeTag>(); txt && txt->isContent) {
                        return { std::make_shared<NodeProperty>(prop->name, txt->name) };
                    }
                    // Fallback or error if passed a full tag to a property
                }
            }
            return { std::make_shared<NodeProperty>(prop->name, prop->value) };
        }

        if(auto tag = node->as<NodeTag>()) {
            auto new_tag = std::make_shared<NodeTag>(*tag); // Shallow copy
            new_tag->children.clear();

            // Re-copy properties manually to trigger substitution if needed (complex logic omitted for brevity, assuming properties as Nodes in future)
            // For now, NodeTag stores str_props directly. Let's assume we substituted NodeProperties earlier if they were nodes.
            // Limitation: Current NodeTag uses map<string, string> for props. 
            // The CopyAndSubstitute logic for props works if we had NodeProperties in the tree. 
            // Since Parse stores them in `str_props`, we need to iterate `tag->str_props`?
            // No, the template node parsed by Tag() puts them in str_props. 
            // We need to parse property values for `{}` here.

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

    Node InstantiateComponent(const std::string& name, bool sterileContext) {
        if(components.find(name) == components.end()) {
            // Should not happen if called correctly
            throw std::runtime_error("Component '" + name + "' not found");
        }

        Component& comp = components[name];

        // Validate Context (Parent vs Sterile)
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

        // Parse Arguments & Content from usage
        while(hasNext()) {
            if(sterileContext && next.kind == RIGHT_PAREN) break;
            if(!sterileContext && next.kind == RIGHT_BRACKET) break;

            if(next.kind == DOT) {
                advance();
                auto classname = consume(STRING).unescape();
                collected_classes += classname + " ";
                continue;
            }

            // 1. Named Arguments
            if(next.kind == IDENTIFIER) {
                std::string arg_name = consume(IDENTIFIER).str();
                if(next.kind == COLON) {
                    consume(COLON);
                    Node val;
                    // Allow dynamic values: String, Integer, Tag, or Interpolation
                    if(next.kind == STRING) val = std::make_shared<NodeTag>(consume(STRING).unescape());
                    else if(next.kind == INTEGER) val = std::make_shared<NodeTag>(consume(INTEGER).str());
                    else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) val = Tag();
                    else if(next.kind == LEFT_CURLY) {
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
                    // Boolean argument/property
                    args[arg_name] = std::make_shared<NodeTag>("true");
                }
                continue;
            }

            // 2. Positional Arguments & Children
            Node val;
            if(next.kind == STRING) val = std::make_shared<NodeTag>(consume(STRING).unescape());
            else if(next.kind == INTEGER) val = std::make_shared<NodeTag>(consume(INTEGER).str());
            else if(next.kind == LEFT_BRACKET || next.kind == LEFT_PAREN) val = Tag();
            else {
                advance();
                continue;
            }

            // Assign to next positional arg slot OR add to children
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

        // Fill missing args with defaults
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

        if(result_nodes.empty()) {
            return std::make_shared<NodeTag>("");
        }
        if(result_nodes.size() > 1) {
            throw std::runtime_error("Component '" + name + "' expanded to multiple root elements, which is not supported.");
        }

        Node root_node = result_nodes[0];
        if(auto tag_node = root_node->as<NodeTag>()) {
            if(!collected_classes.empty()) {
                if(tag_node->str_props.find("class") == tag_node->str_props.end()) {
                    tag_node->str_props["class"] = collected_classes;
                } else {
                    tag_node->str_props["class"].append(collected_classes);
                }
            }
        }

        return root_node;
    }

    // ====== Tag =========

    Node Tag() {
        if(next.kind == LEFT_CURLY) {
            consume(LEFT_CURLY);
            std::string key;
            if(next.kind == DOLLAR) key = consume(DOLLAR).str();
            else if(next.kind == INTEGER) key = consume(INTEGER).str();
            else key = consume(IDENTIFIER).str();
            consume(RIGHT_CURLY);
            return std::make_shared<NodePlaceholder>(key);
        }

        if(next.kind == LEFT_PAREN) {
            return SterileTag();
        }
        return ParentTag();
    }

    Node SterileTag() {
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
        return sterile_tag;
    }

    Node ParentTag() {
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
