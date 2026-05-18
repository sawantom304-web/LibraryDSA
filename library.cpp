#include "library.h"

// ════════════════════════════════════════════
//  LINKED LIST
// ════════════════════════════════════════════
void LinkedList::insert(const Book& b) {
    LLNode* node = new LLNode(b);
    node->next = head;
    head = node;
    size++;
}
void LinkedList::remove(int bookId) {
    LLNode* cur = head, *prev = nullptr;
    while (cur) {
        if (cur->data.id == bookId) {
            if (prev) prev->next = cur->next;
            else      head = cur->next;
            delete cur;
            size--;
            return;
        }
        prev = cur; cur = cur->next;
    }
}
Book* LinkedList::findById(int id) {
    for (LLNode* c = head; c; c = c->next)
        if (c->data.id == id) return &c->data;
    return nullptr;
}
Book* LinkedList::findByISBN(const string& isbn) {
    for (LLNode* c = head; c; c = c->next)
        if (c->data.isbn == isbn) return &c->data;
    return nullptr;
}
// Full-text search: title, author, genre (case-insensitive linear scan)
vector<Book*> LinkedList::linearSearch(const string& keyword) {
    vector<Book*> results;
    string kw = keyword;
    transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (LLNode* c = head; c; c = c->next) {
        string t = c->data.title, a = c->data.author, g = c->data.genre;
        transform(t.begin(),t.end(),t.begin(),::tolower);
        transform(a.begin(),a.end(),a.begin(),::tolower);
        transform(g.begin(),g.end(),g.begin(),::tolower);
        if (t.find(kw)!=string::npos || a.find(kw)!=string::npos || g.find(kw)!=string::npos)
            results.push_back(&c->data);
    }
    return results;
}
void LinkedList::display() const {
    for (LLNode* c = head; c; c = c->next) {
        cout << "  [" << setw(3) << c->data.id << "] "
             << left << setw(35) << c->data.title
             << " | " << setw(20) << c->data.author
             << " | Avail: " << c->data.availableCopies << "/" << c->data.totalCopies << "\n";
    }
}
LinkedList::~LinkedList() {
    LLNode* c = head;
    while (c) { LLNode* n = c->next; delete c; c = n; }
}

// ════════════════════════════════════════════
//  BST by ID
// ════════════════════════════════════════════
BSTNodeID* BSTbyID::insertHelper(BSTNodeID* node, int id, Book* ptr) {
    if (!node) return new BSTNodeID(id, ptr);
    if (id < node->bookId) node->left  = insertHelper(node->left,  id, ptr);
    else if (id > node->bookId) node->right = insertHelper(node->right, id, ptr);
    return node;
}
void BSTbyID::insert(int id, Book* ptr) { root = insertHelper(root, id, ptr); }
Book* BSTbyID::searchHelper(BSTNodeID* node, int id) {
    if (!node) return nullptr;
    if (id == node->bookId) return node->bookPtr;
    if (id < node->bookId)  return searchHelper(node->left,  id);
    return searchHelper(node->right, id);
}
Book* BSTbyID::search(int id) { return searchHelper(root, id); }
void BSTbyID::inorderHelper(BSTNodeID* node, vector<Book*>& result) {
    if (!node) return;
    inorderHelper(node->left, result);
    result.push_back(node->bookPtr);
    inorderHelper(node->right, result);
}
void BSTbyID::inorder(vector<Book*>& result) { inorderHelper(root, result); }

// ════════════════════════════════════════════
//  BST by ISBN
// ════════════════════════════════════════════
BSTNodeISBN* BSTbyISBN::insertHelper(BSTNodeISBN* node, const string& isbn, Book* ptr) {
    if (!node) return new BSTNodeISBN(isbn, ptr);
    if (isbn < node->isbn) node->left  = insertHelper(node->left,  isbn, ptr);
    else if (isbn > node->isbn) node->right = insertHelper(node->right, isbn, ptr);
    return node;
}
void BSTbyISBN::insert(const string& isbn, Book* ptr) { root = insertHelper(root, isbn, ptr); }
Book* BSTbyISBN::searchHelper(BSTNodeISBN* node, const string& isbn) {
    if (!node) return nullptr;
    if (isbn == node->isbn) return node->bookPtr;
    if (isbn < node->isbn)  return searchHelper(node->left,  isbn);
    return searchHelper(node->right, isbn);
}
Book* BSTbyISBN::search(const string& isbn) { return searchHelper(root, isbn); }

