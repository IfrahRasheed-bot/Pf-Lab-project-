// ============================================================================
//  library.cpp
//  Core procedural logic for the Smart Library Management System.
//  Uses only structs, arrays, loops, conditionals, pointers/references,
//  basic C-strings, and fstream file handling.
// ============================================================================

#include "library.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>

using namespace std;

// ----------------------------------------------------------------------------
// String & Utility Helpers
// ----------------------------------------------------------------------------

// Safely copies src into dest and guarantees null-termination.
void safeCopy(char* dest, const char* src, int maxLen) {
    if (maxLen <= 0) return;
    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

// Copies a lowercase version of src into dest for case-insensitive matching.
void toLowerCopy(char* dest, const char* src, int maxLen) {
    if (maxLen <= 0) return;
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dest[i] = '\0';
}

// Removes leading and trailing spaces, tabs, and line endings in place.
void trimWhitespace(char* str) {
    int start = 0;
    while (str[start] != '\0' && isspace((unsigned char)str[start])) {
        start++;
    }

    int len = (int)strlen(str);
    int end = len - 1;
    while (end >= start && isspace((unsigned char)str[end])) {
        end--;
    }

    int out = 0;
    for (int i = start; i <= end; i++) {
        str[out++] = str[i];
    }
    str[out] = '\0';
}

bool equalsIgnoreCase(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return false;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

bool containsIgnoreCase(const char* text, const char* query) {
    if (query[0] == '\0') return true;
    char lowText[256];
    char lowQuery[256];
    toLowerCopy(lowText, text, (int)sizeof(lowText));
    toLowerCopy(lowQuery, query, (int)sizeof(lowQuery));
    return strstr(lowText, lowQuery) != nullptr;
}

bool isBlankText(const char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isspace((unsigned char)str[i])) {
            return false;
        }
    }
    return true;
}

bool parsePositiveInt(const char* str, int& outValue) {
    char temp[64];
    safeCopy(temp, str, (int)sizeof(temp));
    trimWhitespace(temp);

    if (temp[0] == '\0') return false;

    int value = 0;
    for (int i = 0; temp[i] != '\0'; i++) {
        if (!isdigit((unsigned char)temp[i])) {
            return false;
        }
        int digit = temp[i] - '0';
        if (value > 100000) return false; // Prevent unrealistic overflow
        value = value * 10 + digit;
    }

    outValue = value;
    return true;
}

void getTodayDate(char* outDate, int maxLen) {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    if (local != nullptr) {
        snprintf(outDate, maxLen, "%04d-%02d-%02d",
                 local->tm_year + 1900,
                 local->tm_mon + 1,
                 local->tm_mday);
    } else {
        safeCopy(outDate, "2026-01-01", maxLen);
    }
}

// Helper: extracts the next pipe-delimited ('|') field from a line buffer.
static void extractNextField(const char* line, int& pos, char* out, int maxLen) {
    int i = 0;
    while (line[pos] != '\0' && line[pos] != '|') {
        if (i < maxLen - 1) {
            out[i++] = line[pos];
        }
        pos++;
    }
    out[i] = '\0';
    if (line[pos] == '|') {
        pos++; // Skip delimiter
    }
}

// Helper: parses one pipe-delimited line into a Book struct.
static bool parseBookLine(const char* line, Book& book) {
    char temp[512];
    safeCopy(temp, line, (int)sizeof(temp));
    trimWhitespace(temp);
    if (temp[0] == '\0') return false;

    char issuedFlag[8];
    int pos = 0;

    extractNextField(temp, pos, book.id, ID_LEN);
    extractNextField(temp, pos, book.title, TITLE_LEN);
    extractNextField(temp, pos, book.author, AUTHOR_LEN);
    extractNextField(temp, pos, book.category, CATEGORY_LEN);
    extractNextField(temp, pos, issuedFlag, (int)sizeof(issuedFlag));
    extractNextField(temp, pos, book.studentName, STUDENT_LEN);
    extractNextField(temp, pos, book.issueDate, DATE_LEN);

    trimWhitespace(book.id);
    trimWhitespace(book.title);
    trimWhitespace(book.author);
    trimWhitespace(book.category);
    trimWhitespace(issuedFlag);
    trimWhitespace(book.studentName);
    trimWhitespace(book.issueDate);

    if (book.id[0] == '\0' || book.title[0] == '\0') {
        return false;
    }

    book.isIssued = (issuedFlag[0] == '1');
    if (!book.isIssued) {
        book.studentName[0] = '\0';
        book.issueDate[0] = '\0';
    }
    return true;
}

