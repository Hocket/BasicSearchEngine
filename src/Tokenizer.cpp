#include "Tokenizer.h"
#include <cctype>

std::vector<std::string> Tokenizer::tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;

    auto flush = [&](){
        if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    };
    for (unsigned char ch : text) {
        if(std::isalnum(ch)) {
            current.push_back(std::tolower(ch));
        } else {
            flush();
        }
    }
    flush();
    return tokens;
}