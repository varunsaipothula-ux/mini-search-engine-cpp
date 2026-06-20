
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <algorithm>
#include <cmath>
#include <filesystem>

// We use this so we don't have to keep typing std::filesystem everywhere.
namespace fs = std::filesystem;

// Class: Document
// A simple container that represents one loaded text file.
// It stores the document's id, its file path, the raw text,
// and how many words (tokens) it contains -- we need the word
// count later for TF-IDF calculations.
class Document
{
public:
    int id;                 // a unique number we assign to this document
    std::string filePath;   // where the file lives on disk
    std::string fileName;   // just the file name, for nicer printing
    int totalWordCount;     // total number of tokens in this document

    Document(int docId, const std::string& path, const std::string& name)
        : id(docId), filePath(path), fileName(name), totalWordCount(0)
    {
    }
};

// Class: Tokenizer
// Responsible for turning raw text into a clean list of words.
// This is kept as its own class because tokenization is a
// distinct responsibility (single responsibility principle) --
// the indexer shouldn't need to know HOW text is cleaned, only
// that it CAN be cleaned.
// Cleaning rules used here:
//   - Convert everything to lowercase (so "Apple" == "apple")
//   - Strip out punctuation and digits, keep only letters
//   - Split on whitespace
//   - Drop empty tokens
class Tokenizer
{
public:
    // Splits a block of text into a vector of lowercase, cleaned words.
    static std::vector<std::string> tokenize(const std::string& text)
    {
        std::vector<std::string> tokens;
        std::string currentWord;

        for (char ch : text)
        {
            if (std::isalpha(static_cast<unsigned char>(ch)))
            {
                // Build up the current word, lowercased one letter at a time.
                currentWord += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            }
            else
            {
                // Any non-letter character (space, punctuation, digit, etc.)
                // marks the end of a word.
                if (!currentWord.empty())
                {
                    tokens.push_back(currentWord);
                    currentWord.clear();
                }
            }
        }

        // Don't forget the last word if the text didn't end with punctuation.
        if (!currentWord.empty())
        {
            tokens.push_back(currentWord);
        }

        return tokens;
    }
};

// Struct: Posting
// A "posting" is the standard information-retrieval term for
// one entry in an inverted index's list: it says "this word
// appears in this document, this many times."
struct Posting
{
    int documentId;
    int termFrequency; // how many times the word appears in that document

    Posting(int docId, int freq) : documentId(docId), termFrequency(freq) {}
};

// Class: InvertedIndex
// ------------------------------------------------------------
// The heart of the search engine.
//
// An inverted index flips the usual "document -> words" mapping
// around into "word -> documents". That's why it's called
// "inverted" -- instead of asking "what words are in document 5?"
// we can instantly ask "which documents contain the word cat?"
//
// Internally we store:
//   word  ->  list of (documentId, termFrequency) pairs
//
// We also keep a record of every Document we've indexed, so we
// can look up file names, word counts, etc. when printing results.
class InvertedIndex
{
private:
    // The core map: each word points to a list of postings.
    std::unordered_map<std::string, std::vector<Posting>> index;

    // All documents we've indexed so far, keyed by document id.
    std::unordered_map<int, Document> documents;

    int nextDocumentId; // simple counter to hand out unique document ids

public:
    InvertedIndex() : nextDocumentId(0) {}

    // Reads a single text file, tokenizes it, and adds it to the index.
    void addDocument(const std::string& filePath)
    {
        std::ifstream file(filePath);
        if (!file.is_open())
        {
            std::cout << "  [skipped] Could not open: " << filePath << "\n";
            return;
        }

        // Read the whole file into one string.
        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string content = buffer.str();
        file.close();

        // Create a Document record for this file.
        std::string fileName = fs::path(filePath).filename().string();
        int docId = nextDocumentId++;
        Document doc(docId, filePath, fileName);

        // Break the file's text into words.
        std::vector<std::string> tokens = Tokenizer::tokenize(content);
        doc.totalWordCount = static_cast<int>(tokens.size());

        // Count how many times each word appears in THIS document.
        // (We need per-document frequency, not just "does it appear".)
        std::unordered_map<std::string, int> wordFrequencyInDoc;
        for (const std::string& word : tokens)
        {
            wordFrequencyInDoc[word]++;
        }

        // Now push one posting per unique word into the global index.
        for (const auto& entry : wordFrequencyInDoc)
        {
            const std::string& word = entry.first;
            int frequency = entry.second;
            index[word].push_back(Posting(docId, frequency));
        }

        // Save the document metadata for later lookups.
        documents.insert({docId, doc});

        std::cout << "  [indexed] " << fileName
                  << " (" << doc.totalWordCount << " words)\n";
    }