// ════════════════════════════════════════════
//  LOCATION GRAPH
// ════════════════════════════════════════════
void LocationGraph::addLocation(int id, const string& name) {
    locations[id] = {id, name, {}};
    adj[id] = {};
}
void LocationGraph::addEdge(int a, int b, int dist) {
    adj[a].push_back({b, dist});
    adj[b].push_back({a, dist});
}
void LocationGraph::addBook(int locId, int bookId, int copies) {
    locations[locId].inventory[bookId] = copies;
}
void LocationGraph::updateInventory(int locId, int bookId, int delta) {
    locations[locId].inventory[bookId] += delta;
    if (locations[locId].inventory[bookId] < 0)
        locations[locId].inventory[bookId] = 0;
}
vector<pair<int,string>> LocationGraph::findBookLocations(int bookId) {
    vector<pair<int,string>> result;
    for (auto& [id, loc] : locations) {
        auto it = loc.inventory.find(bookId);
        if (it != loc.inventory.end() && it->second > 0)
            result.push_back({it->second, loc.name});
    }
    return result;
}
vector<int> LocationGraph::shortestPath(int src, int dst) {
    // BFS
    unordered_map<int,int> parent;
    queue<int> q;
    q.push(src); parent[src] = -1;
    while (!q.empty()) {
        int cur = q.front(); q.pop();
        if (cur == dst) break;
        for (auto [nb, _] : adj[cur])
            if (!parent.count(nb)) { parent[nb] = cur; q.push(nb); }
    }
    vector<int> path;
    if (!parent.count(dst)) return path;
    for (int cur = dst; cur != -1; cur = parent[cur]) path.push_back(cur);
    reverse(path.begin(), path.end());
    return path;
}
void LocationGraph::displayNetwork() const {
    cout << "\n  Location Network:\n";
    for (auto& [id, loc] : locations) {
        cout << "  [" << id << "] " << loc.name << "  -> ";
        for (auto [nb, d] : adj.at(id))
            cout << locations.at(nb).name << "(dist=" << d << ")  ";
        cout << "\n";
        cout << "       Inventory: ";
        for (auto [bid, cnt] : loc.inventory)
            cout << "BookID=" << bid << "(" << cnt << ") ";
        cout << "\n";
    }
}

// ════════════════════════════════════════════
//  CHECKOUT STACK
// ════════════════════════════════════════════
void CheckoutStack::push(const CheckoutRecord& r) { stk.push(r); }
CheckoutRecord CheckoutStack::pop() {
    CheckoutRecord r = stk.top(); stk.pop(); return r;
}
CheckoutRecord CheckoutStack::top() const { return stk.top(); }
void CheckoutStack::display() const {
    if (stk.empty()) { cout << "  Stack is empty.\n"; return; }
    stack<CheckoutRecord> tmp = stk;
    while (!tmp.empty()) {
        auto r = tmp.top(); tmp.pop();
        cout << "  Book:" << r.bookTitle << " <- Borrower:" << r.borrowerName << "\n";
    }
}

// ════════════════════════════════════════════
//  RESERVATION QUEUE
// ════════════════════════════════════════════
void ReservationQueue::enqueue(const Reservation& r) { q.push(r); }
Reservation ReservationQueue::dequeue() { Reservation r = q.front(); q.pop(); return r; }
void ReservationQueue::display() const {
    if (q.empty()) { cout << "  Queue is empty.\n"; return; }
    queue<Reservation> tmp = q;
    int pos = 1;
    while (!tmp.empty()) {
        auto r = tmp.front(); tmp.pop();
        cout << "  " << pos++ << ". " << r.borrowerName << " waiting for: " << r.bookTitle << "\n";
    }
}

// ════════════════════════════════════════════
//  RECOMMENDATION GRAPH  (DFS)
// ════════════════════════════════════════════
void RecommendationGraph::addEdge(int a, int b) {
    adj[a].push_back(b);
    adj[b].push_back(a);
}
void RecommendationGraph::buildFromCatalog(const vector<Book*>& books) {
    // Link books with same genre or author
    for (int i = 0; i < (int)books.size(); i++) {
        for (int j = i+1; j < (int)books.size(); j++) {
            if (books[i]->genre == books[j]->genre ||
                books[i]->author == books[j]->author)
                addEdge(books[i]->id, books[j]->id);
        }
    }
}
void RecommendationGraph::dfsHelper(int node, int depth,
    unordered_map<int,bool>& visited, vector<int>& result) {
    if (depth == 0 || visited[node]) return;
    visited[node] = true;
    for (int nb : adj[node]) {
        if (!visited[nb]) {
            result.push_back(nb);
            dfsHelper(nb, depth-1, visited, result);
        }
    }
}
vector<int> RecommendationGraph::dfsRecommend(int startBookId, int depth) {
    unordered_map<int,bool> visited;
    visited[startBookId] = true;
    vector<int> result;
    dfsHelper(startBookId, depth, visited, result);
    return result;
}

