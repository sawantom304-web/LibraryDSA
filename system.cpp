#include "library.h"

// ─── helpers ────────────────────────────────
string LibrarySystem::timeStr(time_t t) const {
    if (!t) return "N/A";
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&t));
    return buf;
}
void LibrarySystem::printHeader(const string& title) const {
    int w = 60;
    cout << "\n" << string(w, '=') << "\n";
    int pad = (w - (int)title.size()) / 2;
    cout << string(pad, ' ') << title << "\n";
    cout << string(w, '=') << "\n";
}

// ─── ADD BOOK ────────────────────────────────
void LibrarySystem::addBook(const string& isbn, const string& title,
                             const string& author, const string& genre,
                             int year, int copies, int locId) {
    Book b(nextBookId++, isbn, title, author, genre, year, copies);
    catalog.insert(b);
    Book* ptr = catalog.findById(b.id);
    bstID.insert(b.id, ptr);
    bstISBN.insert(isbn, ptr);
    bookIndex[b.id] = ptr;
    if (locationGraph.locations.count(locId))
        locationGraph.addBook(locId, b.id, copies);
    cout << "  ✔ Book added: [" << b.id << "] " << title << "\n";
}

// ─── ADD BORROWER ────────────────────────────
void LibrarySystem::addBorrower(const string& name, const string& email) {
    Borrower bw(nextBorrowerId++, name, email);
    borrowers[bw.id] = bw;
    cout << "  ✔ Borrower added: [" << bw.id << "] " << name << "\n";
}

// ─── LOCATION OPS ────────────────────────────
void LibrarySystem::addLocation(int id, const string& name) {
    locationGraph.addLocation(id, name);
}
void LibrarySystem::connectLocations(int a, int b, int dist) {
    locationGraph.addEdge(a, b, dist);
}

// ─── CHECKOUT ────────────────────────────────
bool LibrarySystem::checkout(int bookId, int borrowerId, int daysAllowed) {
    Book* b = bstID.search(bookId);
    if (!b) { cout << "  ✘ Book not found.\n"; return false; }
    if (b->availableCopies <= 0) {
        cout << "  ✘ No copies available. Add to reservation queue? (1=Yes): ";
        int c; cin >> c;
        if (c == 1) makeReservation(bookId, borrowerId);
        return false;
    }
    if (!borrowers.count(borrowerId)) { cout << "  ✘ Borrower not found.\n"; return false; }

    b->availableCopies--;
    b->checkoutCount++;
    borrowers[borrowerId].currentBooks.push_back(bookId);
    borrowers[borrowerId].historyBooks.push_back(bookId);

    CheckoutRecord rec;
    rec.bookId       = bookId;
    rec.borrowerId   = borrowerId;
    rec.bookTitle    = b->title;
    rec.borrowerName = borrowers[borrowerId].name;
    rec.checkoutDate = time(nullptr);
    rec.dueDate      = rec.checkoutDate + daysAllowed * 86400;
    rec.returned     = false;
    rec.wasOverdue   = false;

    allRecords.push_back(rec);
    activeCheckouts.push_back(rec);
    checkoutStack.push(rec);

    // sync location inventory
    for (auto& [id, loc] : locationGraph.locations)
        if (loc.inventory.count(bookId) && loc.inventory[bookId] > 0) {
            locationGraph.updateInventory(id, bookId, -1);
            break;
        }

    cout << "  ✔ Checked out: \"" << b->title << "\" to " << borrowers[borrowerId].name
         << "  (due: " << timeStr(rec.dueDate) << ")\n";
    return true;
}

// ─── RETURN ──────────────────────────────────
bool LibrarySystem::returnBook(int bookId, int borrowerId) {
    Book* b = bstID.search(bookId);
    if (!b) { cout << "  ✘ Book not found.\n"; return false; }

    // find active record
    for (auto& rec : activeCheckouts) {
        if (rec.bookId == bookId && rec.borrowerId == borrowerId && !rec.returned) {
            rec.returned = true;
            b->availableCopies++;
            time_t now = time(nullptr);
            if (now > rec.dueDate) {
                rec.wasOverdue = true;
                borrowers[borrowerId].overdueCount++;
                cout << "  ⚠  Returned OVERDUE! Days late: "
                     << (now - rec.dueDate) / 86400 << "\n";
            }
            // remove from borrower's current list
            auto& cur = borrowers[borrowerId].currentBooks;
            cur.erase(remove(cur.begin(), cur.end(), bookId), cur.end());

            // sync location
            for (auto& [id, loc] : locationGraph.locations)
                if (loc.inventory.count(bookId)) {
                    locationGraph.updateInventory(id, bookId, 1);
                    break;
                }

            cout << "  ✔ Returned: \"" << b->title << "\"\n";

            // check reservation queue
            if (!reservationQueue.empty()) {
                cout << "  ℹ  Next in reservation queue notified.\n";
            }
            return true;
        }
    }
    cout << "  ✘ No active checkout found.\n";
    return false;
}

