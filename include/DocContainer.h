#ifndef DOCCONTAINER_H
#define DOCCONTAINER_H

#include <unordered_map>
#include <vector>
#include <optional>
#include "Document.h"

class DocContainer {
    public:
        DocContainer();
        
        // getters
        std::optional<Document> getDocument(uint64_t id) const;
        size_t getSize() const;
        std::vector<uint64_t> getAllIDs() const;
        
        // adders
        uint64_t addDocument(const Document& doc);
        uint64_t addDocument(const std::string& title, const std::string& content);
        uint64_t addDocument(const std::string& filename);
    private:
        std::unordered_map<uint64_t, Document> container;
};

#endif // DOCCONTAINER_H