// Helper: builds a Book struct cleanly without using constructors.
static void fillBook(Book& b, const char* id, const char* title,
                     const char* author, const char* category,
                     bool isIssued, const char* student, const char* date) {
    safeCopy(b.id, id, ID_LEN);
    safeCopy(b.title, title, TITLE_LEN);
    safeCopy(b.author, author, AUTHOR_LEN);
    safeCopy(b.category, category, CATEGORY_LEN);
    b.isIssued = isIssued;
    safeCopy(b.studentName, isIssued ? student : "", STUDENT_LEN);
    safeCopy(b.issueDate, isIssued ? date : "", DATE_LEN);
}

// ----------------------------------------------------------------------------
// File Handling (fstream)
// ----------------------------------------------------------------------------

void seedDefaultBooks(Book books[], int& bookCount) {
    bookCount = 0;
    fillBook(books[bookCount++], "B101", "The C Programming Language", "Brian Kernighan", "Programming", false, "", "");
    fillBook(books[bookCount++], "B102", "Clean Code", "Robert C. Martin", "Programming", true, "Ali Khan", "2026-12-15");
    fillBook(books[bookCount++], "B103", "Starting Out with C++", "Tony Gaddis", "Programming", false, "", "");
    fillBook(books[bookCount++], "B104", "Introduction to Algorithms", "Thomas Cormen", "Programming", false, "", "");
    fillBook(books[bookCount++], "B105", "A Brief History of Time", "Stephen Hawking", "Science", false, "", "");
    fillBook(books[bookCount++], "B106", "Cosmos", "Carl Sagan", "Science", true, "Sara Ahmed", "2026-12-10");
    fillBook(books[bookCount++], "B107", "Astrophysics in a Hurry", "Neil deGrasse Tyson", "Science", false, "", "");
    fillBook(books[bookCount++], "B108", "The Selfish Gene", "Richard Dawkins", "Science", false, "", "");
    fillBook(books[bookCount++], "B109", "Discrete Mathematics", "Kenneth Rosen", "Math", false, "", "");
    fillBook(books[bookCount++], "B110", "Calculus Early Transcendentals", "James Stewart", "Math", false, "", "");
    fillBook(books[bookCount++], "B111", "Linear Algebra Done Right", "Sheldon Axler", "Math", false, "", "");
    fillBook(books[bookCount++], "B112", "Sapiens", "Yuval Noah Harari", "History", false, "", "");
    fillBook(books[bookCount++], "B113", "Guns, Germs, and Steel", "Jared Diamond", "History", true, "Bilal Tariq", "2026-12-18");
    fillBook(books[bookCount++], "B114", "The Silk Roads", "Peter Frankopan", "History", false, "", "");
    fillBook(books[bookCount++], "B115", "To Kill a Mockingbird", "Harper Lee", "Literature", false, "", "");
    fillBook(books[bookCount++], "B116", "1984", "George Orwell", "Literature", false, "", "");
    fillBook(books[bookCount++], "B117", "The Alchemist", "Paulo Coelho", "Literature", false, "", "");
    fillBook(books[bookCount++], "B118", "Pride and Prejudice", "Jane Austen", "Literature", false, "", "");
}

bool loadBooksFromFile(Book books[], int& bookCount, const char* filename) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        // File does not exist yet: seed starter books and create the file.
        seedDefaultBooks(books, bookCount);
        saveBooksToFile(books, bookCount, filename);
        return false;
    }

    bookCount = 0;
    char line[512];
    while (inFile.getline(line, sizeof(line)) && bookCount < MAX_BOOKS) {
        Book parsed;
        if (parseBookLine(line, parsed)) {
            books[bookCount++] = parsed;
        }
    }

    inFile.close();
    return true;
}

bool saveBooksToFile(const Book books[], int bookCount, const char* filename) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        return false;
    }

    for (int i = 0; i < bookCount; i++) {
        outFile << books[i].id << '|'
                << books[i].title << '|'
                << books[i].author << '|'
                << books[i].category << '|'
                << (books[i].isIssued ? 1 : 0) << '|'
                << (books[i].isIssued ? books[i].studentName : "") << '|'
                << (books[i].isIssued ? books[i].issueDate : "") << '\n';
    }

    outFile.close();
    return true;
}

