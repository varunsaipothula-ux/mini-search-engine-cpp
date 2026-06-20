# In-Memory C++ Search Engine (Mini Google)

A small, self-contained search engine written in modern C++ (C++17). It loads
a folder of `.txt` documents into memory, builds an **inverted index**, and
lets you run **AND-based keyword searches** ranked by **TF-IDF relevance** —
the same core ideas real search engines like Google are built on, just
scaled down and written so a student can actually read every line.

Everything lives in a single file, `search_engine.cpp`, organized into clean
classes with comments explaining *why*, not just *what*.

---

## Features

- **Tokenization** — strips punctuation/digits, lowercases everything, and
  splits text into clean words.
- **Inverted Indexing** — maps each word to the list of documents (and how
  often it appears in each) that contain it, instead of storing documents as
  flat blobs of text.
- **AND-based Querying** — a multi-word search only returns documents that
  contain *every* word in the query (set intersection over posting lists).
- **TF-IDF Ranking** — matching documents are scored and sorted by relevance
  using the classic Term Frequency × Inverse Document Frequency formula.
- **Simple CLI** — type a query, get ranked results, repeat. No flags, no
  config files, no platform-specific tricks.

---

## How It Works

### 1. Indexing

Every `.txt` file in the chosen folder is read, tokenized, and added to an
`InvertedIndex`. For each document we record, per unique word, how many
times that word occurred (its **term frequency**). The index ends up looking
conceptually like this:

```
"search"  -> [(doc2, freq=2), (doc5, freq=1)]
"engine"  -> [(doc2, freq=1), (doc5, freq=1)]
"dog"     -> [(doc1, freq=2), (doc3, freq=1)]
...
```

### 2. Querying

A query like `search engine` is tokenized the same way documents are. The
engine finds every document containing `"search"`, then intersects that set
with every document containing `"engine"`. Only documents containing **both**
words survive — this is the AND behaviour.

### 3. Ranking (TF-IDF)

Each surviving document is scored by summing the TF-IDF value of every query
word for that document:

```
TF (term frequency)        = how many times the word appears in this document
IDF (inverse doc frequency) = log(totalDocuments / documentsContainingWord) + 1
score (per word)            = TF * IDF
```

**Intuition:** a word that shows up a lot in one document but rarely across
the whole collection is a strong signal that the document is specifically
*about* that word. Common words that appear in almost every document end up
with a low IDF, so they barely affect the ranking — exactly what you want.

Results are sorted highest score first.

---

## Project Structure

```
.
├── search_engine.cpp   # the entire engine: classes, logic, CLI — one file
├── sample_docs/        # a few example .txt files to try searches on
│   ├── doc1.txt
│   ├── doc2.txt
│   ├── doc3.txt
│   ├── doc4.txt
│   └── doc5.txt
├── README.md
└── .gitignore
```

### Key Classes (in `search_engine.cpp`)

| Class            | Responsibility                                              |
|-------------------|--------------------------------------------------------------|
| `Document`        | Holds metadata for one loaded text file (id, path, word count). |
| `Tokenizer`       | Static helper that turns raw text into clean lowercase tokens. |
| `Posting`         | One (documentId, termFrequency) entry in the inverted index. |
| `InvertedIndex`   | Builds and stores the word → documents mapping; loads files from disk. |
| `SearchResult`    | Holds a (documentId, score) pair returned from a search.     |
| `SearchEngine`    | Runs AND queries against an `InvertedIndex` and ranks results with TF-IDF. |

This separation mirrors how real search systems are structured: a
tokenizer, an index, and a query/ranking layer, each with one job.

---

## Building

Requires a C++17-capable compiler (for `std::filesystem`). No external
libraries needed.

```bash
g++ -std=c++17 -Wall -Wextra -O2 -o search_engine search_engine.cpp
```

This produces an executable named `search_engine` (or `search_engine.exe`
on Windows, if compiled there).

---

## Running

```bash
./search_engine
```

You'll be prompted for a folder of `.txt` files to index. Press Enter to use
the bundled `./sample_docs` folder, or type a path to your own folder.

```
   In-Memory C++ Search Engine  (a tiny, local 'Google')

Enter the path to a folder containing .txt files
(press Enter to use the default './sample_docs'):

Indexing documents from: ./sample_docs
  [indexed] doc1.txt (29 words)
  [indexed] doc2.txt (35 words)
  [indexed] doc3.txt (34 words)
  [indexed] doc4.txt (31 words)
  [indexed] doc5.txt (34 words)

Indexing complete: 5 document(s) loaded.

Commands:
  <any text>   Search for documents matching ALL of those words
  :help        Show this help message again
  :exit        Quit the program

search> dogs pets

Found 2 matching document(s):
  1. doc3.txt   (score: 7.66516)
  2. doc1.txt   (score: 3.83258)

search> c++ programming

Found 1 matching document(s):
  1. doc4.txt   (score: 13.0472)

search> :exit
Goodbye!
```

### CLI Commands

| Command         | Effect                                  |
|------------------|------------------------------------------|
| `<any words>`    | Searches for documents containing **all** of those words |
| `:help`          | Reprints the command list                |
| `:exit`          | Quits the program                        |

---

## Trying It on Your Own Documents

1. Create a folder anywhere (e.g. `my_docs/`).
2. Drop in any number of `.txt` files.
3. Run the program and enter the folder path when prompted.
4. Search away.

---

## Design Notes / Why It's Built This Way

- **Single file, plain classes** — easy to read top-to-bottom, no jumping
  between headers and source files, no build system required beyond a
  single compiler invocation.
- **No macros, no `#ifdef` platform guards** — keeps the code approachable;
  `std::filesystem` already handles cross-platform path/directory logic for us.
- **`unordered_map` for the index** — average O(1) lookup per word, which is
  what makes search fast even as the document collection grows.
- **`set_intersection` for AND queries** — a clean, standard-library way to
  express "documents that satisfy every condition," rather than hand-rolling
  nested loops.
- **TF-IDF instead of plain word-count** — rewards documents where a query
  term is both frequent locally and rare globally, which is a much better
  relevance signal than just counting matches.

---

## Possible Extensions (Good DSA/OOP Practice Ideas)

- Add OR / phrase queries (`"exact phrase"` matching).
- Persist the index to disk (serialize/deserialize) instead of rebuilding
  every run.
- Add stop-word removal (ignore "the", "is", "and", etc.).
- Add stemming (e.g. "running" → "run") for better recall.
- Support PDF or `.md` files in addition to `.txt`.
- Add a basic GUI or REST API layer on top of the same `SearchEngine` class.

---

## License

This project is free to use for learning, coursework, and portfolio purposes.
