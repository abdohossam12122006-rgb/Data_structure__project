// ============================================================================
//  CONTACT MANAGER  -  Data Structures Course Project
//  SINGLE SUBMISSION FILE   ->   ContactManager_GX.cpp
//
//  Build:   g++ -std=c++17 -Wall -Wextra -g ContactManager_GX.cpp -o ContactManager
//  Run:     ./ContactManager
//  Leaks:   g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined
//               ContactManager_GX.cpp -o ContactManager_asan && ./ContactManager_asan
//           (or: valgrind --leak-check=full --error-exitcode=1 ./ContactManager)
//
//  ---------------------------------------------------------------------------
//  MERGE ORDER (agreed by the team - see section 2 of the brief)
//  ---------------------------------------------------------------------------
//    1. Contact_GX + shared helpers ......... Member 1   DONE
//    2. DoublyLinkedList_GX ................. Member 1   DONE
//    3. RecentlyViewed_GX (bonus) ........... Member 1   DONE
//    4. HashTable_GX ........................ Member 2   DONE
//    5. BST_GX .............................. Member 2   DONE
//    6. Trie_GX (bonus) ..................... Member 4   DONE
//    7. ContactManager_GX ................... Member 3   DONE
//    8. main() + menu ....................... Member 4   DONE
//
//  (RecentlyViewed_GX sits right after the list because ContactManager_GX owns
//   it and uses it; the brief's order list does not mention it explicitly.)
//
//  ---------------------------------------------------------------------------
//  HOW TO WORK ON THIS FILE  -  read before you type
//  ---------------------------------------------------------------------------
//  * Edit ONLY the section header that carries your name. Do not reformat or
//    "clean up" anyone else's section - that is how merge conflicts start.
//  * Each unfinished section starts with a line like
//        #define GX_STUB_M2_HASH 1        // TODO(Member 2): delete when done
//    Replace the stub bodies with the real code and DELETE that line. While any
//    GX_STUB_* line is still defined the program prints an "integration build"
//    banner at startup, so a half-finished file can never be submitted by
//    accident.
//  * OWNERSHIP RULE (the whole project depends on it):
//        DoublyLinkedList_GX is the ONLY owner of Contact_GX memory.
//        HashTable_GX / BST_GX / Trie_GX / RecentlyViewed_GX store
//        non-owning Contact_GX* pointers and never call delete on a contact.
//        -> the only "delete contact" in this file is inside
//           DoublyLinkedList_GX::remove() / clear() / its destructor.
//  * Delete order in the manager: hash -> BST -> trie -> recently-viewed
//    forget -> list remove (list LAST, because it frees).
//  * Reuse the shared helpers below instead of re-writing them:
//        toLower_GX(s)          case-insensitive copy of a string
//        contactLess_GX(a, b)   the project's A-Z order (name, then phone)
//        printContact_GX(c, o)  the "Name | Phone | Email" line
// ============================================================================

#include <cctype>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================================
//  SECTION 1 of 8  -  Contact_GX and the shared helpers                (Member 1)
//  SECTION 2 of 8  -  DoublyLinkedList_GX                              (Member 1)
//  SECTION 3 of 8  -  RecentlyViewed_GX (bonus)                        (Member 1)
// ----------------------------------------------------------------------------
//  Owner of every Contact_GX is the list below - no other section may delete
//  a contact. The helpers are shared; do not duplicate them.
// ============================================================================
// ============================================================================

// ----------------------------------------------------------------------------
//  Contact_GX  -  one heap-allocated contact record.
//
//  This is a plain node (no access control) so every structure and the
//  manager can read the fields directly. prev/next belong to the doubly
//  linked list and are maintained only by DoublyLinkedList_GX.
// ----------------------------------------------------------------------------
struct Contact_GX {
    std::string name;   // displayed exactly as typed
    std::string phone;  // unique ID of the contact
    std::string email;
    Contact_GX* prev;   // owned by DoublyLinkedList_GX
    Contact_GX* next;   // owned by DoublyLinkedList_GX

    Contact_GX(const std::string& name_,
               const std::string& phone_,
               const std::string& email_)
        : name(name_), phone(phone_), email(email_), prev(nullptr), next(nullptr) {}

    // A contact is identified by its phone number, so copying one is never
    // what we want (it would create a second object with the same ID and
    // break the "list is the sole owner" rule).
    Contact_GX(const Contact_GX&) = delete;
    Contact_GX& operator=(const Contact_GX&) = delete;
};

// ----------------------------------------------------------------------------
//  Helpers shared by every structure (kept inline so each member's snippet
//  stays self-contained; Member 1 deletes the duplicates during integration
//  and keeps this single copy).
// ----------------------------------------------------------------------------

