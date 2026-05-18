#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <queue>
#include <stack>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <sstream>
using namespace std;

// ─────────────────────────────────────────────
//  BOOK
// ─────────────────────────────────────────────
struct Book {
    int     id;
    string  isbn;
    string  title;
    string  author;
    string  genre;
    int     year;
    int     totalCopies;
    int     availableCopies;
    int     checkoutCount;   // for popularity
    double  overdueScore;    // predicted overdue likelihood

    Book() : id(0), totalCopies(1), availableCopies(1), checkoutCount(0), overdueScore(0.0) {}
    Book(int id, string isbn, string title, string author,
         string genre, int year, int copies = 1)
        : id(id), isbn(isbn), title(title), author(author),
          genre(genre), year(year), totalCopies(copies),
          availableCopies(copies), checkoutCount(0), overdueScore(0.0) {}
};

// ─────────────────────────────────────────────
//  BORROWER
// ─────────────────────────────────────────────
struct Borrower {
    int    id;
    string name;
    string email;
    int    overdueCount;
    vector<int> currentBooks;   // book IDs checked out
    vector<int> historyBooks;   // all-time book IDs

    Borrower() : id(0), overdueCount(0) {}
    Borrower(int id, string name, string email)
        : id(id), name(name), email(email), overdueCount(0) {}
};

// ─────────────────────────────────────────────
//  CHECKOUT RECORD
// ─────────────────────────────────────────────
struct CheckoutRecord {
    int    bookId;
    int    borrowerId;
    string borrowerName;
    string bookTitle;
    time_t checkoutDate;
    time_t dueDate;
    bool   returned;
    bool   wasOverdue;

    CheckoutRecord() : bookId(0), borrowerId(0), checkoutDate(0), dueDate(0), returned(false), wasOverdue(false) {}
};

// ─────────────────────────────────────────────
//  SHELF SLOT (for greedy shelf optimisation)
// ─────────────────────────────────────────────
struct ShelfSlot {
    int    level;       // 1=eye-level, 2=mid, 3=bottom
    int    position;
    int    bookId;
    string label;
};

// ────────────────────────────────────────────────────────
//  1. LINKED LIST  — Book Catalog
// ────────────────────────────────────────────────────────
struct LLNode {
    Book    data;
    LLNode* next;
    LLNode(Book b) : data(b), next(nullptr) {}
};

class LinkedList {
public:
    LLNode* head;
    int     size;
    LinkedList() : head(nullptr), size(0) {}

    void insert(const Book& b);
    void remove(int bookId);
    Book* findById(int id);
    Book* findByISBN(const string& isbn);
    vector<Book*> linearSearch(const string& keyword);  // full-text
    void display() const;
    ~LinkedList();
};

// ────────────────────────────────────────────────────────
//  2. BST  — by ID  &  by ISBN
// ────────────────────────────────────────────────────────
struct BSTNodeID {
    int      bookId;
    Book*    bookPtr;
    BSTNodeID* left;
    BSTNodeID* right;
    BSTNodeID(int id, Book* p) : bookId(id), bookPtr(p), left(nullptr), right(nullptr) {}
};

class BSTbyID {
public:
    BSTNodeID* root;
    BSTbyID() : root(nullptr) {}
    void   insert(int id, Book* ptr);
    Book*  search(int id);
    void   inorder(vector<Book*>& result);
private:
    BSTNodeID* insertHelper(BSTNodeID* node, int id, Book* ptr);
    Book*      searchHelper(BSTNodeID* node, int id);
    void       inorderHelper(BSTNodeID* node, vector<Book*>& result);
};

struct BSTNodeISBN {
    string      isbn;
    Book*       bookPtr;
    BSTNodeISBN* left;
    BSTNodeISBN* right;
    BSTNodeISBN(string s, Book* p) : isbn(s), bookPtr(p), left(nullptr), right(nullptr) {}
};

class BSTbyISBN {
public:
    BSTNodeISBN* root;
    BSTbyISBN() : root(nullptr) {}
    void  insert(const string& isbn, Book* ptr);
    Book* search(const string& isbn);
private:
    BSTNodeISBN* insertHelper(BSTNodeISBN* node, const string& isbn, Book* ptr);
    Book*        searchHelper(BSTNodeISBN* node, const string& isbn);
};

// ────────────────────────────────────────────────────────
//  3. GRAPH  — Location Network
// ────────────────────────────────────────────────────────
struct Location {
    int    id;
    string name;
    unordered_map<int,int> inventory; // bookId -> copies available
};

class LocationGraph {
public:
    unordered_map<int, Location>          locations;
    unordered_map<int, vector<pair<int,int>>> adj; // locationId -> {neighbour, distance}

    void addLocation(int id, const string& name);
    void addEdge(int a, int b, int distance);
    void addBook(int locId, int bookId, int copies);
    void updateInventory(int locId, int bookId, int delta);
    vector<pair<int,string>> findBookLocations(int bookId);
    void displayNetwork() const;
    // BFS shortest path
    vector<int> shortestPath(int src, int dst);
};

