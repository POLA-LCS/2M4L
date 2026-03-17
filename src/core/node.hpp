#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#include <string>
#include <unordered_set>
#include <optional>

struct NodeBase : std::enable_shared_from_this<NodeBase> {
    virtual ~NodeBase() = default;

    template<typename T>
    std::shared_ptr<T> as() {
        return std::dynamic_pointer_cast<T>(this->shared_from_this());
    }
};

template <typename T> using Ptr = std::shared_ptr<T>;
using Node = Ptr<NodeBase>;

struct NodeTag : NodeBase {
    std::string name;
    std::unordered_map<std::string, std::string> str_props;
    std::unordered_set<std::string> bool_props;
    std::unordered_set<std::string> props;
    std::vector<Node> children;
    bool isSterile = false;
    bool isContent = false;

    NodeTag() = default;

    NodeTag(const std::string& content) noexcept
        : isContent(true), name(content) {
    }

    NodeTag(bool sterile, const std::string& name) noexcept
        : isSterile(sterile), name(name) {
    }

    NodeTag& prop(const std::string& key, const std::string& value) {
        str_props[key] = value;
        return *this;
    }

    NodeTag& prop(const std::string& key) {
        bool_props.insert(key);
        return *this;
    }

    NodeTag& child(const std::vector<NodeTag>& new_children) {
        isSterile = false;
        for(const NodeTag& child : new_children) {
            children.push_back(std::make_shared<NodeTag>(child));
        }
        return *this;
    }
};

NodeTag tag(const std::string& name) {
    NodeTag tag(true, name);
    return tag;
}

struct NodeProperty : NodeBase {
    std::string name;
    std::string value;
    bool isBool = false;

    NodeProperty(const std::string& name) noexcept
        : name(name), isBool(true) {
    }

    NodeProperty(const std::string& name, const std::string& value) noexcept
        : name(name), value(value), isBool(false) {
    }
};

struct NodePlaceholder : NodeBase {
    std::string name;
    NodePlaceholder(const std::string& name) : name(name) {}
};

// struct ComponentArgument : NodeBase {
//     std::string name;

//     bool isBoolean{};

//     bool default_value;
//     std::string default_value;
// };

// struct Component : NodeBase {
//     std::string name;
// };