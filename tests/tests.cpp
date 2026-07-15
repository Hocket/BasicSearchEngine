// Lightweight tests
// Run with: g++ -std=c++17 Document.cpp Tokenizer.cpp DocContainer.cpp InvertedIndex.cpp tests.cpp -o run_tests

#include "Document.h"
#include "Tokenizer.h"
#include "DocContainer.h"
#include "InvertedIndex.h"

#include <iostream>
#include <cmath>
#include <algorithm>

static int testsRun = 0;
static int testsPassed = 0;

void check(bool condition, const std::string& description) {
    testsRun++;
    if (condition) {
        testsPassed++;
        std::cout << "  [PASS] " << description << "\n";
    } else {
        std::cout << "  [FAIL] " << description << "\n";
    }
}

// small helper for floating point comparisons
bool approxEqual(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) < eps;
}

bool contains(const std::vector<uint64_t>& ids, uint64_t id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// ---------------------------------------------------------------------
void testTokenizer() {
    std::cout << "\n-- Tokenizer --\n";
    Tokenizer tok;

    auto t1 = tok.tokenize("Hello, World!");
    check(t1.size() == 2 && t1[0] == "hello" && t1[1] == "world",
        "splits on punctuation and lowercases");

    auto t2 = tok.tokenize("");
    check(t2.empty(), "empty string produces no tokens");

    auto t3 = tok.tokenize("   ");
    check(t3.empty(), "whitespace-only string produces no tokens");

    auto t4 = tok.tokenize("one-two_three");
    check(t4.size() == 3 && t4[0] == "one" && t4[1] == "two" && t4[2] == "three",
        "hyphens and underscores act as separators");

    auto t5 = tok.tokenize("repeat repeat repeat");
    check(t5.size() == 3, "does not deduplicate -- caller decides that");
}

// ---------------------------------------------------------------------
void testDocument() {
    std::cout << "\n-- Document --\n";

    Document a("Title A", "Some content");
    Document b("Title B", "Other content");

    check(b.getId() == a.getId() + 1, "ids are assigned sequentially");
    check(a.getTitle() == "Title A", "title getter returns constructor value");
    check(a.getContent() == "Some content", "content getter returns constructor value");

    auto formatted = a.getFormattedTimestamp();
    check(formatted.size() == 19, "formatted timestamp has expected length YYYY-MM-DD HH:MM:SS");
}

// ---------------------------------------------------------------------
void testDocContainer() {
    std::cout << "\n-- DocContainer --\n";

    DocContainer container;
    check(container.getSize() == 0, "starts empty");

    uint64_t id1 = container.addDocument("First", "First content");
    uint64_t id2 = container.addDocument("Second", "Second content");

    check(container.getSize() == 2, "size reflects added documents");
    check(id1 != id2, "documents get distinct ids");

    auto doc = container.getDocument(id1);
    check(doc.has_value() && doc->getTitle() == "First", "getDocument returns the right document");

    auto missing = container.getDocument(999999);
    check(!missing.has_value(), "getDocument returns nullopt for unknown id");

    auto ids = container.getAllIDs();
    check(ids.size() == 2 && contains(ids, id1) && contains(ids, id2),
        "getAllIDs returns every stored id");
}

// ---------------------------------------------------------------------
void testBooleanLookup() {
    std::cout << "\n-- InvertedIndex: boolean lookup --\n";

    DocContainer docs;
    Tokenizer tok;
    InvertedIndex index(tok);

    uint64_t id1 = docs.addDocument("Cats", "Cats are great pets");
    uint64_t id2 = docs.addDocument("Dogs", "Dogs are also great pets");
    uint64_t id3 = docs.addDocument("Cars", "Cars need gasoline");

    index.indexDocument(*docs.getDocument(id1));
    index.indexDocument(*docs.getDocument(id2));
    index.indexDocument(*docs.getDocument(id3));

    auto petResults = index.lookup("pets");
    check(petResults.size() == 2 && contains(petResults, id1) && contains(petResults, id2),
        "'pets' matches both cat and dog docs, not the car doc");

    auto noResults = index.lookup("spaceship");
    check(noResults.empty(), "unindexed term returns no results");

    check(index.getDocumentFrequency("great") == 2, "document frequency counts distinct docs, not raw occurrences");
    check(index.getTotalDocuments() == 3, "total document count matches number indexed");
}

// ---------------------------------------------------------------------
void testTfIdfSearch() {
    std::cout << "\n-- InvertedIndex: TF-IDF ranked search --\n";

    DocContainer docs;
    Tokenizer tok;
    InvertedIndex index(tok);

    // "search" appears in doc A and B; "index" appears only in doc A.
    // Doc A should therefore score higher than doc B for the query "search index".
    uint64_t idA = docs.addDocument("Doc A", "search index search index");
    uint64_t idB = docs.addDocument("Doc B", "search engines are useful search tools");
    uint64_t idC = docs.addDocument("Doc C", "completely unrelated content about gardening");

    index.indexDocument(*docs.getDocument(idA));
    index.indexDocument(*docs.getDocument(idB));
    index.indexDocument(*docs.getDocument(idC));

    auto results = index.search("search index");
    check(results.size() == 2, "only docs containing at least one query term are returned");
    check(results[0].docId == idA, "doc containing both query terms ranks first");
    check(results[0].score > results[1].score, "results are sorted by descending score");

    for (const auto& r : results) {
        check(r.score > 0.0, "every returned result has a positive score");
    }

    auto empty = index.search("nonexistentword");
    check(empty.empty(), "query with no matching terms returns no results");

    auto emptyQuery = index.search("");
    check(emptyQuery.empty(), "empty query string returns no results");
}

// ---------------------------------------------------------------------
void testPhraseSearch() {
    std::cout << "\n-- InvertedIndex: phrase search --\n";

    DocContainer docs;
    Tokenizer tok;
    InvertedIndex index(tok);

    uint64_t id1 = docs.addDocument("Doc 1", "the quick brown fox jumps over the lazy dog");
    uint64_t id2 = docs.addDocument("Doc 2", "a lazy fox is still a quick fox");
    uint64_t id3 = docs.addDocument("Doc 3", "brown quick the fox jumps");

    index.indexDocument(*docs.getDocument(id1));
    index.indexDocument(*docs.getDocument(id2));
    index.indexDocument(*docs.getDocument(id3));

    auto exact = index.phraseSearch("quick brown fox");
    check(exact.size() == 1 && exact[0] == id1,
        "matches the exact consecutive phrase, ignoring docs with the same words out of order");

    auto reversed = index.phraseSearch("fox brown quick");
    check(reversed.empty(), "word order matters -- reversed phrase does not match");

    auto singleWord = index.phraseSearch("lazy");
    check(singleWord.size() == 2 && contains(singleWord, id1) && contains(singleWord, id2),
        "single-word phrase behaves like a normal term lookup");

    auto missingTerm = index.phraseSearch("quick brown zebra");
    check(missingTerm.empty(), "phrase containing an unindexed term returns no results");

    auto repeatedPhrase = index.phraseSearch("quick fox");
    check(repeatedPhrase.size() == 1 && repeatedPhrase[0] == id2,
        "finds phrase occurring later in a doc, not just at the start");
}

// ---------------------------------------------------------------------
int main() {
    testTokenizer();
    testDocument();
    testDocContainer();
    testBooleanLookup();
    testTfIdfSearch();
    testPhraseSearch();

    std::cout << "\n============================\n";
    std::cout << testsPassed << " / " << testsRun << " tests passed\n";
    std::cout << "============================\n";

    return (testsPassed == testsRun) ? 0 : 1;
}