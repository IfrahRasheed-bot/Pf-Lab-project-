#ifndef LIBRARY_H
#define LIBRARY_H

// ============================================================================
//  library.h
//  Constants, plain data structures (POD structs), and function prototypes
//  for the Smart Library Management System (pure procedural C++).
// ============================================================================

// Capacity & field size limits (fixed-size arrays, no vectors/STL containers)
const int MAX_BOOKS       = 200;
const int ID_LEN          = 16;
const int TITLE_LEN       = 80;
const int AUTHOR_LEN      = 60;
const int CATEGORY_LEN    = 32;
const int STUDENT_LEN     = 50;
const int DATE_LEN        = 16;

// Late fine rules (easy to customize)
const int MAX_BORROW_DAYS = 14;   // Days allowed before fine starts
const int FINE_PER_DAY    = 2;    // Fine amount per overdue day (in $)
const char CURRENCY_SYMBOL[] = "$";

// Data file name
const char DATA_FILE[] = "books.txt";

// Search modes
const int SEARCH_BOTH  = 0;
const int SEARCH_ID    = 1;
const int SEARCH_TITLE = 2;

// Plain struct representing one book (data only - NO classes, NO methods)
struct Book {
    char id[ID_LEN];
    char title[TITLE_LEN];
    char author[AUTHOR_LEN];
    char category[CATEGORY_LEN];
    bool isIssued;
    char studentName[STUDENT_LEN];
    char issueDate[DATE_LEN];
};

// Plain struct for library summary statistics
struct LibraryStats {
    int totalBooks;
    int availableBooks;
    int issuedBooks;
};

// Plain struct for fine calculation breakdown
struct FineResult {
    int daysKept;
    int allowedDays;
    int overdueDays;
    int finePerDay;
    int totalFine;
    bool isOverdue;
};

// ---------------- String helper functions ----------------
void safeCopy(char* dest, const char* src, int maxLen);
void toLowerCopy(char* dest, const char* src, int maxLen);
void trimWhitespace(char* str);
bool equalsIgnoreCase(const char* a, const char* b);
bool containsIgnoreCase(const char* text, const char* query);
bool isBlankText(const char* str);
bool parsePositiveInt(const char* str, int& outValue);
void getTodayDate(char* outDate, int maxLen);

// ---------------- File handling (fstream) ----------------
void seedDefaultBooks(Book books[], int& bookCount);
bool loadBooksFromFile(Book books[], int& bookCount, const char* filename);
bool saveBooksToFile(const Book books[], int bookCount, const char* filename);

// ---------------- Core library operations ----------------
LibraryStats computeStats(const Book books[], int bookCount);
int findBookIndexById(const Book books[], int bookCount, const char* id);

bool addBook(Book books[], int& bookCount,
             const char* id, const char* title,
             const char* author, const char* category,
             char* statusMsg, int msgLen);

int searchBooks(const Book books[], int bookCount,
                const char* query, int searchMode,
                int resultIndices[], int maxResults);

bool issueBook(Book books[], int bookCount,
               const char* id, const char* studentName,
               const char* issueDate,
               char* statusMsg, int msgLen);

bool returnBook(Book books[], int bookCount,
                const char* id,
                char* statusMsg, int msgLen);

// ---------------- Smart features ----------------
int getSmartRecommendations(const Book books[], int bookCount,
                            int targetBookIndex,
                            int recIndices[], int maxRecs);

FineResult calculateLateFine(int daysKept);

#endif // LIBRARY_H