    // Loads every .txt file found in a given folder.
    void addDocumentsFromFolder(const std::string& folderPath)
    {
        if (!fs::exists(folderPath) || !fs::is_directory(folderPath))
        {
            std::cout << "Folder not found: " << folderPath << "\n";
            return;
        }

        for (const auto& entry : fs::directory_iterator(folderPath))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".txt")
            {
                addDocument(entry.path().string());
            }
        }
    }

    // Returns true if the given word exists anywhere in the index.
    bool hasWord(const std::string& word) const
    {
        return index.find(word) != index.end();
    }

    // Returns the posting list for a word (empty vector if word is unknown).
    const std::vector<Posting>& getPostings(const std::string& word) const
    {
        static const std::vector<Posting> emptyList; // returned when word isn't found
        auto it = index.find(word);
        if (it == index.end())
        {
            return emptyList;
        }
        return it->second;
    }

    // Total number of documents currently indexed.
    int totalDocumentCount() const
    {
        return static_cast<int>(documents.size());
    }

    // Fetch a Document by id. Throws if the id doesn't exist, but in this
    // program we only ever call it with ids we already know are valid.
    const Document& getDocument(int docId) const
    {
        return documents.at(docId);
    }

    // How many documents contain this word at least once.
    // This is exactly the "document frequency" used in TF-IDF.
    int documentFrequencyOf(const std::string& word) const
    {
        auto it = index.find(word);
        if (it == index.end())
        {
            return 0;
        }
        return static_cast<int>(it->second.size());
    }
};

// Struct: SearchResult
// A small data holder used to return ranked results from the
// search engine: which document, and how relevant it is.
struct SearchResult
{
    int documentId;
    double score;

    SearchResult(int docId, double s) : documentId(docId), score(s) {}
};

// Class: SearchEngine
// Sits on top of an InvertedIndex and answers user queries.
//
// Search strategy used here (kept deliberately simple):
//   1. Tokenize the query the same way documents were tokenized.
//   2. Find the set of documents that contain EVERY query word
//      (this is the "AND" part -- all terms must be present).
//   3. Score each surviving document using TF-IDF, summed across
//      all query words.
//   4. Sort by score, descending, and return the results.
//
// TF-IDF recap (the formula we use):
//   TF  (term frequency)      = how often the word appears in THIS doc
//   IDF (inverse doc frequency) = log( totalDocs / docsContainingWord )
//   TF-IDF score for a word in a doc = TF * IDF
//
// Intuition: a word that appears often in a document, but rarely
// across the whole collection, is a strong signal that the
// document is "about" that word. That's why IDF punishes common
// words (like "the") and rewards rare, distinctive ones.
class SearchEngine
{
private:
    const InvertedIndex& index;

    // Computes the TF-IDF score of a single word for a single document.
    double tfIdfScore(const std::string& word, int termFrequencyInDoc) const
    {
        int totalDocs = index.totalDocumentCount();
        int docsWithWord = index.documentFrequencyOf(word);

        if (docsWithWord == 0 || totalDocs == 0)
        {
            return 0.0; // word doesn't exist anywhere -- no score
        }

        double termFrequency = static_cast<double>(termFrequencyInDoc);

        // +1.0 inside the log keeps things stable and avoids log(1) = 0
        // wiping out the score when a word appears in every document.
        double inverseDocFrequency =
            std::log(static_cast<double>(totalDocs) / static_cast<double>(docsWithWord)) + 1.0;

        return termFrequency * inverseDocFrequency;
    }

public:
    explicit SearchEngine(const InvertedIndex& idx) : index(idx) {}