// ----------------------------------------------------------------------------
// Core Library Operations
// ----------------------------------------------------------------------------

LibraryStats computeStats(const Book books[], int bookCount) {
    LibraryStats stats;
    stats.totalBooks = bookCount;
    stats.availableBooks = 0;
    stats.issuedBooks = 0;

    for (int i = 0; i < bookCount; i++) {
        if (books[i].isIssued) {
            stats.issuedBooks++;
        } else {
            stats.availableBooks++;
        }
    }
    return stats;
}

int findBookIndexById(const Book books[], int bookCount, const char* id) {
    char cleanId[ID_LEN];
    safeCopy(cleanId, id, ID_LEN);
    trimWhitespace(cleanId);
    if (cleanId[0] == '\0') return -1;

    for (int i = 0; i < bookCount; i++) {
        if (equalsIgnoreCase(books[i].id, cleanId)) {
            return i;
        }
    }
    return -1;
}

bool addBook(Book books[], int& bookCount,
             const char* id, const char* title,
             const char* author, const char* category,
             char* statusMsg, int msgLen) {
    if (bookCount >= MAX_BOOKS) {
        safeCopy(statusMsg, "Library is full (maximum 200 books reached).", msgLen);
        return false;
    }

    char cleanId[ID_LEN];
    char cleanTitle[TITLE_LEN];
    char cleanAuthor[AUTHOR_LEN];
    char cleanCategory[CATEGORY_LEN];

    safeCopy(cleanId, id, ID_LEN);
    safeCopy(cleanTitle, title, TITLE_LEN);
    safeCopy(cleanAuthor, author, AUTHOR_LEN);
    safeCopy(cleanCategory, category, CATEGORY_LEN);

    trimWhitespace(cleanId);
    trimWhitespace(cleanTitle);
    trimWhitespace(cleanAuthor);
    trimWhitespace(cleanCategory);

    if (cleanId[0] == '\0' || cleanTitle[0] == '\0' ||
        cleanAuthor[0] == '\0' || cleanCategory[0] == '\0') {
        safeCopy(statusMsg, "Please fill in all 4 fields before saving.", msgLen);
        return false;
    }

    if (findBookIndexById(books, bookCount, cleanId) != -1) {
        snprintf(statusMsg, msgLen, "Book ID '%s' already exists. Use a unique ID.", cleanId);
        return false;
    }

    fillBook(books[bookCount], cleanId, cleanTitle, cleanAuthor, cleanCategory, false, "", "");
    bookCount++;

    if (!saveBooksToFile(books, bookCount, DATA_FILE)) {
        safeCopy(statusMsg, "Book added in memory, but failed to save to books.txt.", msgLen);
        return false;
    }

    snprintf(statusMsg, msgLen, "Success! Added '%s' (%s) and saved to books.txt.", cleanTitle, cleanId);
    return true;
}

int searchBooks(const Book books[], int bookCount,
                const char* query, int searchMode,
                int resultIndices[], int maxResults) {
    char cleanQuery[TITLE_LEN];
    safeCopy(cleanQuery, query, TITLE_LEN);
    trimWhitespace(cleanQuery);

    int count = 0;
    for (int i = 0; i < bookCount && count < maxResults; i++) {
        bool match = false;

        if (cleanQuery[0] == '\0') {
            match = true;
        } else if (searchMode == SEARCH_ID) {
            match = containsIgnoreCase(books[i].id, cleanQuery);
        } else if (searchMode == SEARCH_TITLE) {
            match = containsIgnoreCase(books[i].title, cleanQuery);
        } else {
            match = containsIgnoreCase(books[i].id, cleanQuery) ||
                    containsIgnoreCase(books[i].title, cleanQuery);
        }

        if (match) {
            resultIndices[count++] = i;
        }
    }
    return count;
}