// Lower-cased copy of a string, used for case-insensitive comparisons.
// Names are compared case-insensitively but always displayed as typed.
inline std::string toLower_GX(const std::string& s) {
    std::string out(s);
    for (std::string::size_type i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

// Total order used by the list, the BST and the Trie:
//   1) name, case-insensitive, ascending A-Z
//   2) tie on the same name  ->  phone, ascending (phones are digit strings,
//      so lexicographic order is numeric order for equal-length numbers)
// This makes the A-Z display deterministic even with duplicate names.
inline bool contactLess_GX(const Contact_GX* a, const Contact_GX* b) {
    const std::string la = toLower_GX(a->name);
    const std::string lb = toLower_GX(b->name);
    if (la != lb) return la < lb;
    return a->phone < b->phone;
}

// One line in the exact format required by the brief: Name | Phone | Email
inline void printContact_GX(const Contact_GX* c, std::ostream& out) {
    out << c->name << " | " << c->phone << " | " << c->email;
}

// ----------------------------------------------------------------------------
//  DoublyLinkedList_GX  -  sorted A-Z list, SOLE OWNER of every Contact_GX.
//
//  Complexity:
//      insertSorted  O(n)  (walk to the insert position)
//      remove        O(1)  (unlink with prev/next, then delete)
//      unlink        O(1)  (unlink only, used by updateContact)
//      displayAll    O(n)
//      size/empty    O(1)
//      clear / dtor  O(n)
// ----------------------------------------------------------------------------
class DoublyLinkedList_GX {
public:
    DoublyLinkedList_GX();
    ~DoublyLinkedList_GX();

    // Copying would make two owners for the same nodes -> double delete.
    DoublyLinkedList_GX(const DoublyLinkedList_GX&) = delete;
    DoublyLinkedList_GX& operator=(const DoublyLinkedList_GX&) = delete;

    // Inserts an already-allocated contact in A-Z order (case-insensitive,
    // ties broken by phone) and returns it. Returns nullptr if the pointer is
    // null or is already linked in this list (double-insert guard).
    Contact_GX* insertSorted(Contact_GX* c);

    // O(1): unlink from the list, then delete the node (the list owns it).
    // Does nothing for a pointer this list does not own / has already unlinked.
    void remove(Contact_GX* c);

    // O(1): unlink from the list but keep the node alive. Used by
    // ContactManager_GX::updateContact, which edits the fields and puts the
    // node back with insertSorted so the A-Z order stays correct.
    void unlink(Contact_GX* c);

    // Prints "Name | Phone | Email" per contact, nothing at all when empty
    // (the menu owner prints the headers / empty-state text).
    void displayAll(std::ostream& out = std::cout) const;

    int size() const { return size_; }
    bool empty() const { return head_ == nullptr; }
    Contact_GX* head() const { return head_; }
    Contact_GX* tail() const { return tail_; }

    // O(n) pointer lookup (debug / tests / manager sanity checks).
    bool owns(const Contact_GX* c) const;

    // Deletes every contact and resets the list to empty.
    void clear();

private:
    Contact_GX* head_;
    Contact_GX* tail_;
    int size_;

    // True when c is currently linked in this list. A node that was never
    // inserted (or was unlinked) has prev == next == nullptr and is not head.
    bool isLinked_GX(const Contact_GX* c) const;
};

DoublyLinkedList_GX::DoublyLinkedList_GX() : head_(nullptr), tail_(nullptr), size_(0) {}

DoublyLinkedList_GX::~DoublyLinkedList_GX() { clear(); }

bool DoublyLinkedList_GX::isLinked_GX(const Contact_GX* c) const {
    if (c == nullptr) return false;
    if (c == head_ || c == tail_) return true;
    return c->prev != nullptr || c->next != nullptr;
}

Contact_GX* DoublyLinkedList_GX::insertSorted(Contact_GX* c) {
    if (c == nullptr) return nullptr;      // nothing to insert
    if (isLinked_GX(c)) return nullptr;    // already in the list -> reject

    // Walk forward while the current node must stay before the new one.
    Contact_GX* cur = head_;
    while (cur != nullptr && contactLess_GX(cur, c)) {
        cur = cur->next;
    }

    if (cur == nullptr) {                  // append at tail
        c->prev = tail_;
        c->next = nullptr;
        if (tail_ != nullptr) tail_->next = c;
        else head_ = c;                    // list was empty
        tail_ = c;
    } else if (cur == head_) {             // insert at head
        c->prev = nullptr;
        c->next = head_;
        head_->prev = c;
        head_ = c;
    } else {                               // insert in the middle, before cur
        c->prev = cur->prev;
        c->next = cur;
        cur->prev->next = c;
        cur->prev = c;
    }

    ++size_;
    return c;
}

void DoublyLinkedList_GX::unlink(Contact_GX* c) {
    if (!isLinked_GX(c)) return;  // not ours (or already unlinked): no-op

    if (c->prev != nullptr) c->prev->next = c->next;
    else head_ = c->next;

    if (c->next != nullptr) c->next->prev = c->prev;
    else tail_ = c->prev;

    c->prev = nullptr;
    c->next = nullptr;
    --size_;
}

void DoublyLinkedList_GX::remove(Contact_GX* c) {
    if (!isLinked_GX(c)) return;  // never delete memory we do not own
    unlink(c);
    delete c;                     // the ONE place contacts are freed
}

void DoublyLinkedList_GX::displayAll(std::ostream& out) const {
    for (const Contact_GX* cur = head_; cur != nullptr; cur = cur->next) {
        printContact_GX(cur, out);
        out << '\n';
    }
}

bool DoublyLinkedList_GX::owns(const Contact_GX* c) const {
    for (const Contact_GX* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur == c) return true;
    }
    return false;
}

void DoublyLinkedList_GX::clear() {
    Contact_GX* cur = head_;
    while (cur != nullptr) {
        Contact_GX* next = cur->next;
        delete cur;           // the list owns every node it linked
        cur = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

// ----------------------------------------------------------------------------
//  RecentlyViewed_GX  (bonus)  -  last CAPACITY contacts that were accessed.
//
//  Its own small doubly linked list of NON-OWNING Contact_GX* pointers:
//      touch   O(1)  (move to front if present, else push front + trim)
//      forget  O(1)  (search is bounded by CAPACITY = 5)
//      display O(1)  (at most 5 lines)
//  forget() MUST be called when a contact is deleted, otherwise this list
//  keeps a dangling pointer -> use-after-free.
// ----------------------------------------------------------------------------
class RecentlyViewed_GX {
public:
    static constexpr int CAPACITY = 5;

    RecentlyViewed_GX();
    ~RecentlyViewed_GX();

    RecentlyViewed_GX(const RecentlyViewed_GX&) = delete;
    RecentlyViewed_GX& operator=(const RecentlyViewed_GX&) = delete;

    // Marks c as the most recently viewed contact.
    // Already present -> move to front. New -> push front, drop the oldest
    // entry when the list exceeds CAPACITY.
    void touch(Contact_GX* c);

    // Removes c from the history (call this before deleting c).
    void forget(Contact_GX* c);

    // Most recent first, in the same "Name | Phone | Email" line format.
    // Prints nothing when the history is empty.
    void display(std::ostream& out = std::cout) const;

    int size() const { return size_; }
    bool empty() const { return head_ == nullptr; }
    bool contains(const Contact_GX* c) const { return findNode_GX(c) != nullptr; }

    // Most-recent-first copy of the pointers (handy for tests / menu code).
    std::vector<Contact_GX*> snapshot() const;

    // Forgets everything (frees history nodes only, never the contacts).
    void clear();

private:
    // A history entry. It does not own `contact`.
    struct HistoryNode_GX {
        Contact_GX* contact;
        HistoryNode_GX* prev;
        HistoryNode_GX* next;
        explicit HistoryNode_GX(Contact_GX* c)
            : contact(c), prev(nullptr), next(nullptr) {}
    };

    HistoryNode_GX* head_;  // most recently viewed
    HistoryNode_GX* tail_;  // oldest
    int size_;

    HistoryNode_GX* findNode_GX(const Contact_GX* c) const;
    void pushFront_GX(Contact_GX* c);
    void detach_GX(HistoryNode_GX* node);
    void dropOldest_GX();
};

RecentlyViewed_GX::RecentlyViewed_GX() : head_(nullptr), tail_(nullptr), size_(0) {}

RecentlyViewed_GX::~RecentlyViewed_GX() { clear(); }

RecentlyViewed_GX::HistoryNode_GX* RecentlyViewed_GX::findNode_GX(
    const Contact_GX* c) const {
    for (HistoryNode_GX* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->contact == c) return cur;
    }
    return nullptr;
}

void RecentlyViewed_GX::pushFront_GX(Contact_GX* c) {
    HistoryNode_GX* node = new HistoryNode_GX(c);
    node->next = head_;
    if (head_ != nullptr) head_->prev = node;
    else tail_ = node;
    head_ = node;
    ++size_;
}

void RecentlyViewed_GX::detach_GX(HistoryNode_GX* node) {
    if (node == nullptr) return;
    if (node->prev != nullptr) node->prev->next = node->next;
    else head_ = node->next;
    if (node->next != nullptr) node->next->prev = node->prev;
    else tail_ = node->prev;
    delete node;              // history node only - the contact stays alive
    --size_;
}

void RecentlyViewed_GX::dropOldest_GX() {
    while (size_ > CAPACITY) detach_GX(tail_);
}

void RecentlyViewed_GX::touch(Contact_GX* c) {
    if (c == nullptr) return;

    HistoryNode_GX* existing = findNode_GX(c);
    if (existing != nullptr) {
        // Viewed again: move it (not the contact) to the front.
        if (existing->prev != nullptr) existing->prev->next = existing->next;
        else head_ = existing->next;
        if (existing->next != nullptr) existing->next->prev = existing->prev;
        else tail_ = existing->prev;

        existing->prev = nullptr;
        existing->next = head_;
        if (head_ != nullptr) head_->prev = existing;
        else tail_ = existing;
        head_ = existing;
        return;
    }

    pushFront_GX(c);
    dropOldest_GX();          // keeps the history capped at 5 -> O(1)
}

void RecentlyViewed_GX::forget(Contact_GX* c) {
    if (c == nullptr) return;
    detach_GX(findNode_GX(c));
}

void RecentlyViewed_GX::display(std::ostream& out) const {
    for (const HistoryNode_GX* cur = head_; cur != nullptr; cur = cur->next) {
        printContact_GX(cur->contact, out);
        out << '\n';
    }
}

std::vector<Contact_GX*> RecentlyViewed_GX::snapshot() const {
    std::vector<Contact_GX*> result;
    result.reserve(static_cast<std::vector<Contact_GX*>::size_type>(size_));
    for (const HistoryNode_GX* cur = head_; cur != nullptr; cur = cur->next) {
        result.push_back(cur->contact);
    }
    return result;
}

void RecentlyViewed_GX::clear() {
    HistoryNode_GX* cur = head_;
    while (cur != nullptr) {
        HistoryNode_GX* next = cur->next;
        delete cur;           // history nodes only
        cur = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

// ============================================================================

// ============================================================================
//  SECTION 4 of 8  -  HashTable_GX                                   (Member 2)
// ----------------------------------------------------------------------------
//  Exact lookup by phone number. Wraps std::unordered_map<std::string,
//  Contact_GX*> and stores NON-OWNING pointers: erasing an entry here removes
//  the *index entry* only, never the contact itself (the list owns it).
//
//  Complexity (document in the report):
//      insert / find / erase : O(1) average, O(n) worst case (hash collisions)
//
//  Contract (do not change the signatures silently):
//      bool         insert(Contact_GX* c);              // false if the phone exists
//      Contact_GX*  find(const std::string& phone) const;
//      bool         erase(const std::string& phone);    // true if something was removed
//      int          size() const;  bool empty() const;  void clear();
// ============================================================================

class HashTable_GX {
public:
    HashTable_GX() {}

    // Copying an index would duplicate the bookkeeping, not the contacts, and
    // invites double-erase bugs. Keep exactly one hash table per manager.
    HashTable_GX(const HashTable_GX&) = delete;
    HashTable_GX& operator=(const HashTable_GX&) = delete;

    // Returns false when c is null, has an empty phone, or the phone is
    // already used -> the manager turns that into "duplicate phone" and
    // refuses the add. Duplicate phones are the only unique key in the project.
    bool insert(Contact_GX* c) {
        if (c == nullptr || c->phone.empty()) return false;
        const std::pair<Table_GX::iterator, bool> result =
            table_.insert(std::make_pair(c->phone, c));
        return result.second;  // false when the key already existed
    }

    // Exact match on the phone number (the phone is already the unique key, so
    // no case folding is needed here). nullptr when not found.
    Contact_GX* find(const std::string& phone) const {
        const Table_GX::const_iterator it = table_.find(phone);
        if (it == table_.end()) return nullptr;
        return it->second;
    }

    // Removes the index entry only. True when something was erased.
    bool erase(const std::string& phone) {
        return table_.erase(phone) > 0;
    }

    // Number of indexed contacts (always equals list.size() when in sync).
    int size() const { return static_cast<int>(table_.size()); }
    bool empty() const { return table_.empty(); }

    // Drops every index entry. The contacts stay alive: the list owns them.
    void clear() { table_.clear(); }

private:
    typedef std::unordered_map<std::string, Contact_GX*> Table_GX;
    Table_GX table_;   // phone -> non-owning Contact_GX*
};

// ============================================================================
//  SECTION 5 of 8  -  BST_GX                                         (Member 2)
// ----------------------------------------------------------------------------
//  Binary search tree keyed by the LOWER-CASED name. A node holds a
//  std::vector<Contact_GX*> so several contacts can share one name (they are
//  kept ordered by phone, matching the list's tie-break rule).
//
//  Complexity (document in the report, be honest about the worst case):
//      insert / findByName / remove : O(log n) average,
//                                     O(n) worst case when the data arrives
//                                     sorted and the tree degenerates into a
//                                     chain (a self-balancing tree would fix
//                                     this, but the brief asks for a plain BST)
//
//  Ownership: the tree frees its own nodes only, in a POST-ORDER destructor.
//  It never deletes a Contact_GX - the list does.
//
//  Contract (do not change the signatures silently):
//      void  insert(Contact_GX* c);
//      std::vector<Contact_GX*> findByName(const std::string& name) const;
//      bool  remove(Contact_GX* c);      // all three delete cases
//      int   size() const;               // number of BST nodes, not contacts
//      int   contactCount() const;       // number of contacts stored
//      void  clear();                    // frees BST nodes ONLY
//      ~BST_GX()                         // post-order free
// ============================================================================

class BST_GX {
public:
    BST_GX() : root_(nullptr), nodes_(0), contacts_(0) {}
    ~BST_GX() { clear(); }

    // Copying would give two trees the same nodes -> double delete.
    BST_GX(const BST_GX&) = delete;
    BST_GX& operator=(const BST_GX&) = delete;

    // ------------------------------------------------------------- insert --
    // O(log n) average. Walks down comparing the LOWER-CASED name; when the
    // key already exists the contact is appended to that node's vector
    // (duplicate names are allowed) in phone order. A new node is created only
    // when the key is new, and it is linked in leaf position.
    void insert(Contact_GX* c) {
        if (c == nullptr) return;
        const std::string key = toLower_GX(c->name);
        if (key.empty()) return;

        if (root_ == nullptr) {
            root_ = new Node_GX(key);
            ++nodes_;
        }

        Node_GX* cur = root_;
        while (true) {
            if (key < cur->key) {
                if (cur->left != nullptr) {
                    cur = cur->left;
                    continue;
                }
                cur->left = new Node_GX(key);
                ++nodes_;
                insertIntoVector_GX(cur->left->contacts, c);   // leaf = 1 contact
                ++contacts_;
                return;
            }
            if (cur->key < key) {
                if (cur->right != nullptr) {
                    cur = cur->right;
                    continue;
                }
                cur->right = new Node_GX(key);
                ++nodes_;
                insertIntoVector_GX(cur->right->contacts, c);
                ++contacts_;
                return;
            }
            // Same lower-cased name: keep the contact in this node, ordered
            // by phone so the output is deterministic (A-Z ties -> phone).
            insertIntoVector_GX(cur->contacts, c);
            ++contacts_;
            return;
        }
    }

    // ---------------------------------------------------------- findByName --
    // O(log n) average: case-insensitive exact name match. Returns the
    // contacts stored in that node ordered by phone (empty vector if absent).
    std::vector<Contact_GX*> findByName(const std::string& name) const {
        const std::string key = toLower_GX(name);
        const Node_GX* cur = findNode_GX(key);
        if (cur == nullptr) return std::vector<Contact_GX*>();
        return cur->contacts;   // copy: the caller must not change our vector
    }

    // -------------------------------------------------------------- remove --
    // O(log n) average. Removes ONLY the given contact from its node's vector
    // (identified by pointer, so same-name contacts are never confused).
    // The BST node itself is deleted only when its vector becomes empty, and
    // then all three classic BST cases are handled: leaf, one child,
    // two children (successor is copied into the node, then the successor leaf
    // is deleted - no contact pointers are moved, they are just vectors).
    bool remove(Contact_GX* c) {
        if (c == nullptr || root_ == nullptr) return false;
        const std::string key = toLower_GX(c->name);
        return removeRec_GX(root_, key, c);
    }

    int size() const { return nodes_; }            // number of BST nodes
    int contactCount() const { return contacts_; } // number of contacts
    bool empty() const { return root_ == nullptr; }

    // Frees every BST node (post-order). Contacts are NOT touched.
    void clear() {
        destroyRec_GX(root_);
        root_ = nullptr;
        nodes_ = 0;
        contacts_ = 0;
    }

    // In-order dump of the whole tree (used by tests: must come out A-Z).
    void collectAll(std::vector<Contact_GX*>& out,
                    bool byName = false) const {
        collectRec_GX(root_, out, byName);
    }

private:
    // One BST node: a lower-cased name key + the contacts sharing that name.
    struct Node_GX {
        std::string key;
        std::vector<Contact_GX*> contacts;   // non-owning
        Node_GX* left;
        Node_GX* right;

        explicit Node_GX(const std::string& k)
            : key(k), contacts(), left(nullptr), right(nullptr) {}
    };

    Node_GX* root_;
    int nodes_;      // BST nodes
    int contacts_;   // contact pointers stored

    // Keeps a node's vector ordered by phone (the list's tie-break rule), so
    // "two contacts with the same name" always print in a stable order.
    static void insertIntoVector_GX(std::vector<Contact_GX*>& vec, Contact_GX* c) {
        std::vector<Contact_GX*>::iterator pos = vec.begin();
        while (pos != vec.end() && (*pos)->phone < c->phone) ++pos;
        vec.insert(pos, c);
    }

    const Node_GX* findNode_GX(const std::string& key) const {
        const Node_GX* cur = root_;
        while (cur != nullptr) {
            if (key < cur->key) cur = cur->left;
            else if (cur->key < key) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    // Classic BST removal with the three cases. Returns true when the contact
    // was found (and removed from its vector).
    bool removeRec_GX(Node_GX*& link, const std::string& key, Contact_GX* c) {
        if (link == nullptr) return false;          // name not indexed at all

        if (key < link->key) return removeRec_GX(link->left, key, c);
        if (link->key < key) return removeRec_GX(link->right, key, c);

        // Found the node holding this name: drop the contact from its vector.
        std::vector<Contact_GX*>& vec = link->contacts;
        std::vector<Contact_GX*>::iterator it = vec.begin();
        while (it != vec.end() && *it != c) ++it;
        if (it == vec.end()) return false;          // wrong pointer: not stored
        vec.erase(it);
        --contacts_;

        if (!vec.empty()) return true;              // node still has contacts

        // The vector is empty -> this BST node must go.
        Node_GX* victim = link;
        if (victim->left == nullptr) {
            link = victim->right;                   // leaf (right may be null)
        } else if (victim->right == nullptr) {
            link = victim->left;                    // only a left child
        } else {
            // Two children: take the smallest node of the right subtree as the
            // successor, move its key + contacts into this node, then delete
            // that successor node (which has no left child -> easy case).
            Node_GX* successor = victim->right;
            while (successor->left != nullptr) successor = successor->left;
            victim->key = successor->key;
            victim->contacts.swap(successor->contacts);  // our vector is empty
            removeMin_GX(victim->right);
            --nodes_;               // removeMin_GX deleted the successor node
            delete victim;
            return true;
        }
        delete victim;              // first two cases
        --nodes_;
        return true;
    }

    // Deletes the minimum node of a subtree (successor helper). Assumes the
    // subtree is not empty. Frees that BST node only.
    void removeMin_GX(Node_GX*& link) {
        if (link == nullptr) return;
        if (link->left != nullptr) {
            removeMin_GX(link->left);
            return;
        }
        Node_GX* victim = link;
        link = victim->right;       // successor has no left child by definition
        delete victim;
    }

    // Post-order free: children first, then the node. Never frees contacts.
    static void destroyRec_GX(Node_GX* node) {
        if (node == nullptr) return;
        destroyRec_GX(node->left);
        destroyRec_GX(node->right);
        delete node;
    }

    static void collectRec_GX(const Node_GX* node, std::vector<Contact_GX*>& out,
                              bool byName) {
        if (node == nullptr) return;
        collectRec_GX(node->left, out, byName);
        for (std::vector<Contact_GX*>::size_type i = 0; i < node->contacts.size(); ++i) {
            out.push_back(node->contacts[i]);
        }
        collectRec_GX(node->right, out, byName);
        (void)byName;   // in-order on lower-cased keys is already A-Z
    }
};

// ============================================================================
//  SECTION 6 of 8  -  Trie_GX  (bonus)                               (Member 4)
// ----------------------------------------------------------------------------
//  Name-prefix autocomplete over the LOWER-CASED name, storing NON-OWNING
//  Contact_GX* pointers (a contact sits on the terminal node of its full name).
//
//  Complexity (document in the report):
//      insert / remove : O(L)             L = length of the name
//      startsWith      : O(L + total length of the returned results)
//      space           : O(total characters of all names)
//
//  Contract (do not change the signatures silently):
//      void insert(Contact_GX* c);
//      void remove(Contact_GX* c);      // must prune nodes that become empty
//      std::vector<Contact_GX*> startsWith(const std::string& prefix) const;
//      int  size() const;               // number of stored contacts
//      void clear();                    // frees trie nodes only
// ============================================================================

class Trie_GX {
public:
    Trie_GX() : root_(new Node_GX()), size_(0) {}
    ~Trie_GX() { clear(); delete root_; root_ = nullptr; }

    Trie_GX(const Trie_GX&) = delete;
    Trie_GX& operator=(const Trie_GX&) = delete;

    void insert(Contact_GX* c) {
        if (c == nullptr) return;
        const std::string key = toLower_GX(c->name);
        if (key.empty()) return;

        if (root_ == nullptr) root_ = new Node_GX();

        Node_GX* cur = root_;
        for (std::string::size_type i = 0; i < key.size(); ++i) {
            const char ch = key[i];
            std::unordered_map<char, Node_GX*>::iterator it = cur->children.find(ch);
            if (it == cur->children.end()) {
                Node_GX* nextNode = new Node_GX();
                cur->children.insert(std::make_pair(ch, nextNode));
                cur = nextNode;
            }
            else {
                cur = it->second;
            }
        }

        for (std::vector<Contact_GX*>::const_iterator it = cur->contacts.begin();
            it != cur->contacts.end(); ++it) {
            if (*it == c) return;
        }
        cur->contacts.push_back(c);
        ++size_;
    }

    void remove(Contact_GX* c) {
        if (c == nullptr || root_ == nullptr) return;
        const std::string key = toLower_GX(c->name);
        if (key.empty()) return;

        bool removed = false;
        removeRec_GX(root_, key, 0, c, removed);
        if (removed && size_ > 0) --size_;
    }

    std::vector<Contact_GX*> startsWith(const std::string& prefix) const {
        std::vector<Contact_GX*> results;
        if (root_ == nullptr || prefix.empty()) return results;

        const std::string key = toLower_GX(prefix);
        const Node_GX* cur = root_;
        for (std::string::size_type i = 0; i < key.size(); ++i) {
            std::unordered_map<char, Node_GX*>::const_iterator it =
                cur->children.find(key[i]);
            if (it == cur->children.end()) return results;
            cur = it->second;
        }

        collectRec_GX(cur, results);

        for (std::vector<Contact_GX*>::size_type i = 1; i < results.size(); ++i) {
            Contact_GX* keyItem = results[i];
            std::vector<Contact_GX*>::size_type j = i;
            while (j > 0 && contactLess_GX(keyItem, results[j - 1])) {
                results[j] = results[j - 1];
                --j;
            }
            results[j] = keyItem;
        }
        return results;
    }

    int size() const { return size_; }

    void clear() {
        if (root_ == nullptr) {
            size_ = 0;
            return;
        }
        for (std::unordered_map<char, Node_GX*>::iterator it = root_->children.begin();
            it != root_->children.end(); ++it) {
            destroySubtree_GX(it->second);
        }
        root_->children.clear();
        root_->contacts.clear();
        size_ = 0;
    }

private:
    struct Node_GX {
        std::unordered_map<char, Node_GX*> children;
        std::vector<Contact_GX*> contacts;
    };

    Node_GX* root_;
    int size_;

    static bool isNodeEmpty_GX(const Node_GX* node) {
        return node != nullptr && node->contacts.empty() && node->children.empty();
    }

    bool removeRec_GX(Node_GX* node, const std::string& key,
        std::string::size_type depth, Contact_GX* target,
        bool& removed) {
        if (node == nullptr) return false;

        if (depth == key.size()) {
            for (std::vector<Contact_GX*>::iterator it = node->contacts.begin();
                it != node->contacts.end(); ++it) {
                if (*it == target) {
                    node->contacts.erase(it);
                    removed = true;
                    break;
                }
            }
            return false;
        }

        const char ch = key[depth];
        std::unordered_map<char, Node_GX*>::iterator it = node->children.find(ch);
        if (it == node->children.end()) return false;

        Node_GX* child = it->second;
        removeRec_GX(child, key, depth + 1, target, removed);

        if (isNodeEmpty_GX(child)) {
            delete child;
            node->children.erase(it);
            return true;
        }
        return false;
    }

    static void collectRec_GX(const Node_GX* node, std::vector<Contact_GX*>& out) {
        if (node == nullptr) return;
        for (std::vector<Contact_GX*>::const_iterator it = node->contacts.begin();
            it != node->contacts.end(); ++it) {
            bool alreadyPresent = false;
            for (std::vector<Contact_GX*>::const_iterator o = out.begin();
                o != out.end(); ++o) {
                if (*o == *it) {
                    alreadyPresent = true;
                    break;
                }
            }
            if (!alreadyPresent) out.push_back(*it);
        }
        for (std::unordered_map<char, Node_GX*>::const_iterator it =
            node->children.begin();
            it != node->children.end(); ++it) {
            collectRec_GX(it->second, out);
        }
    }

    static void destroySubtree_GX(Node_GX* node) {
        if (node == nullptr) return;
        for (std::unordered_map<char, Node_GX*>::iterator it = node->children.begin();
            it != node->children.end(); ++it) {
            destroySubtree_GX(it->second);
        }
        delete node;
    }
};

// ============================================================================
//  SECTION 7 of 8  -  ContactManager_GX                             (Member 3)
// ----------------------------------------------------------------------------
//  Owns the four structures, keeps them in sync, handles file I/O and undo.
//
//  Complexity (document in the report):
//      addContact        : O(n)            (dominated by the sorted list insert)
//      deleteContact     : O(log n + L)    average (BST + trie), list/hash O(1)
//      updateContact     : O(n)            (the node is re-inserted into the sorted
//                                           list, O(n); BST + trie parts are
//                                           O(log n + L), hash is O(1))
//      searchByPhone     : O(1)            average
//      searchByName      : O(log n + k)    average, k = contacts with that name
//      saveToFile        : O(n)
//      loadFromFile      : O(n) lines, each an add -> O(n^2) worst case
//      undo push/pop     : O(1)            (the undone add/delete then costs its
//                                           normal complexity)
//
//  Contract (do not change the signatures silently):
//      bool addContact(name, phone, email, bool silent = false);
//      Contact_GX* searchByPhone(phone);
//      std::vector<Contact_GX*> searchByName(name);
//      std::vector<Contact_GX*> searchByPrefix(prefix);
//      bool updateContact(oldPhone, newName, newPhone, newEmail);
//      bool deleteContact(phone);
//      void displayAll();
//      void displayRecentlyViewed();
//      bool saveToFile(file);   bool loadFromFile(file);   bool undo();
//      int size() const;  bool empty() const;  void clear();
// ============================================================================

class ContactManager_GX {
public:
    ContactManager_GX() : suppressUndo_(false) {}
    // clear() drops indexes first and lets the list free every contact.
    // Member destructors then run on already-empty structures.
    ~ContactManager_GX() { clear(); }

    ContactManager_GX(const ContactManager_GX&) = delete;
    ContactManager_GX& operator=(const ContactManager_GX&) = delete;

    // ---------------------------------------------------------------- CRUD --
    // Validate (non-empty name and phone, no '|'), reject a duplicate phone,
    // allocate the node ONCE, then insert it into the list, hash, BST and Trie.
    // Prints "[Success] Contact '<name>' added." unless silent == true.
    // silent is also how load/undo rebuild a contact without pushing a new
    // undo record and without spamming the console.
    bool addContact(const std::string& name, const std::string& phone,
                    const std::string& email, bool silent = false);

    // Exact phone lookup. A hit is recorded in Recently Viewed.
    Contact_GX* searchByPhone(const std::string& phone);

    // Same lookup without touching Recently Viewed. Delete / Update and the
    // menu (when it only needs the name before a destructive action) use this
    // so a delete does not count as a "view".
    Contact_GX* findByPhone(const std::string& phone) const;

    // Exact name search (case-insensitive). Every hit is touched.
    std::vector<Contact_GX*> searchByName(const std::string& name);

    // Prefix search. Forwards to the Trie (Member 4) and touches every hit.
    // While the Trie is still a stub this returns an empty vector.
    std::vector<Contact_GX*> searchByPrefix(const std::string& prefix);

    // hash -> BST -> Trie -> Recently Viewed forget -> list remove (frees).
    bool deleteContact(const std::string& phone);

    // Unlink from the indexes, unlink from the list (node stays alive), edit
    // the fields, roll back if the new phone is already taken, then re-insert
    // so the A-Z order and every index match the new fields.
    bool updateContact(const std::string& oldPhone, const std::string& newName,
                       const std::string& newPhone, const std::string& newEmail);

    // ------------------------------------------------------------ display --
    // Member 1's part is already done; the menu (Member 4) prints the headers.
    void displayAll(std::ostream& out = std::cout) const { list_.displayAll(out); }
    void displayRecentlyViewed(std::ostream& out = std::cout) const {
        recent_.display(out);
    }
    bool recentlyViewedEmpty() const { return recent_.empty(); }
    int recentlyViewedSize() const { return recent_.size(); }

    int size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }

    // Deletes every contact through the list (the owner) and empties the
    // indexes, the history and the undo stack. Safe to call twice.
    void clear();

    // ------------------------------------------------------------- file I/O --
    // Format: one contact per line, name|phone|email. Written in list order,
    // which is already A-Z.
    bool saveToFile(const std::string& fileName) const;

    // A missing file returns false and does not throw (first run).
    // An opened file replaces the current contacts: clear(), then each valid
    // line is rebuilt through addContact(..., silent = true). Malformed lines
    // and duplicate phones are skipped.
    bool loadFromFile(const std::string& fileName);

    // ---------------------------------------------------------------- undo --
    // std::stack of ADD / DELETE. Each record stores a COPY of the fields,
    // never a Contact_GX*, because a deleted node no longer exists.
    // Undo ADD    -> delete that phone.
    // Undo DELETE -> add the saved copy back.
    // The undone operation is not pushed again. Update is not an undoable
    // action (the brief only asks for ADD and DELETE).
    bool undo();
    bool undoEmpty() const { return undo_.empty(); }
    std::size_t undoDepth() const { return undo_.size(); }

private:
    // One undo record. Strings only: the contact it describes may already
    // have been freed by the time the user presses Undo.
    struct UndoAction_GX {
        enum Kind { Add, Delete };
        Kind kind;
        std::string name;
        std::string phone;
        std::string email;
    };

    // Non-empty name and phone, and '|' in any field is rejected so a saved
    // line can always be split back into exactly three fields.
    static bool fieldsOk_GX(const std::string& name, const std::string& phone,
                            const std::string& email);

    // Copy without leading/trailing blanks (space, tab, CR, LF). Every public
    // entry point trims its text first, so "  0100 " and "0100" are the same
    // phone and a name made only of spaces counts as empty.
    static std::string trim_GX(const std::string& s);

    // updateContact rollback: put the old fields back and re-link the node.
    // If even that fails the node would be owned by nobody, so it is freed here
    // (after the history forgets it) instead of leaking.
    void rollback_GX(Contact_GX* c, const std::string& name,
                     const std::string& phone, const std::string& email);

    // Push a copy of the fields. No-op while an undo is being applied.
    void remember_GX(UndoAction_GX::Kind kind, const std::string& name,
                     const std::string& phone, const std::string& email);

    // Re-insert a node that updateContact already unlinked. Never deletes it:
    // on failure the node is left unlinked so the caller can roll the fields
    // back and try again. The list takes ownership only after insertSorted.
    bool relink_GX(Contact_GX* c);

    bool suppressUndo_;                 // true only inside undo()
    std::stack<UndoAction_GX> undo_;
    DoublyLinkedList_GX list_;          // SOLE OWNER of every Contact_GX
    RecentlyViewed_GX recent_;          // non-owning, last 5
    HashTable_GX hash_;                 // non-owning, phone -> contact
    BST_GX bst_;                        // non-owning, lower-cased name -> contacts
    Trie_GX trie_;                      // non-owning, name prefix -> contacts
};

// --------------------------------------------------------------- validation --
bool ContactManager_GX::fieldsOk_GX(const std::string& name,
                                    const std::string& phone,
                                    const std::string& email) {
    if (name.empty() || phone.empty()) return false;
    if (name.find('|') != std::string::npos) return false;
    if (phone.find('|') != std::string::npos) return false;
    if (email.find('|') != std::string::npos) return false;
    return true;
}

std::string ContactManager_GX::trim_GX(const std::string& s) {
    const char* blanks = " \t\r\n";
    const std::string::size_type first = s.find_first_not_of(blanks);
    if (first == std::string::npos) return std::string();
    const std::string::size_type last = s.find_last_not_of(blanks);
    return s.substr(first, last - first + 1);
}

void ContactManager_GX::rollback_GX(Contact_GX* c, const std::string& name,
                                    const std::string& phone,
                                    const std::string& email) {
    c->name = name;
    c->phone = phone;
    c->email = email;
    if (!relink_GX(c)) {
        recent_.forget(c);
        delete c;  // unlinked everywhere: no owner left, so free it here
    }
}

void ContactManager_GX::remember_GX(UndoAction_GX::Kind kind,
                                    const std::string& name,
                                    const std::string& phone,
                                    const std::string& email) {
    if (suppressUndo_) return;
    UndoAction_GX action;
    action.kind = kind;
    action.name = name;
    action.phone = phone;
    action.email = email;
    undo_.push(action);
}

bool ContactManager_GX::relink_GX(Contact_GX* c) {
    if (c == nullptr) return false;
    if (list_.insertSorted(c) == nullptr) return false;
    if (!hash_.insert(c)) {
        list_.unlink(c);  // list took it, but the phone is not free; keep the node
        return false;
    }
    bst_.insert(c);
    trie_.insert(c);
    return true;
}

// ------------------------------------------------------------------ add --
bool ContactManager_GX::addContact(const std::string& rawName,
                                   const std::string& rawPhone,
                                   const std::string& rawEmail,
                                   bool silent) {
    const std::string name = trim_GX(rawName);
    const std::string phone = trim_GX(rawPhone);
    const std::string email = trim_GX(rawEmail);
    if (!fieldsOk_GX(name, phone, email)) return false;

    // Reject the duplicate BEFORE allocating, so a failed add never leaves
    // a node in only some of the structures.
    if (hash_.find(phone) != nullptr) return false;

    // The manager allocates. The list becomes the owner inside insertSorted.
    // delete is used here only when the list refuses the node (it is not
    // linked, so the list must not be the one to free it).
    Contact_GX* c = new Contact_GX(name, phone, email);
    if (list_.insertSorted(c) == nullptr) {
        delete c;
        return false;
    }
    if (!hash_.insert(c)) {
        list_.remove(c);  // frees the node the list now owns
        return false;
    }
    bst_.insert(c);
    trie_.insert(c);

    if (!silent) {
        std::cout << "[Success] Contact '" << name << "' added.\n";
        remember_GX(UndoAction_GX::Add, name, phone, email);
    }
    return true;
}

Contact_GX* ContactManager_GX::findByPhone(const std::string& phone) const {
    return hash_.find(trim_GX(phone));
}

Contact_GX* ContactManager_GX::searchByPhone(const std::string& phone) {
    Contact_GX* c = hash_.find(trim_GX(phone));
    if (c != nullptr) recent_.touch(c);  // a successful lookup counts as a view
    return c;
}

std::vector<Contact_GX*> ContactManager_GX::searchByName(const std::string& name) {
    std::vector<Contact_GX*> hits = bst_.findByName(trim_GX(name));
    for (std::vector<Contact_GX*>::size_type i = 0; i < hits.size(); ++i) {
        recent_.touch(hits[i]);
    }
    return hits;
}

std::vector<Contact_GX*> ContactManager_GX::searchByPrefix(
    const std::string& prefix) {
    // The prefix is trimmed too (a trailing blank would hide every match).
    std::vector<Contact_GX*> hits = trie_.startsWith(trim_GX(prefix));
    for (std::vector<Contact_GX*>::size_type i = 0; i < hits.size(); ++i) {
        recent_.touch(hits[i]);
    }
    return hits;
}

// ------------------------------------------------------------------ delete --
bool ContactManager_GX::deleteContact(const std::string& rawPhone) {
    const std::string phone = trim_GX(rawPhone);
    Contact_GX* c = hash_.find(phone);
    if (c == nullptr) return false;

    // Copy the fields FIRST. list_.remove deletes the node, and the undo
    // stack must not keep a pointer to freed memory.
    const std::string name = c->name;
    const std::string email = c->email;

    hash_.erase(phone);     // index only
    bst_.remove(c);         // BST node only, and only if its vector empties
    trie_.remove(c);        // prune happens inside the Trie
    recent_.forget(c);      // drop the dangling pointer BEFORE the node dies
    list_.remove(c);        // the only delete of this contact

    remember_GX(UndoAction_GX::Delete, name, phone, email);
    return true;
}

// ------------------------------------------------------------------ update --
bool ContactManager_GX::updateContact(const std::string& rawOldPhone,
                                      const std::string& rawNewName,
                                      const std::string& rawNewPhone,
                                      const std::string& rawNewEmail) {
    const std::string oldPhone = trim_GX(rawOldPhone);
    const std::string newName = trim_GX(rawNewName);
    const std::string newPhone = trim_GX(rawNewPhone);
    const std::string newEmail = trim_GX(rawNewEmail);
    if (!fieldsOk_GX(newName, newPhone, newEmail)) return false;

    Contact_GX* c = hash_.find(oldPhone);
    if (c == nullptr) return false;

    // Reject a taken phone BEFORE touching anything (the contact's own phone
    // is fine: that is a name/email-only edit). Nothing needs rolling back.
    if (newPhone != oldPhone && hash_.find(newPhone) != nullptr) return false;

    // Keep the old fields so a failed re-link can put them back exactly.
    const std::string oldName = c->name;
    const std::string oldEmail = c->email;

    // Remove from the indexes BEFORE editing. BST and Trie key off the name,
    // so they must see the old name while the node is still unchanged.
    hash_.erase(c->phone);
    bst_.remove(c);
    trie_.remove(c);
    list_.unlink(c);        // node stays allocated; prev/next cleared

    c->name = newName;
    c->phone = newPhone;
    c->email = newEmail;

    // Re-insert in the list (re-sorted), hash, BST and Trie.
    if (!relink_GX(c)) {
        rollback_GX(c, oldName, oldPhone, oldEmail);
        return false;
    }
    return true;
}

// ------------------------------------------------------------------- clear --
void ContactManager_GX::clear() {
    while (!undo_.empty()) undo_.pop();  // records are strings, nothing to free
    recent_.clear();   // history first: drop pointers before the nodes die
    hash_.clear();
    bst_.clear();
    trie_.clear();
    list_.clear();     // frees every Contact_GX
}

// -------------------------------------------------------------------- save --
bool ContactManager_GX::saveToFile(const std::string& fileName) const {
    std::ofstream out(fileName.c_str());
    if (!out) return false;

    // The list is already A-Z, so the file comes out sorted with no extra work.
    for (const Contact_GX* c = list_.head(); c != nullptr; c = c->next) {
        out << c->name << '|' << c->phone << '|' << c->email << '\n';
    }
    return static_cast<bool>(out);
}

// -------------------------------------------------------------------- load --
bool ContactManager_GX::loadFromFile(const std::string& fileName) {
    std::ifstream in(fileName.c_str());
    if (!in) return false;  // missing file on first run: keep memory, do not crash

    clear();  // file opened successfully -> it becomes the new source of truth

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.empty()) continue;

        // A valid line has exactly two '|' separators: name|phone|email.
        const std::string::size_type bar1 = line.find('|');
        if (bar1 == std::string::npos) continue;
        const std::string::size_type bar2 = line.find('|', bar1 + 1);
        if (bar2 == std::string::npos) continue;
        if (line.find('|', bar2 + 1) != std::string::npos) continue;

        const std::string name = line.substr(0, bar1);
        const std::string phone = line.substr(bar1 + 1, bar2 - bar1 - 1);
        const std::string email = line.substr(bar2 + 1);

        // silent: no [Success] line, and no undo record per loaded contact.
        // Invalid or duplicate rows come back false and are skipped.
        addContact(name, phone, email, true);
    }
    return true;
}

// -------------------------------------------------------------------- undo --
bool ContactManager_GX::undo() {
    while (!undo_.empty()) {
        const UndoAction_GX action = undo_.top();
        undo_.pop();

        suppressUndo_ = true;
        bool ok = false;
        if (action.kind == UndoAction_GX::Add) {
            // Delete only if the contact on that phone is still the one this
            // record describes (an Update may have reused the phone).
            const Contact_GX* c = findByPhone(action.phone);
            ok = c != nullptr && c->name == action.name &&
                 c->email == action.email && deleteContact(action.phone);
        } else {
            ok = addContact(action.name, action.phone, action.email, true);
        }
        suppressUndo_ = false;

        if (ok) return true;
    }
    return false;
}

// ============================================================================
//  SECTION 8 of 8  -  main() and the menu                          (Member 4)
// ----------------------------------------------------------------------------
//  Follow the example scenario exactly: prompts, and the messages
//  [Success] / [Error] / [Not Found] / [Deleted] / [Empty],
//  plus headers like  --- Match for 'X' ---  and  === All Contacts (A-Z) ===.
//
//  Menu options owned by whom:
//      1 Add ............... Member 3 (manager)  + Member 4 (input + messages)
//      2 Search by phone ... Member 3 (hash)     + Member 4 (messages)
//      3 Search by name .... Member 3 (BST)      + Member 4 (messages)
//      4 Search by prefix .. Member 4 (trie + menu)
//      5 Update ............ Member 3 (manager)  + Member 4 (prompts)
//      6 Delete ............ Member 3 (manager)
//      7 Undo .............. Member 3 (bonus)
//      8 Recently viewed ... Member 1 (bonus)    + Member 4 (menu text)
//      9 Display all ....... Member 1 (list)
//      0 Save and exit ..... Member 3 (file I/O)
//
//  Input rules (Member 4):
//      * numbers read with cin >> n followed by cin.clear() + ignore(...) so
//        letters typed where a number is expected cannot loop forever;
//      * names / emails read with std::getline (names contain spaces);
//      * empty strings and values containing '|' are rejected.
// ============================================================================

static const char* const GX_MENU_ITEMS[] = {
    "Add Contact",
    "Search by Phone",
    "Search by Name",
    "Search by Prefix",
    "Update Contact",
    "Delete Contact",
    "Undo",
    "Recently Viewed",
    "Display All Contacts",
};
static const int GX_MENU_COUNT =
static_cast<int>(sizeof(GX_MENU_ITEMS) / sizeof(GX_MENU_ITEMS[0]));

static void printMenu_GX() {
    std::cout << "\n=== Contact Manager ===\n";
    for (int i = 0; i < GX_MENU_COUNT; ++i) {
        std::cout << "  " << (i + 1) << ". " << GX_MENU_ITEMS[i] << '\n';
    }
    std::cout << "  0. Save and Exit\n";
    std::cout << "Enter choice: ";
}

// Repeatedly asks until a whole number is read, so bad input cannot loop.
static int readInt_GX() {
    int value = 0;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "[Error] Please enter a number: ";
    }
    std::cin.ignore(10000, '\n');
    return value;
}

static std::string readLine_GX(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        if (std::cin.eof()) {
            std::cin.clear();
        }
        return std::string();
    }
    return line;
}

static bool hasPipe_GX(const std::string& s) {
    return s.find('|') != std::string::npos;
}

static void printContactMatches_GX(const std::string& label,
    const std::vector<Contact_GX*>& hits) {
    if (hits.empty()) {
        std::cout << "[Not Found] No match for '" << label << "'\n";
        return;
    }
    std::cout << "--- Match for '" << label << "' ---\n";
    for (std::vector<Contact_GX*>::size_type i = 0; i < hits.size(); ++i) {
        std::cout << "Found -> Name: ";
        printContact_GX(hits[i], std::cout);
        std::cout << '\n';
    }
}

#ifndef GX_NO_APP_MAIN
int main() {
    const std::string kDataFile = "contacts.txt";
    ContactManager_GX manager;

    // Load at startup (a missing file on the first run must not crash).
    manager.loadFromFile(kDataFile);

    std::cout << "=== All Contacts (A-Z) ===\n";
    if (manager.empty()) {
        std::cout << "[Empty] No contacts yet.\n";
    }
    else {
        manager.displayAll();
    }

    bool running = true;
    while (running) {
        printMenu_GX();
        const int choice = readInt_GX();

        switch (choice) {
        case 1: {
            const std::string name = readLine_GX("Enter Name: ");
            const std::string phone = readLine_GX("Enter Phone: ");
            const std::string email = readLine_GX("Enter Email: ");

            if (name.empty() || phone.empty()) {
                std::cout << "[Error] Name and phone cannot be empty.\n";
            }
            else if (hasPipe_GX(name) || hasPipe_GX(phone) ||
                hasPipe_GX(email)) {
                std::cout << "[Error] Character '|' is not allowed.\n";
            }
            else if (!manager.addContact(name, phone, email, false)) {
                std::cout << "[Error] Could not add contact (duplicate phone or invalid input).\n";
            }
            break;
        }
        case 2: {
            const std::string phone = readLine_GX("Enter Phone: ");
            if (phone.empty() || hasPipe_GX(phone)) {
                std::cout << "[Error] Invalid phone number.\n";
                break;
            }
            Contact_GX* found = manager.searchByPhone(phone);
            if (found == nullptr) {
                std::cout << "[Not Found] No contact with phone: " << phone
                    << '\n';
            }
            else {
                std::cout << "Found -> Name: ";
                printContact_GX(found, std::cout);
                std::cout << '\n';
            }
            break;
        }
        case 3: {
            const std::string name = readLine_GX("Enter Name: ");
            if (name.empty() || hasPipe_GX(name)) {
                std::cout << "[Error] Invalid name.\n";
                break;
            }
            printContactMatches_GX(name, manager.searchByName(name));
            break;
        }
        case 4: {
            const std::string prefix = readLine_GX("Enter Name Prefix: ");
            if (prefix.empty() || hasPipe_GX(prefix)) {
                std::cout << "[Error] Invalid prefix.\n";
                break;
            }
            printContactMatches_GX(prefix, manager.searchByPrefix(prefix));
            break;
        }
        case 5: {
            const std::string oldPhone =
                readLine_GX("Enter Current Phone to Update: ");
            if (oldPhone.empty() || hasPipe_GX(oldPhone)) {
                std::cout << "[Error] Invalid phone number.\n";
                break;
            }
            const Contact_GX* existing = manager.findByPhone(oldPhone);
            if (existing == nullptr) {
                std::cout << "[Not Found] No contact with phone: "
                    << oldPhone << '\n';
                break;
            }
            const std::string newName = readLine_GX("Enter New Name: ");
            const std::string newPhone = readLine_GX("Enter New Phone: ");
            const std::string newEmail = readLine_GX("Enter New Email: ");

            if (newName.empty() || newPhone.empty()) {
                std::cout << "[Error] Name and phone cannot be empty.\n";
            }
            else if (hasPipe_GX(newName) || hasPipe_GX(newPhone) ||
                hasPipe_GX(newEmail)) {
                std::cout << "[Error] Character '|' is not allowed.\n";
            }
            else if (!manager.updateContact(oldPhone, newName, newPhone,
                newEmail)) {
                std::cout << "[Error] Could not update contact (phone may already exist).\n";
            }
            else {
                std::cout << "[Success] Contact updated.\n";
            }
            break;
        }
        case 6: {
            const std::string phone =
                readLine_GX("Enter Phone to Delete: ");
            if (phone.empty() || hasPipe_GX(phone)) {
                std::cout << "[Error] Invalid phone number.\n";
                break;
            }
            const Contact_GX* target = manager.findByPhone(phone);
            if (target == nullptr) {
                std::cout << "[Error] Contact not found.\n";
                break;
            }
            const std::string deletedName = target->name;
            if (manager.deleteContact(phone)) {
                std::cout << "[Deleted] Removed contact '" << deletedName
                    << "'.\n";
            }
            else {
                std::cout << "[Error] Contact not found.\n";
            }
            break;
        }
        case 7: {
            if (manager.undo()) {
                std::cout << "[Success] Last action undone.\n";
            }
            else {
                std::cout << "[Error] Nothing to undo.\n";
            }
            break;
        }
        case 8: {
            std::cout << "\n=== Recently Viewed (last 5) ===\n";
            if (manager.recentlyViewedEmpty()) {
                std::cout << "[Empty] Nothing viewed yet.\n";
            }
            else {
                manager.displayRecentlyViewed();
            }
            break;
        }
        case 9: {
            std::cout << "=== All Contacts (A-Z) ===\n";
            if (manager.empty()) {
                std::cout << "[Empty] No contacts yet.\n";
            }
            else {
                manager.displayAll();
            }
            break;
        }
        case 0: {
            running = false;
            break;
        }
        default: {
            std::cout << "[Error] Invalid choice.\n";
            break;
        }
        }
    }

    if (!manager.saveToFile(kDataFile)) {
        std::cout << "[Error] Failed to save contacts to '" << kDataFile
            << "'.\n";
    }
    return 0;
}
#endif  // GX_NO_APP_MAIN