// ─── UNDO LAST CHECKOUT ──────────────────────
bool LibrarySystem::undoLastCheckout() {
    if (checkoutStack.empty()) { cout << "  ✘ Nothing to undo.\n"; return false; }
    CheckoutRecord rec = checkoutStack.pop();
    Book* b = bstID.search(rec.bookId);
    if (!b) return false;

    // check if still active (not returned yet)
    for (auto& ar : activeCheckouts) {
        if (ar.bookId == rec.bookId && ar.borrowerId == rec.borrowerId && !ar.returned) {
            ar.returned = true;
            b->availableCopies++;
            auto& cur = borrowers[rec.borrowerId].currentBooks;
            cur.erase(remove(cur.begin(), cur.end(), rec.bookId), cur.end());
            cout << "  ✔ Undo: Checkout of \"" << rec.bookTitle << "\" reversed.\n";
            return true;
        }
    }
    cout << "  ✘ Checkout already returned, cannot undo.\n";
    return false;
}

// ─── RESERVATION ─────────────────────────────
void LibrarySystem::makeReservation(int bookId, int borrowerId) {
    if (!bookIndex.count(bookId) || !borrowers.count(borrowerId)) {
        cout << "  ✘ Invalid book or borrower ID.\n"; return;
    }
    Reservation r;
    r.bookId       = bookId;
    r.borrowerId   = borrowerId;
    r.bookTitle    = bookIndex[bookId]->title;
    r.borrowerName = borrowers[borrowerId].name;
    r.requestDate  = time(nullptr);
    reservationQueue.enqueue(r);
    cout << "  ✔ Reservation added: " << r.borrowerName << " -> \"" << r.bookTitle << "\"\n";
}
void LibrarySystem::processNextReservation() {
    if (reservationQueue.empty()) { cout << "  Queue is empty.\n"; return; }
    Reservation r = reservationQueue.dequeue();
    cout << "  Processing reservation: " << r.borrowerName << " for \"" << r.bookTitle << "\"\n";
    checkout(r.bookId, r.borrowerId);
}

// ─── SEARCH ──────────────────────────────────
void LibrarySystem::searchByKeyword(const string& kw) {
    printHeader("FULL-TEXT SEARCH: \"" + kw + "\"");
    auto results = catalog.linearSearch(kw);
    if (results.empty()) { cout << "  No results found.\n"; return; }
    for (auto* b : results)
        cout << "  [" << setw(3) << b->id << "] " << left << setw(35) << b->title
             << " | " << setw(20) << b->author
             << " | " << b->genre
             << " | Avail: " << b->availableCopies << "\n";
}
void LibrarySystem::searchById(int id) {
    Book* b = bstID.search(id);
    printHeader("SEARCH BY ID: " + to_string(id));
    if (!b) { cout << "  Not found.\n"; return; }
    cout << "  ID     : " << b->id << "\n"
         << "  ISBN   : " << b->isbn << "\n"
         << "  Title  : " << b->title << "\n"
         << "  Author : " << b->author << "\n"
         << "  Genre  : " << b->genre << "\n"
         << "  Year   : " << b->year << "\n"
         << "  Copies : " << b->availableCopies << "/" << b->totalCopies << "\n"
         << "  Checkouts: " << b->checkoutCount << "\n";
}
void LibrarySystem::searchByISBN(const string& isbn) {
    Book* b = bstISBN.search(isbn);
    printHeader("SEARCH BY ISBN: " + isbn);
    if (!b) { cout << "  Not found.\n"; return; }
    cout << "  [" << b->id << "] " << b->title << " by " << b->author << "\n";
}

// ─── RECOMMENDATIONS ─────────────────────────
void LibrarySystem::showRecommendations(int bookId) {
    printHeader("RECOMMENDATIONS");
    Book* src = bstID.search(bookId);
    if (!src) { cout << "  Book not found.\n"; return; }
    cout << "  Because you liked: \"" << src->title << "\"\n\n";
    auto ids = recGraph.dfsRecommend(bookId, 4);
    if (ids.empty()) { cout << "  No recommendations available.\n"; return; }
    int cnt = 0;
    for (int id : ids) {
        Book* b = bstID.search(id);
        if (b) {
            cout << "  → [" << setw(3) << b->id << "] " << left << setw(35) << b->title
                 << " by " << b->author << " [" << b->genre << "]\n";
            if (++cnt >= 5) break;
        }
    }
}

