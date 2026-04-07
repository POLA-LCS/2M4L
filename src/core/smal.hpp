#pragma once

#include "utils.hpp"
#include "parser.hpp"

inline std::string transpileNode(NodeTag& node, size_t depth = 0) {
    if(depth > 1000) {
        throw std::runtime_error("Maximum recursion depth exceeded (HTML too nested)");
    }

    std::string indent(depth * 4, ' ');
    std::stringstream result;

    if(node.isContent) {
        return indent + node.name;
    }

    result << indent << '<' << node.name;

    // Properties
    for(const auto& [key, val] : node.str_props) {
        result << " " << key << "=\"" << val << "\"";
    }

    for(const auto& value : node.bool_props) {
        result << " " << value;
    }

    if(node.isSterile) {
        return result.str() + " />";
    }

    result << '>';
    if(!node.children.empty()) {
        result << '\n';
        for(Node& child : node.children) {
            result << transpileNode(*child->as<NodeTag>(), depth + 1) << '\n';
        }
        result << indent;
    }

    result << "</" << node.name << ">";
    return result.str();
}