    // Runs an AND query: every word in the query must appear in a
    // document for that document to be considered a match.
    std::vector<SearchResult> search(const std::string& query) const
    {
        std::vector<std::string> queryWords = Tokenizer::tokenize(query);

        if (queryWords.empty())
        {
            return {};
        }

        // If ANY query word doesn't exist in the index at all, then no
        // document can possibly satisfy an AND query -- short-circuit.
        for (const std::string& word : queryWords)
        {
            if (!index.hasWord(word))
            {
                return {};
            }
        }

        // Step 1: find the set of candidate documents using AND logic.
        // We start with the documents that contain the first query word,
        // then repeatedly intersect with documents containing each
        // subsequent word. Only documents surviving every intersection
        // remain at the end.
        std::set<int> candidateDocIds;
        {
            const std::vector<Posting>& firstWordPostings = index.getPostings(queryWords[0]);
            for (const Posting& posting : firstWordPostings)
            {
                candidateDocIds.insert(posting.documentId);
            }
        }

        for (size_t i = 1; i < queryWords.size(); ++i)
        {
            std::set<int> docsWithThisWord;
            const std::vector<Posting>& postings = index.getPostings(queryWords[i]);
            for (const Posting& posting : postings)
            {
                docsWithThisWord.insert(posting.documentId);
            }

            // Keep only the documents present in BOTH sets so far.
            std::set<int> intersection;
            std::set_intersection(
                candidateDocIds.begin(), candidateDocIds.end(),
                docsWithThisWord.begin(), docsWithThisWord.end(),
                std::inserter(intersection, intersection.begin())
            );
            candidateDocIds = intersection;

            // No need to keep going if nothing matches anymore.
            if (candidateDocIds.empty())
            {
                return {};
            }
        }

        // Step 2: score each candidate document by summing the TF-IDF
        // score of every query word for that document.
        std::vector<SearchResult> results;

        for (int docId : candidateDocIds)
        {
            double totalScore = 0.0;

            for (const std::string& word : queryWords)
            {
                const std::vector<Posting>& postings = index.getPostings(word);

                // Find this document's term frequency for the current word.
                for (const Posting& posting : postings)
                {
                    if (posting.documentId == docId)
                    {
                        totalScore += tfIdfScore(word, posting.termFrequency);
                        break;
                    }
                }
            }

            results.push_back(SearchResult(docId, totalScore));
        }

        // Step 3: sort so the most relevant (highest score) comes first.
        std::sort(results.begin(), results.end(),
                  [](const SearchResult& a, const SearchResult& b)
                  {
                      return a.score > b.score;
                  });

        return results;
    }
};

// Function: printWelcomeBanner
// Just a friendly header so the CLI doesn't feel bare.
void printWelcomeBanner()
{
    std::cout << "   In-Memory C++ Search Engine  (a tiny, local 'Google')\n";
}

// Function: printHelp
// Shows the user what commands are available in the CLI loop.
void printHelp()
{
    std::cout << "\nCommands:\n";
    std::cout << "  <any text>   Search for documents matching ALL of those words\n";
    std::cout << "  :help        Show this help message again\n";
    std::cout << "  :exit        Quit the program\n\n";
}

// Function: runSearchLoop
// The main command-line interface. Keeps asking the user for a
// query, runs it through the SearchEngine, and prints results
// in a clean, readable format until the user exits.
void runSearchLoop(const InvertedIndex& index)
{
    SearchEngine engine(index);
    printHelp();

    std::string queryLine;
    while (true)
    {
        std::cout << "search> ";
        if (!std::getline(std::cin, queryLine))
        {
            break; // input stream closed (e.g. Ctrl+D), just exit cleanly
        }

        if (queryLine.empty())
        {
            continue;
        }

        if (queryLine == ":exit")
        {
            std::cout << "Goodbye!\n";
            break;
        }

        if (queryLine == ":help")
        {
            printHelp();
            continue;
        }

        std::vector<SearchResult> results = engine.search(queryLine);

        if (results.empty())
        {
            std::cout << "No documents matched all of those words.\n\n";
            continue;
        }

        std::cout << "\nFound " << results.size() << " matching document(s):\n";

        int rank = 1;
        for (const SearchResult& result : results)
        {
            const Document& doc = index.getDocument(result.documentId);
            std::cout << "  " << rank << ". " << doc.fileName
                      << "   (score: " << result.score << ")\n";
            rank++;
        }

    }
}

// Function: main
// Entry point. Loads documents from a folder (asked from the
// user, with a sensible default), builds the index, then hands
// control over to the interactive search loop.
int main()
{
    printWelcomeBanner();

    std::cout << "\nEnter the path to a folder containing .txt files\n";
    std::cout << "(press Enter to use the default './sample_docs'): ";

    std::string folderPath;
    std::getline(std::cin, folderPath);

    if (folderPath.empty())
    {
        folderPath = "./sample_docs";
    }

    std::cout << "\nIndexing documents from: " << folderPath << "\n";

    InvertedIndex index;
    index.addDocumentsFromFolder(folderPath);

    if (index.totalDocumentCount() == 0)
    {
        std::cout << "\nNo .txt documents were indexed. ";
        std::cout << "Add some .txt files to that folder and run the program again.\n";
        return 0;
    }

    std::cout << "\nIndexing complete: " << index.totalDocumentCount()
              << " document(s) loaded.\n";

    runSearchLoop(index);

    return 0;
}
