#include "DocContainer.h"

DocContainer::DocContainer() {}

std::optional<Document> DocContainer::getDocument(uint64_t id) const {
    auto found = container.find(id);
    if (found != container.end()) {
        return found->second;
    }
    return std::nullopt;
}

size_t DocContainer::getSize() const {
    return container.size();
}

std::vector<uint64_t> DocContainer::getAllIDs() const{
    std::vector<uint64_t> ids;
    ids.reserve(container.size());
    for (const auto& [id, doc] : container) {
        ids.push_back(id);
    }
    return ids;
}

/**
 * Adders
 * 
 * return key value
 */

// Direct document insertion
uint64_t DocContainer::addDocument(const Document& doc) {
    uint64_t id = doc.getId();
    container.emplace(id, doc);
    return id;
}
// creates document from title and content before insertion
uint64_t DocContainer::addDocument(const std::string& title, const std::string& content) {
    Document doc(title, content);
    uint64_t id = doc.getId();
    container.emplace(id, doc);
    return id;
}

// creates document from file before insertion
uint64_t DocContainer::addDocument(const std::string& filename) {
    Document doc(filename);
    uint64_t id = doc.getId();
    container.emplace(id, doc);
    return id;
}