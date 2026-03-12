#include "clab.hpp"

void displayError(const clab::Exception&, const std::string&);

#include "utils.hpp"
#include "lexer.hpp"
#include "parser.hpp"

std::string transpileNode(const Node& node, size_t depth = 0) {
    std::string indent(depth * 4, ' ');
    std::stringstream result;

    result << indent << '<' << node.tag;

    // Properties
    for(auto const& [key, val] : node.properties) {
        result << " " << key << "=\"" << val << "\"";
    }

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
    return result.str();
}

int main(int argc, char* argv[]) {

    if(argc < 2) {
        std::cout << "No input was provided\n\n";
        displayHelp();
        return 0;
    }

    std::string input;
    std::string output;

    try {
        clab::Evaluation eval = clab::CLAB("Path")
            .start("help").abort().flag("h").flag("help", "--").action([](auto) { displayHelp(); }).end()
            .start("vers").abort().flag("v").flag("version", "--").action([](auto) { displayVersion(); }).end()
            .start("input").consume(1).action([&](const std::string& s) { input = s; }).end()
            .start("output").consume(1).action([&](const std::string& s) { output = s; }).end()
            .evaluate(argc, argv);

        if(eval.aborted()) {
            return 0;
        }
    } catch(const clab::UnexpectedArgument& e) {
        displayError(e, "Invalid Argument");
        return 1;
    }

    if(output.empty()) {
        output = input + ".html";
        std::cout << "[WARNING] Output file was setted to " << output << std::endl;
    }

    std::string content;
    try {
        content = getFileContent(input);
    } catch(const std::runtime_error& e) {
        std::cout << "[ERROR] input " << e.what();
        return 1;
    }

    std::cout << "Content of file " << input << ":\n" << content << std::endl;

    Parser parser(content);
    Node tree = parser.Tag();
    std::string final_html = R"(<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Document</title>
</head>

)";
    if(!tree.tag.empty()) {
        final_html += transpileNode(tree);
    }

    final_html += "\n\n</html>";

    std::cout << final_html;

    return 0;
}