// ─── SHOW ALL BOOKS ──────────────────────────
void LibrarySystem::showAllBooks() {
    printHeader("FULL CATALOG");
    catalog.display();
}

// ─── ACTIVE CHECKOUTS ────────────────────────
void LibrarySystem::showActiveCheckouts() {
    printHeader("ACTIVE CHECKOUTS");
    bool any = false;
    time_t now = time(nullptr);
    for (auto& r : activeCheckouts) {
        if (!r.returned) {
            any = true;
            bool overdue = now > r.dueDate;
            cout << "  " << (overdue ? "⚠  OVERDUE  " : "           ")
                 << "Book: " << left << setw(30) << r.bookTitle
                 << " | Borrower: " << setw(15) << r.borrowerName
                 << " | Due: " << timeStr(r.dueDate) << "\n";
        }
    }
    if (!any) cout << "  No active checkouts.\n";
}

// ─── OVERDUE PREDICTIONS ─────────────────────
void LibrarySystem::showOverduePredictions() {
    printHeader("OVERDUE RISK PREDICTION");
    auto flagged = predictor.flagHighRisk(activeCheckouts, borrowers, bookIndex, 0.4);
    if (flagged.empty()) { cout << "  No high-risk checkouts detected.\n"; return; }
    cout << "  " << left << setw(30) << "Book" << setw(18) << "Borrower" << "Risk Score\n";
    cout << "  " << string(58, '-') << "\n";
    for (auto& [rec, score] : flagged) {
        cout << "  " << setw(30) << rec.bookTitle
             << setw(18) << rec.borrowerName
             << fixed << setprecision(0) << score * 100 << "%\n";
    }
}

// ─── SHELF LAYOUT ────────────────────────────
void LibrarySystem::showShelfLayout() {
    printHeader("SHELF OPTIMISATION (Greedy)");
    vector<Book*> books;
    bstID.inorder(books);
    auto layout = shelfOptimizer.optimize(books);
    shelfOptimizer.display(layout);
}

// ─── SORTED CATALOG ──────────────────────────
void LibrarySystem::showSortedCatalog(int mode) {
    vector<Book*> books;
    bstID.inorder(books);
    string label;
    if      (mode == 1) { Sorter::sortByPopularity(books);        label = "SORTED BY POPULARITY"; }
    else if (mode == 2) { Sorter::sortByCheckoutFrequency(books); label = "SORTED BY CHECKOUT FREQUENCY"; }
    else if (mode == 3) { Sorter::sortByAuthor(books);            label = "SORTED BY AUTHOR"; }
    else                { Sorter::sortByTitle(books);             label = "SORTED BY TITLE"; }
    printHeader(label);
    for (auto* b : books)
        cout << "  [" << setw(3) << b->id << "] " << left << setw(35) << b->title
             << " | " << setw(20) << b->author
             << " | Checkouts: " << b->checkoutCount << "\n";
}

// ─── LOCATION NETWORK ────────────────────────
void LibrarySystem::showLocationNetwork() {
    printHeader("LOCATION NETWORK");
    locationGraph.displayNetwork();
}

// ─── BORROWER INFO ───────────────────────────
void LibrarySystem::showBorrowerInfo(int id) {
    printHeader("BORROWER INFO");
    if (!borrowers.count(id)) { cout << "  Not found.\n"; return; }
    auto& bw = borrowers[id];
    cout << "  ID       : " << bw.id << "\n"
         << "  Name     : " << bw.name << "\n"
         << "  Email    : " << bw.email << "\n"
         << "  Overdues : " << bw.overdueCount << "\n"
         << "  Currently holds " << bw.currentBooks.size() << " book(s).\n";
    for (int bid : bw.currentBooks) {
        Book* b = bstID.search(bid);
        if (b) cout << "    - [" << bid << "] " << b->title << "\n";
    }
}