// ════════════════════════════════════════════
//  OVERDUE PREDICTOR  (Greedy scoring)
// ════════════════════════════════════════════
double OverduePredictor::predict(const Book& book, const Borrower& borrower) {
    double score = 0.0;
    // Factor 1: borrower's overdue history (0..0.5)
    score += min(0.5, borrower.overdueCount * 0.1);
    // Factor 2: genre risk (fiction/thriller = higher)
    if (book.genre == "Fiction" || book.genre == "Thriller") score += 0.2;
    else if (book.genre == "Reference") score += 0.05;
    else score += 0.1;
    // Factor 3: how many books borrower currently has (>2 = risk)
    if ((int)borrower.currentBooks.size() > 2) score += 0.2;
    else if ((int)borrower.currentBooks.size() > 1) score += 0.1;
    // Factor 4: book popularity (high demand = returned faster, lower risk)
    if (book.checkoutCount > 20) score -= 0.1;
    return max(0.0, min(1.0, score));
}
vector<pair<CheckoutRecord,double>> OverduePredictor::flagHighRisk(
    const vector<CheckoutRecord>& active,
    const unordered_map<int,Borrower>& borrowers,
    const unordered_map<int,Book*>& bookIndex,
    double threshold) {

    vector<pair<CheckoutRecord,double>> result;
    for (auto& rec : active) {
        if (rec.returned) continue;
        auto bit = bookIndex.find(rec.bookId);
        auto bwit = borrowers.find(rec.borrowerId);
        if (bit == bookIndex.end() || bwit == borrowers.end()) continue;
        double score = predict(*bit->second, bwit->second);
        if (score >= threshold)
            result.push_back({rec, score});
    }
    sort(result.begin(), result.end(),
         [](auto& a, auto& b){ return a.second > b.second; });
    return result;
}

// ════════════════════════════════════════════
//  SHELF OPTIMISER  (Greedy)
// ════════════════════════════════════════════
vector<ShelfSlot> ShelfOptimizer::optimize(const vector<Book*>& books, int slotsPerLevel) {
    vector<Book*> sorted = books;
    sort(sorted.begin(), sorted.end(),
         [](Book* a, Book* b){ return a->checkoutCount > b->checkoutCount; });

    vector<ShelfSlot> layout;
    int pos = 0;
    for (auto* b : sorted) {
        int level;
        if      (pos < slotsPerLevel)             level = 1; // eye level
        else if (pos < slotsPerLevel * 2)          level = 2; // mid
        else                                       level = 3; // bottom
        ShelfSlot s;
        s.level    = level;
        s.position = pos % slotsPerLevel + 1;
        s.bookId   = b->id;
        s.label    = b->title.substr(0, 20);
        layout.push_back(s);
        pos++;
    }
    return layout;
}
void ShelfOptimizer::display(const vector<ShelfSlot>& layout) const {
    cout << "\n  ┌─────────────────────────────────────────┐\n";
    cout << "  │           SHELF LAYOUT                  │\n";
    cout << "  ├─────────────────────────────────────────┤\n";
    string lvlNames[] = {"", "Eye Level (Best)", "Mid Level", "Bottom Level"};
    int curLvl = 0;
    for (auto& s : layout) {
        if (s.level != curLvl) {
            curLvl = s.level;
            cout << "  │  *** " << lvlNames[curLvl] << " ***\n";
        }
        cout << "  │  Slot " << s.position << ": [ID=" << setw(3) << s.bookId << "] "
             << left << setw(22) << s.label << "│\n";
    }
    cout << "  └─────────────────────────────────────────┘\n";
}

// ════════════════════════════════════════════
//  SORTER
// ════════════════════════════════════════════
void Sorter::sortByPopularity(vector<Book*>& books) {
    sort(books.begin(), books.end(),
         [](Book* a, Book* b){ return a->checkoutCount > b->checkoutCount; });
}
void Sorter::sortByCheckoutFrequency(vector<Book*>& books) {
    sort(books.begin(), books.end(),
         [](Book* a, Book* b){ return a->checkoutCount > b->checkoutCount; });
}
void Sorter::sortByAuthor(vector<Book*>& books) {
    sort(books.begin(), books.end(),
         [](Book* a, Book* b){ return a->author < b->author; });
}
void Sorter::sortByTitle(vector<Book*>& books) {
    sort(books.begin(), books.end(),
         [](Book* a, Book* b){ return a->title < b->title; });
}
