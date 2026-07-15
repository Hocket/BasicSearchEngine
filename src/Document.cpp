#include "Document.h"
#include <ctime>
#include <iostream>
#include <fstream>

uint64_t Document::nextId = 1;

Document::Document()
    : id(nextId++), timestamp(std::chrono::system_clock::now()) {}

Document::Document(const std::string& title, const std::string& content)
    : id(nextId++), title(title), content(content),
    timestamp(std::chrono::system_clock::now()) {}

Document::Document(const std::string& filename)
    : id(nextId++), title(filename), content(readFile(filename)),
    timestamp(std::chrono::system_clock::now()) {}

uint64_t Document::getId() const {
    return id;
}

const std::string& Document::getTitle() const {
    return title;
}

const std::string& Document::getContent() const {
    return content;
}

std::chrono::system_clock::time_point Document::getTimestamp() const {
    return timestamp;
}

// Formats timestamp using ctime
std::string Document::getFormattedTimestamp() const {
    std::time_t time = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::gmtime(&time);
    char buffer[20];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S",  &tm);
    return buffer;
}

std::string Document::readFile(const std::string& filename){
    std::ifstream file(filename);
    if (!file) return {};
    return std::string(
        (std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>()
    );
}