// ─── ANALYTICS ───────────────────────────────
void LibrarySystem::showAnalytics() {
    printHeader("ANALYTICS REPORT");
    int total = 0, returned = 0, overdue = 0;
    for (auto& r : allRecords) {
        total++;
        if (r.returned) returned++;
        if (r.wasOverdue) overdue++;
    }
    cout << "  Total checkouts  : " << total << "\n"
         << "  Currently out    : " << total - returned << "\n"
         << "  Returned         : " << returned << "\n"
         << "  Overdue (ever)   : " << overdue << "\n"
         << "  Reservations queue: " << reservationQueue.size() << "\n\n";

    // top 3 books
    vector<Book*> books;
    bstID.inorder(books);
    Sorter::sortByPopularity(books);
    cout << "  Top 3 Most Checked-Out Books:\n";
    for (int i = 0; i < min(3, (int)books.size()); i++)
        cout << "    " << i+1 << ". " << books[i]->title
             << "  (" << books[i]->checkoutCount << " times)\n";
}

// ─── SEED DATA ───────────────────────────────
void LibrarySystem::seedData() {
    // Locations
    addLocation(1, "Main Campus Library");
    addLocation(2, "North Branch");
    addLocation(3, "South Branch");
    connectLocations(1, 2, 2);
    connectLocations(1, 3, 3);
    connectLocations(2, 3, 4);

    // Books
    addBook("978-0-06-112008-4", "To Kill a Mockingbird",   "Harper Lee",          "Fiction",  1960, 3, 1);
    addBook("978-0-7432-7356-5", "1984",                    "George Orwell",        "Dystopia", 1949, 2, 1);
    addBook("978-0-14-028329-7", "The Great Gatsby",        "F. Scott Fitzgerald",  "Fiction",  1925, 2, 2);
    addBook("978-0-06-093546-9", "To Kill a Mockingbird 2", "Harper Lee",          "Fiction",  1965, 1, 2);
    addBook("978-0-7432-7357-6", "Animal Farm",             "George Orwell",        "Fiction",  1945, 3, 1);
    addBook("978-0-14-028330-3", "Brave New World",         "Aldous Huxley",        "Dystopia", 1932, 2, 3);
    addBook("978-0-06-093547-6", "The Catcher in the Rye",  "J.D. Salinger",       "Fiction",  1951, 2, 1);
    addBook("978-0-7432-7358-7", "Lord of the Flies",       "William Golding",      "Thriller", 1954, 3, 2);
    addBook("978-0-14-028331-4", "Fahrenheit 451",          "Ray Bradbury",         "Dystopia", 1953, 2, 3);
    addBook("978-0-06-093548-3", "Of Mice and Men",         "John Steinbeck",       "Fiction",  1937, 2, 1);
    addBook("978-0-7432-7359-8", "The Alchemist",           "Paulo Coelho",         "Fiction",  1988, 4, 2);
    addBook("978-0-14-028332-1", "Data Structures",         "Thomas Cormen",        "Reference",2009, 5, 1);
    addBook("978-0-06-093549-0", "Algorithms Unlocked",     "Thomas Cormen",        "Reference",2013, 3, 3);
    addBook("978-0-14-028333-8", "Clean Code",              "Robert C. Martin",     "Reference",2008, 4, 1);
    addBook("978-0-7432-7360-5", "The Pragmatic Programmer","Andrew Hunt",          "Reference",1999, 3, 2);

    // Borrowers
    addBorrower("Alice Johnson",  "alice@college.edu");
    addBorrower("Bob Smith",      "bob@college.edu");
    addBorrower("Carol White",    "carol@college.edu");
    addBorrower("David Brown",    "david@college.edu");
    addBorrower("Eve Davis",      "eve@college.edu");

    // Simulate some checkouts to build popularity
    borrowers[1].overdueCount = 2;
    bookIndex[1]->checkoutCount = 25;
    bookIndex[2]->checkoutCount = 18;
    bookIndex[3]->checkoutCount = 12;
    bookIndex[4]->checkoutCount  = 7;
    bookIndex[5]->checkoutCount = 22;
    bookIndex[6]->checkoutCount = 9;
    bookIndex[7]->checkoutCount = 15;
    bookIndex[8]->checkoutCount = 19;
    bookIndex[12]->checkoutCount = 30;
    bookIndex[14]->checkoutCount = 27;

    // Build recommendation graph
    vector<Book*> books;
    bstID.inorder(books);
    recGraph.buildFromCatalog(books);

    cout << "\n  [Seed data loaded: " << catalog.size << " books, "
         << borrowers.size() << " borrowers, "
         << locationGraph.locations.size() << " locations]\n";
}

