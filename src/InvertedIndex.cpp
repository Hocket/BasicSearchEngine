#include "InvertedIndex.h"
#include <unordered_set>
#include <algorithm>
#include <cmath>

InvertedIndex::InvertedIndex(const Tokenizer& tokenizer) : tokenizer(tokenizer) {}

void InvertedIndex::indexDocument(const Document& doc) {
    std::string fulltext = doc.getTitle() + " " + doc.getContent();
    auto tokens = tokenizer.tokenize(fulltext);

    docLengths[doc.getId()] = static_cast<uint32_t>(tokens.size());
    totalDocuments++;

    // Group this doc's token positions by term before touching the global index,
    // so each term only gets a single Posting per document (with all its positions).
    std::unordered_map<std::string, std::vector<uint32_t>> termPositions;
    for (uint32_t pos = 0; pos < tokens.size(); ++pos) {
        termPositions[tokens[pos]].push_back(pos);
    }

    for (auto& [term, positions] : termPositions) {
        Posting posting;
        posting.docId = doc.getId();
        posting.termFrequency = static_cast<uint32_t>(positions.size());
        posting.positions = std::move(positions);
        index[term].push_back(std::move(posting));
    }
}

const std::vector<InvertedIndex::Posting>* InvertedIndex::getPostings(const std::string& term) const {
    auto found = index.find(term);
    if (found == index.end()) return nullptr;
    return &found->second;
}

std::vector<uint64_t> InvertedIndex::lookup(const std::string& term) const {
    std::vector<uint64_t> ids;
    auto* postings = getPostings(term);
    if (!postings) return ids;

    ids.reserve(postings->size());
    for (const auto& p : *postings) ids.push_back(p.docId);
    return ids;
}

size_t InvertedIndex::getDocumentFrequency(const std::string& term) const {
    auto* postings = getPostings(term);
    return postings ? postings->size() : 0;
}

size_t InvertedIndex::getTotalDocuments() const {
    return totalDocuments;
}

// Smoothed IDF: log(N / df) + 1, so a term appearing in every document still
// contributes a small positive weight instead of collapsing to zero.
double InvertedIndex::computeIdf(const std::string& term) const {
    size_t df = getDocumentFrequency(term);
    if (df == 0 || totalDocuments == 0) return 0.0;
    return std::log(static_cast<double>(totalDocuments) / static_cast<double>(df)) + 1.0;
}

std::vector<InvertedIndex::SearchResult> InvertedIndex::search(const std::string& query) const {
    auto queryTerms = tokenizer.tokenize(query);

    std::unordered_map<uint64_t, double> scores;
    for (const auto& term : queryTerms) {
        auto* postings = getPostings(term);
        if (!postings) continue;

        double idf = computeIdf(term);
        for (const auto& p : *postings) {
            uint32_t docLen = docLengths.at(p.docId);
            double tf = docLen > 0 ? static_cast<double>(p.termFrequency) / docLen : 0.0;
            scores[p.docId] += tf * idf;
        }
    }

    std::vector<SearchResult> results;
    results.reserve(scores.size());
    for (const auto& [docId, score] : scores) {
        results.push_back({docId, score});
    }

    std::sort(results.begin(), results.end(), [](const SearchResult& a, const SearchResult& b) {
        return a.score > b.score;
    });

    return results;
}

std::vector<uint64_t> InvertedIndex::phraseSearch(const std::string& phrase) const {
    auto terms = tokenizer.tokenize(phrase);
    if (terms.empty()) return {};

    // Pull postings for every term up front; if any term is missing entirely,
    // no document can possibly contain the phrase.
    std::vector<const std::vector<Posting>*> termPostings;
    termPostings.reserve(terms.size());
    for (const auto& term : terms) {
        auto* postings = getPostings(term);
        if (!postings) return {};
        termPostings.push_back(postings);
    }

    // Candidate docs = intersection of the doc sets for each term.
    std::unordered_set<uint64_t> candidates;
    for (const auto& p : *termPostings[0]) candidates.insert(p.docId);

    for (size_t i = 1; i < termPostings.size(); ++i) {
        std::unordered_set<uint64_t> next;
        for (const auto& p : *termPostings[i]) {
            if (candidates.count(p.docId)) next.insert(p.docId);
        }
        candidates = std::move(next);
        if (candidates.empty()) return {};
    }

    auto positionsInDoc = [](const std::vector<Posting>& postings, uint64_t docId) -> const std::vector<uint32_t>* {
        for (const auto& p : postings) {
            if (p.docId == docId) return &p.positions;
        }
        return nullptr;
    };

    // For each candidate doc, check whether the terms occur at consecutive
    // positions (i, i+1, i+2, ...) starting from any occurrence of the first term.
    std::vector<uint64_t> matches;
    for (uint64_t docId : candidates) {
        auto* firstPositions = positionsInDoc(*termPostings[0], docId);
        bool matchedHere = false;

        for (uint32_t startPos : *firstPositions) {
            bool consecutive = true;
            for (size_t i = 1; i < termPostings.size(); ++i) {
                auto* positions = positionsInDoc(*termPostings[i], docId);
                uint32_t expectedPos = startPos + static_cast<uint32_t>(i);
                if (!positions ||
                    std::find(positions->begin(), positions->end(), expectedPos) == positions->end()) {
                    consecutive = false;
                    break;
                }
            }
            if (consecutive) {
                matchedHere = true;
                break;
            }
        }

        if (matchedHere) matches.push_back(docId);
    }

    std::sort(matches.begin(), matches.end());
    return matches;
}
