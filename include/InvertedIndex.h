#ifndef INVERTEDINDEX_H
#define INVERTEDINDEX_H

#include <unordered_map>
#include <vector>
#include <string>
#include "Tokenizer.h"
#include "DocContainer.h"

class InvertedIndex {
    public:
        // A ranked search hit: which doc, and how relevant it is to the query
        struct SearchResult {
            uint64_t docId;
            double score;
        };

        InvertedIndex(const Tokenizer& tokenizer);

        void indexDocument(const Document& doc);

        // Boolean lookup: every doc id containing this single term, unranked
        std::vector<uint64_t> lookup(const std::string& term) const;

        // Multi-word query, ranked by summed TF-IDF score (highest first)
        std::vector<SearchResult> search(const std::string& query) const;

        // Exact phrase match: terms must appear in this order, consecutively
        std::vector<uint64_t> phraseSearch(const std::string& phrase) const;

        // Introspection helpers. testing/debugging use
        size_t getDocumentFrequency(const std::string& term) const;
        size_t getTotalDocuments() const;

    private:
        // One term's occurrence record within a single document
        struct Posting {
            uint64_t docId{};
            uint32_t termFrequency{0};
            std::vector<uint32_t> positions; // token offsets within the doc, needed for phrase search
        };

        const Tokenizer& tokenizer;
        std::unordered_map<std::string, std::vector<Posting>> index;
        std::unordered_map<uint64_t, uint32_t> docLengths; // total token count per doc, for TF normalization
        size_t totalDocuments{0};

        const std::vector<Posting>* getPostings(const std::string& term) const;
        double computeIdf(const std::string& term) const;
};

#endif // INVERTEDINDEX_H