// ─── MAIN MENU ───────────────────────────────
void LibrarySystem::runMenu() {
    printHeader("DIGITAL LIBRARY SYSTEM  v1.0");
    cout << "  PS_08 | DSA C++ Project\n";
    seedData();

    while (true) {
        cout << "\n";
        cout << "  ╔══════════════════════════════════════╗\n";
        cout << "  ║           MAIN MENU                  ║\n";
        cout << "  ╠══════════════════════════════════════╣\n";
        cout << "  ║  1.  Add Book                        ║\n";
        cout << "  ║  2.  Add Borrower                    ║\n";
        cout << "  ║  3.  Checkout Book                   ║\n";
        cout << "  ║  4.  Return Book                     ║\n";
        cout << "  ║  5.  Undo Last Checkout              ║\n";
        cout << "  ║  6.  Make Reservation                ║\n";
        cout << "  ║  7.  Process Next Reservation        ║\n";
        cout << "  ║─────────────────────────────────────║\n";
        cout << "  ║  8.  Search by Keyword               ║\n";
        cout << "  ║  9.  Search by Book ID               ║\n";
        cout << "  ║  10. Search by ISBN                  ║\n";
        cout << "  ║─────────────────────────────────────║\n";
        cout << "  ║  11. Show Recommendations            ║\n";
        cout << "  ║  12. Show All Books                  ║\n";
        cout << "  ║  13. Active Checkouts                ║\n";
        cout << "  ║  14. Overdue Risk Predictions        ║\n";
        cout << "  ║  15. Shelf Layout (Greedy)           ║\n";
        cout << "  ║  16. Sorted Catalog                  ║\n";
        cout << "  ║  17. Location Network                ║\n";
        cout << "  ║  18. Borrower Info                   ║\n";
        cout << "  ║  19. Analytics Report                ║\n";
        cout << "  ║─────────────────────────────────────║\n";
        cout << "  ║  0.  Exit                            ║\n";
        cout << "  ╚══════════════════════════════════════╝\n";
        cout << "  Choice: ";

        int choice; cin >> choice;

        if (choice == 0) { cout << "  Goodbye!\n"; break; }

        if (choice == 1) {
            string isbn, title, author, genre; int year, copies, loc;
            cout << "  ISBN: "; cin >> isbn;
            cin.ignore();
            cout << "  Title: "; getline(cin, title);
            cout << "  Author: "; getline(cin, author);
            cout << "  Genre: "; getline(cin, genre);
            cout << "  Year: "; cin >> year;
            cout << "  Copies: "; cin >> copies;
            cout << "  Location ID (1-3): "; cin >> loc;
            addBook(isbn, title, author, genre, year, copies, loc);
        }
        else if (choice == 2) {
            string name, email; cin.ignore();
            cout << "  Name: "; getline(cin, name);
            cout << "  Email: "; cin >> email;
            addBorrower(name, email);
        }
        else if (choice == 3) {
            int bid, bwid;
            cout << "  Book ID: "; cin >> bid;
            cout << "  Borrower ID: "; cin >> bwid;
            checkout(bid, bwid);
        }
        else if (choice == 4) {
            int bid, bwid;
            cout << "  Book ID: "; cin >> bid;
            cout << "  Borrower ID: "; cin >> bwid;
            returnBook(bid, bwid);
        }
        else if (choice == 5) { undoLastCheckout(); }
        else if (choice == 6) {
            int bid, bwid;
            cout << "  Book ID: "; cin >> bid;
            cout << "  Borrower ID: "; cin >> bwid;
            makeReservation(bid, bwid);
        }
        else if (choice == 7) { processNextReservation(); }
        else if (choice == 8) {
            string kw; cin.ignore();
            cout << "  Keyword: "; getline(cin, kw);
            searchByKeyword(kw);
        }
        else if (choice == 9)  { int id; cout << "  Book ID: "; cin >> id; searchById(id); }
        else if (choice == 10) { string s; cout << "  ISBN: "; cin >> s; searchByISBN(s); }
        else if (choice == 11) { int id; cout << "  Book ID: "; cin >> id; showRecommendations(id); }
        else if (choice == 12) { showAllBooks(); }
        else if (choice == 13) { showActiveCheckouts(); }
        else if (choice == 14) { showOverduePredictions(); }
        else if (choice == 15) { showShelfLayout(); }
        else if (choice == 16) {
            cout << "  Sort by: 1=Popularity  2=Checkout Freq  3=Author  4=Title\n  Mode: ";
            int m; cin >> m; showSortedCatalog(m);
        }
        else if (choice == 17) { showLocationNetwork(); }
        else if (choice == 18) { int id; cout << "  Borrower ID: "; cin >> id; showBorrowerInfo(id); }
        else if (choice == 19) { showAnalytics(); }
        else { cout << "  Invalid choice.\n"; }
    }
}
