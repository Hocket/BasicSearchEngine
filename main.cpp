#include "Tokenizer.h"
#include "DocContainer.h"
#include "InvertedIndex.h"
#include <iostream>
#include <iomanip>

// Small helper to print a document's title next to its id, so search
// results are readable instead of just a list of numbers.
void printDoc(const DocContainer& docs, uint64_t id) {
    auto doc = docs.getDocument(id);
    if (doc) {
        std::cout << "  [" << id << "] " << doc->getTitle();
    }
}

int main() {
    DocContainer docs;
    Tokenizer tok;
    InvertedIndex index(tok);

    // A small in-memory corpus. In a real deployment addDocument(filename)
    // would pull these from disk instead.
    docs.addDocument("Intro to Search Engines",
        "A search engine indexes documents so that queries can retrieve them quickly. "
        "The core data structure behind most search engines is the inverted index.");

    docs.addDocument("Data Structures Overview",
        "Common data structures include arrays, linked lists, hash maps, and trees. "
        "An inverted index is itself built on top of a hash map of vectors.");

    docs.addDocument("TF-IDF Explained",
        "TF-IDF stands for term frequency inverse document frequency. "
        "It is a classic scoring method used to rank search results by relevance.");

    docs.addDocument("Cooking With Search",
        "This document has nothing to do with search engines. "
        "It is just about cooking pasta and making a good tomato sauce.");

    // Build the index
    for (auto id : docs.getAllIDs()) {
        auto docOpt = docs.getDocument(id);
        if (docOpt) {
            index.indexDocument(*docOpt);
        }
    }

    std::cout << "Indexed " << index.getTotalDocuments() << " documents.\n\n";

    // 1. Boolean single-term lookup
    std::cout << "== Boolean lookup: 'search' ==\n";
    for (auto id : index.lookup("search")) {
        printDoc(docs, id);
        std::cout << "\n";
    }

    // 2. Multi-word query ranked by TF-IDF
    std::cout << "\n== TF-IDF ranked search: 'search index' ==\n";
    for (const auto& result : index.search("search index")) {
        printDoc(docs, result.docId);
        std::cout << "  score=" << std::fixed << std::setprecision(4) << result.score << "\n";
    }

    // 3. Exact phrase search
    std::cout << "\n== Phrase search: \"inverted index\" ==\n";
    for (auto id : index.phraseSearch("inverted index")) {
        printDoc(docs, id);
        std::cout << "\n";
    }

    std::cout << "\n== Phrase search: \"search index\" (not consecutive anywhere) ==\n";
    auto noMatch = index.phraseSearch("search index");
    if (noMatch.empty()) {
        std::cout << "  (no results, as expected -- 'search' and 'index' never appear back to back)\n";
    }
}