// ────────────────────────────────────────────────────────
//  4. STACK  — Undo last checkout
// ────────────────────────────────────────────────────────
class CheckoutStack {
    stack<CheckoutRecord> stk;
public:
    void   push(const CheckoutRecord& r);
    CheckoutRecord pop();
    CheckoutRecord top() const;
    bool   empty() const { return stk.empty(); }
    void   display() const;
};

// ────────────────────────────────────────────────────────
//  5. QUEUE  — Reservation requests
// ────────────────────────────────────────────────────────
struct Reservation {
    int    borrowerId;
    int    bookId;
    string borrowerName;
    string bookTitle;
    time_t requestDate;
};

class ReservationQueue {
    queue<Reservation> q;
public:
    void      enqueue(const Reservation& r);
    Reservation dequeue();
    bool      empty() const { return q.empty(); }
    void      display() const;
    int       size()  const { return (int)q.size(); }
};

// ────────────────────────────────────────────────────────
//  6. RECOMMENDATION GRAPH  — DFS suggestions
// ────────────────────────────────────────────────────────
class RecommendationGraph {
    unordered_map<int, vector<int>> adj;  // bookId -> similar book IDs
public:
    void addEdge(int a, int b);
    vector<int> dfsRecommend(int startBookId, int depth = 3);
    void buildFromCatalog(const vector<Book*>& books);
private:
    void dfsHelper(int node, int depth, unordered_map<int,bool>& visited, vector<int>& result);
};

// ────────────────────────────────────────────────────────
//  7. OVERDUE PREDICTION  — Greedy / DP hybrid
// ────────────────────────────────────────────────────────
class OverduePredictor {
public:
    // returns overdue-likelihood score 0..1
    double predict(const Book& book, const Borrower& borrower);
    // predict for all active checkouts and flag high-risk
    vector<pair<CheckoutRecord,double>> flagHighRisk(
        const vector<CheckoutRecord>& active,
        const unordered_map<int,Borrower>& borrowers,
        const unordered_map<int,Book*>& bookIndex,
        double threshold = 0.6);
};

// ────────────────────────────────────────────────────────
//  8. SHELF OPTIMISER  — Greedy
// ────────────────────────────────────────────────────────
class ShelfOptimizer {
public:
    // assigns books to shelf levels based on checkout frequency
    vector<ShelfSlot> optimize(const vector<Book*>& books, int slotsPerLevel = 5);
    void display(const vector<ShelfSlot>& layout) const;
};

// ────────────────────────────────────────────────────────
//  9. SORTING
// ────────────────────────────────────────────────────────
class Sorter {
public:
    static void sortByPopularity(vector<Book*>& books);
    static void sortByCheckoutFrequency(vector<Book*>& books);
    static void sortByAuthor(vector<Book*>& books);
    static void sortByTitle(vector<Book*>& books);
};

// ────────────────────────────────────────────────────────
//  LIBRARY SYSTEM  — ties everything together
// ────────────────────────────────────────────────────────
class LibrarySystem {
public:
    LinkedList          catalog;
    BSTbyID             bstID;
    BSTbyISBN           bstISBN;
    LocationGraph       locationGraph;
    CheckoutStack       checkoutStack;
    ReservationQueue    reservationQueue;
    RecommendationGraph recGraph;
    OverduePredictor    predictor;
    ShelfOptimizer      shelfOptimizer;

    unordered_map<int, Borrower>   borrowers;
    vector<CheckoutRecord>         allRecords;
    vector<CheckoutRecord>         activeCheckouts;
    unordered_map<int, Book*>      bookIndex;   // quick id->ptr
    int nextBookId     = 1;
    int nextBorrowerId = 1;

    // ── CRUD ──
    void addBook(const string& isbn, const string& title,
                 const string& author, const string& genre,
                 int year, int copies = 1, int locId = 1);
    void addBorrower(const string& name, const string& email);
    void addLocation(int id, const string& name);
    void connectLocations(int a, int b, int dist = 1);

    // ── OPERATIONS ──
    bool checkout(int bookId, int borrowerId, int daysAllowed = 14);
    bool returnBook(int bookId, int borrowerId);
    bool undoLastCheckout();
    void makeReservation(int bookId, int borrowerId);
    void processNextReservation();

    // ── SEARCH ──
    void searchByKeyword(const string& kw);
    void searchById(int id);
    void searchByISBN(const string& isbn);

    // ── RECOMMENDATIONS ──
    void showRecommendations(int bookId);

    // ── REPORTS ──
    void showAllBooks();
    void showActiveCheckouts();
    void showOverduePredictions();
    void showShelfLayout();
    void showSortedCatalog(int mode);   // 1=popularity 2=freq 3=author 4=title
    void showLocationNetwork();
    void showBorrowerInfo(int id);
    void showAnalytics();

    // ── MENU ──
    void runMenu();

private:
    void seedData();
    string timeStr(time_t t) const;
    void printHeader(const string& title) const;
};
