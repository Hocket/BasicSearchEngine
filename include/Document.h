#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <string>
#include <chrono>
#include <cstdint>

class Document {
    public:
        Document();
        Document(const std::string& title, const std::string& content);
        Document(const std::string& filename);

        //getters
        uint64_t getId() const;
        const std::string& getTitle() const;
        const std::string& getContent() const;
        std::chrono::system_clock::time_point getTimestamp() const;
        
        //util
        std::string getFormattedTimestamp() const;
    private:
        static uint64_t nextId;
        uint64_t id{};
        std::string title;
        std::string content;
        std::chrono::system_clock::time_point timestamp;

        std::string readFile(const std::string& filename);
};

#endif // DOCUMENT.H