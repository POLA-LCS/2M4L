#pragma once

#include "utils.hpp"
#include "parser.hpp"

std::string transpileNode(const Node& node, size_t depth = 0) {
    std::string indent(depth * 4, ' ');
    std::stringstream result;

    result << indent << '<' << node.tag;

    // Properties
    for(auto const& [key, val] : node.properties) {
        result << " " << key << "=\"" << val << "\"";
    }

    if(node.sterile) {
        result << "/>";
    } else {
        result << '>';
        if(!node.text.empty()) {
            result << node.text;
        }

        if(!node.childs.empty()) {
            result << '\n';
            for(const Node& child : node.childs) {
                result << transpileNode(child, depth + 1) << '\n';
            }
            result << indent;
        }

        result << "</" << node.tag << ">";
    }

    return result.str();
}