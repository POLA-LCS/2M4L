#include "clab.hpp"

void displayError(const clab::Exception&, const std::string&);

#include "utils.hpp"
#include "lexer.hpp"
#include "parser.hpp"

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
    std::cout << "[FINISHED]" << std::endl;

    return 0;
}