bool issueBook(Book books[], int bookCount,
               const char* id, const char* studentName,
               const char* issueDate,
               char* statusMsg, int msgLen) {
    char cleanId[ID_LEN];
    char cleanStudent[STUDENT_LEN];
    char cleanDate[DATE_LEN];

    safeCopy(cleanId, id, ID_LEN);
    safeCopy(cleanStudent, studentName, STUDENT_LEN);
    safeCopy(cleanDate, issueDate, DATE_LEN);

    trimWhitespace(cleanId);
    trimWhitespace(cleanStudent);
    trimWhitespace(cleanDate);

    if (cleanId[0] == '\0') {
        safeCopy(statusMsg, "Please enter a Book ID to issue.", msgLen);
        return false;
    }

    int idx = findBookIndexById(books, bookCount, cleanId);
    if (idx == -1) {
        snprintf(statusMsg, msgLen, "No book found with ID '%s'.", cleanId);
        return false;
    }

    if (books[idx].isIssued) {
        snprintf(statusMsg, msgLen, "Already issued to %s on %s.",
                 books[idx].studentName, books[idx].issueDate);
        return false;
    }

    if (cleanStudent[0] == '\0') {
        safeCopy(statusMsg, "Please enter the student's name.", msgLen);
        return false;
    }

    if (cleanDate[0] == '\0') {
        getTodayDate(cleanDate, DATE_LEN);
    }

    books[idx].isIssued = true;
    safeCopy(books[idx].studentName, cleanStudent, STUDENT_LEN);
    safeCopy(books[idx].issueDate, cleanDate, DATE_LEN);

    if (!saveBooksToFile(books, bookCount, DATA_FILE)) {
        safeCopy(statusMsg, "Issued in memory, but failed to update books.txt.", msgLen);
        return false;
    }

    snprintf(statusMsg, msgLen, "Issued '%s' to %s (%s). File updated!",
             books[idx].title, cleanStudent, cleanDate);
    return true;
}

bool returnBook(Book books[], int bookCount,
                const char* id,
                char* statusMsg, int msgLen) {
    char cleanId[ID_LEN];
    safeCopy(cleanId, id, ID_LEN);
    trimWhitespace(cleanId);

    if (cleanId[0] == '\0') {
        safeCopy(statusMsg, "Please enter a Book ID to return.", msgLen);
        return false;
    }

    int idx = findBookIndexById(books, bookCount, cleanId);
    if (idx == -1) {
        snprintf(statusMsg, msgLen, "No book found with ID '%s'.", cleanId);
        return false;
    }

    if (!books[idx].isIssued) {
        snprintf(statusMsg, msgLen, "'%s' is already marked as Available.", books[idx].title);
        return false;
    }

    char prevStudent[STUDENT_LEN];
    safeCopy(prevStudent, books[idx].studentName, STUDENT_LEN);

    books[idx].isIssued = false;
    books[idx].studentName[0] = '\0';
    books[idx].issueDate[0] = '\0';

    if (!saveBooksToFile(books, bookCount, DATA_FILE)) {
        safeCopy(statusMsg, "Returned in memory, but failed to update books.txt.", msgLen);
        return false;
    }

    snprintf(statusMsg, msgLen, "Returned '%s' from %s. Now Available!",
             books[idx].title, prevStudent);
    return true;
}

// ----------------------------------------------------------------------------
// Smart Features
// ----------------------------------------------------------------------------

// Finds up to maxRecs (usually 3) other AVAILABLE books in the same category.
int getSmartRecommendations(const Book books[], int bookCount,
                            int targetBookIndex,
                            int recIndices[], int maxRecs) {
    if (targetBookIndex < 0 || targetBookIndex >= bookCount || maxRecs <= 0) {
        return 0;
    }

    int count = 0;
    const char* targetCategory = books[targetBookIndex].category;

    for (int i = 0; i < bookCount && count < maxRecs; i++) {
        if (i == targetBookIndex) continue;        // Skip the same book
        if (books[i].isIssued) continue;           // Suggest only available books
        if (equalsIgnoreCase(books[i].category, targetCategory)) {
            recIndices[count++] = i;
        }
    }
    return count;
}

// Calculates late fine: free for the first 14 days, then $2 per extra day.
FineResult calculateLateFine(int daysKept) {
    FineResult r;
    r.daysKept = daysKept;
    r.allowedDays = MAX_BORROW_DAYS;
    r.finePerDay = FINE_PER_DAY;

    if (daysKept > MAX_BORROW_DAYS) {
        r.overdueDays = daysKept - MAX_BORROW_DAYS;
        r.totalFine = r.overdueDays * FINE_PER_DAY;
        r.isOverdue = true;
    } else {
        r.overdueDays = 0;
        r.totalFine = 0;
        r.isOverdue = false;
    }
    return r;
}
