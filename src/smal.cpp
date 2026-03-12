#include <iostream>
#include "clab.hpp"

void displayError(const clab::Exception&, const std::string&);

#include "utils.hpp"

int main(int argc, char* argv[]) {

    if (argc < 2) {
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
            .start("output").consume(1).end()
            .evaluate(argc, argv);

        if (eval.aborted()) {
            return 0;
        }

        auto output = eval.handle("output");
        auto input = eval.handle("input");
    } catch (const clab::UnexpectedArgument& e) {
        displayError(e, "Invalid Argument");
    }

    return 0;
}