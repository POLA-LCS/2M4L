#include "clab.hpp"
#include "smal.hpp"
#include <thread>

#define EXIT_OK 0
#define EXIT_INVALID_ARGUMENT 1
#define EXIT_REDUNDANT_ARGUMENT 2
#define EXIT_INPUT_ERROR 3

std::string processFile(const fs::path& input_path, const fs::path& output_path) {
    std::string content;
    try {
        std::ifstream input_file(input_path);
        if(!input_file.is_open()) {
            throw std::runtime_error("Could not open input file");
        }

        content = readFileContent(input_file);

        Parser parser(content);
        Node tree;
        try {
            tree = parser.hasNext() ? parser.Tag() : Node{};
        } catch(const std::runtime_error& e) {
            std::cerr << "[PARSING ERROR] " << e.what() << std::endl;
            return content;
        }

        std::string final_html = R"(<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>2M4L Transpiled</title>
</head>

)" + (tree.tag.empty() ? "" : transpileNode(tree)) + R"(

</html>)";

        std::ofstream out(output_path);
        out << final_html;
        return content;
    } catch(const std::runtime_error& e) {
        std::cerr << "[PARSING ERROR] " << e.what() << std::endl;
    } catch(const std::exception& e) {
        std::cerr << "[SYSTEM ERROR] " << e.what() << std::endl;
    }
    return content;
}

int main(int argc, char* argv[]) {

    if(argc < 2) {
        std::cout << "No input was provided\n\n";
        displayHelp();
        return EXIT_OK;
    }

    fs::path input_path;
    fs::path output_path;
    bool watch_flag = false;

    try {
        clab::Evaluation eval = clab::CLAB("Path")
            .start("help").abort().flag("h").flag("help", "--").action([](auto) { displayHelp(); }).end()
            .start("vers").abort().flag("v").flag("version", "--").action([](auto) { displayVersion(); }).end()
            .start("input").consume(1).action([&](const std::string& s) { input_path = s; }).end()
            .start("output").consume(1).action([&](const std::string& s) { output_path = s; }).end()
            .start("watch").flag("w").flag("watch", "--").end()
            .evaluate(argc, argv);

        if(eval.aborted()) {
            return EXIT_OK;
        }

        watch_flag = eval.state("watch");
    } catch(const clab::UnexpectedArgument& e) {
        displayError(e, "Invalid Argument");
        return EXIT_INVALID_ARGUMENT;
    } catch(const clab::RedundantArgument& e) {
        displayError(e, "Repeated Flag");
        return EXIT_REDUNDANT_ARGUMENT;
    }

    try {
        fileChecking(input_path, true);
    } catch(const std::runtime_error& e) {
        std::cout << "[ERROR] input " << e.what() << std::endl;
        return EXIT_INPUT_ERROR;
    }

    if(output_path.empty()) {
        output_path = input_path.string() + ".html";
        std::cout << "[WARNING] Output file was setted to " << output_path << std::endl;
    }


    if(watch_flag) {
        std::cout << "[WATCHING]\n    " << input_path << "\n>>>\n    " << output_path << std::endl;
        fs::file_time_type last_time = fs::last_write_time(input_path);

        std::string last_content = processFile(input_path, output_path);

        while(true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            auto current_time = fs::last_write_time(input_path);
            if(current_time != last_time) {
                last_time = current_time;
                std::cout << "[UPDATE] Change detected: ";
                const std::string new_content = processFile(input_path, output_path);
                std::cout << (static_cast<int64_t>(new_content.length()) - static_cast<int64_t>(last_content.length())) << std::endl;
                last_content = new_content;
            }
        }
    } else {
        processFile(input_path, output_path);
    }

    return EXIT_OK;
}