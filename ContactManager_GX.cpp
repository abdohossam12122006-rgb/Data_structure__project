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
//    4. HashTable_GX ........................ Member 2   << STUB >>
//    5. BST_GX .............................. Member 2   << STUB >>
//    6. Trie_GX (bonus) ..................... Member 4   << STUB >>
//    7. ContactManager_GX ................... Member 3   << STUB >>
//    8. main() + menu ....................... Member 4   << PLACEHOLDER >>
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
//  Contact_GX*> and stores NON-OWNING pointers.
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

#define GX_STUB_M2_HASH 1  // TODO(Member 2): delete this line when the hash table is real

class HashTable_GX {
public:
    bool insert(Contact_GX* c) {
        (void)c;
        return false;  // TODO(Member 2)
    }

    Contact_GX* find(const std::string& phone) const {
        (void)phone;
        return nullptr;  // TODO(Member 2)
    }

    bool erase(const std::string& phone) {
        (void)phone;
        return false;  // TODO(Member 2)
    }

    int size() const { return 0; }  // TODO(Member 2)
    bool empty() const { return true; }
    void clear() {}

private:
    // TODO(Member 2): std::unordered_map<std::string, Contact_GX*> table_;
    //                 (must never be the owner of a contact)
};

// ============================================================================
//  SECTION 5 of 8  -  BST_GX                                         (Member 2)
// ----------------------------------------------------------------------------
//  Keyed by the LOWER-CASED name. One BST node holds a std::vector<Contact_GX*>
//  so several contacts can share the same name (different phones).
//
//  Complexity (document in the report):
//      insert / findByName / remove : O(log n) average,
//                                     O(n) worst case (sorted input -> a chain)
//
//  Contract (do not change the signatures silently):
//      void  insert(Contact_GX* c);
//      std::vector<Contact_GX*> findByName(const std::string& name) const;
//      bool  remove(Contact_GX* c);      // all three delete cases must work
//      int   size() const;               // number of BST nodes, not contacts
//      void  clear();                    // frees BST nodes ONLY
//      ~BST_GX()                         // post-order free, never touches contacts
// ============================================================================

#define GX_STUB_M2_BST 1  // TODO(Member 2): delete this line when the BST is real

class BST_GX {
public:
    BST_GX() {}
    ~BST_GX() {}

    // Copying would give two trees the same nodes -> double delete.
    BST_GX(const BST_GX&) = delete;
    BST_GX& operator=(const BST_GX&) = delete;

    void insert(Contact_GX* c) { (void)c; /* TODO(Member 2) */ }

    std::vector<Contact_GX*> findByName(const std::string& name) const {
        (void)name;
        return {};  // TODO(Member 2): contacts ordered by phone
    }

    bool remove(Contact_GX* c) {
        (void)c;
        return false;  // TODO(Member 2)
    }

    int size() const { return 0; }  // number of BST nodes  // TODO(Member 2)
    void clear() {}

private:
    // struct Node_GX {
    //     std::string key;                      // lower-cased name
    //     std::vector<Contact_GX*> contacts;    // non-owning
    //     Node_GX *left, *right;
    // };
    // Node_GX* root_ = nullptr;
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

#define GX_STUB_M4_TRIE 1  // TODO(Member 4): delete this line when the trie is real

class Trie_GX {
public:
    Trie_GX() {}
    ~Trie_GX() {}

    Trie_GX(const Trie_GX&) = delete;
    Trie_GX& operator=(const Trie_GX&) = delete;

    void insert(Contact_GX* c) { (void)c; /* TODO(Member 4) */ }

    void remove(Contact_GX* c) { (void)c; /* TODO(Member 4): prune empty nodes */ }

    std::vector<Contact_GX*> startsWith(const std::string& prefix) const {
        (void)prefix;
        return {};  // TODO(Member 4)
    }

    int size() const { return 0; }  // TODO(Member 4)
    void clear() {}

private:
    // struct Node_GX {
    //     std::unordered_map<char, Node_GX*> children;
    //     std::vector<Contact_GX*> contacts;   // non-owning, filled at end of name
    // };
    // Node_GX* root_ = nullptr;
    // int size_ = 0;
};

// ============================================================================
//  SECTION 7 of 8  -  ContactManager_GX                             (Member 3)
// ----------------------------------------------------------------------------
//  Owns the four structures, keeps them in sync, handles file I/O and undo.
//
//  Complexity (document in the report):
//      addContact        : O(n)            (dominated by the sorted list insert)
//      deleteContact     : O(log n + L)    average (BST + trie), list/hash O(1)
//      updateContact     : O(log n + L)    average
//      saveToFile        : O(n)
//      loadFromFile      : O(n * cost of add)
//      undo push/pop     : O(1)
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

#define GX_STUB_M3_MANAGER 1  // TODO(Member 3): delete this line when the manager is real

class ContactManager_GX {
public:
    ContactManager_GX() {}
    ~ContactManager_GX() {}  // list_ owns the contacts and frees them

    ContactManager_GX(const ContactManager_GX&) = delete;
    ContactManager_GX& operator=(const ContactManager_GX&) = delete;

    // ---------------------------------------------------------------- CRUD --
    // TODO(Member 3): validate (non-empty name and phone, reject '|'),
    //   reject a duplicate phone, allocate ONCE, then insert into
    //   list_, hash_, bst_, trie_. Prints "[Success]" unless silent == true.
    bool addContact(const std::string& name, const std::string& phone,
                    const std::string& email, bool silent = false) {
        (void)name;
        (void)phone;
        (void)email;
        (void)silent;
        return false;  // TODO(Member 3)
    }

    // TODO(Member 3): must call recent_.touch(c) on a hit.
    Contact_GX* searchByPhone(const std::string& phone) {
        (void)phone;
        return nullptr;  // TODO(Member 3)
    }

    // TODO(Member 3): bst_.findByName, then touch every hit.
    std::vector<Contact_GX*> searchByName(const std::string& name) {
        (void)name;
        return {};  // TODO(Member 3)
    }

    // TODO(Member 3): trie_.startsWith, then touch every hit.
    std::vector<Contact_GX*> searchByPrefix(const std::string& prefix) {
        (void)prefix;
        return {};  // TODO(Member 3)
    }

    // TODO(Member 3): order matters -
    //   hash_.erase -> bst_.remove -> trie_.remove -> recent_.forget
    //   -> list_.remove  (list last: it frees the node)
    bool deleteContact(const std::string& phone) {
        (void)phone;
        return false;  // TODO(Member 3)
    }

    // TODO(Member 3): unlink from the indexes, list_.unlink, edit the fields,
    //   check the new phone is free (roll back if it is taken),
    //   list_.insertSorted, then re-insert into hash_/bst_/trie_.
    bool updateContact(const std::string& oldPhone, const std::string& newName,
                       const std::string& newPhone, const std::string& newEmail) {
        (void)oldPhone;
        (void)newName;
        (void)newPhone;
        (void)newEmail;
        return false;  // TODO(Member 3)
    }

    // ------------------------------------------------------------ display --
    // Member 1's part is already done; the menu (Member 4) prints the headers.
    void displayAll() const { list_.displayAll(); }
    void displayRecentlyViewed() const { recent_.display(); }
    bool recentlyViewedEmpty() const { return recent_.empty(); }

    int size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }

    // Deletes every contact through the list (the owner) and empties the
    // indexes + history. Safe to call twice. Member 3: reuse this in
    // clear(), in loadFromFile() and in the destructor path.
    void clear() {
        recent_.clear();   // history first: drop pointers before the nodes die
        hash_.clear();
        bst_.clear();
        trie_.clear();
        list_.clear();     // frees every Contact_GX
    }

    // ------------------------------------------------------------- file I/O --
    // Format: one contact per line, name|phone|email, '|' rejected in input.
    // TODO(Member 3): write through the list so the file is A-Z sorted.
    bool saveToFile(const std::string& fileName) const {
        (void)fileName;
        return false;  // TODO(Member 3)
    }

    // TODO(Member 3): clear() first, then rebuild everything through
    //   addContact(..., silent = true); skip malformed lines; a missing file
    //   on first run must not crash (return false).
    bool loadFromFile(const std::string& fileName) {
        (void)fileName;
        return false;  // TODO(Member 3)
    }

    // ---------------------------------------------------------------- undo --
    // TODO(Member 3): std::stack of actions (ADD, DELETE) storing a COPY of the
    //   data - not a pointer, because a deleted node no longer exists.
    //   Undo ADD -> deleteContact(phone).  Undo DELETE -> addContact(copy).
    //   Never push the undo itself back on the stack.
    bool undo() { return false; }  // TODO(Member 3)
    bool undoEmpty() const { return true; }
    std::size_t undoDepth() const { return 0; }

private:
    // The structures already exist and are wired to Member 1's code, so you
    // only fill in the method bodies above (add any private helpers you need).
    DoublyLinkedList_GX list_;    // SOLE OWNER of every Contact_GX
    RecentlyViewed_GX recent_;    // non-owning, last 5
    HashTable_GX hash_;           // non-owning, phone -> contact
    BST_GX bst_;                  // non-owning, lower-cased name -> contacts
    Trie_GX trie_;                // non-owning, name prefix -> contacts
};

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

#define GX_STUB_M4_MENU 1  // TODO(Member 4): delete this line when the menu is real

// The menu lives in ONE constants table so changing the order or the wording
// takes minutes (the brief requires this). Fill in the entries you decide on.
static const char* const GX_MENU_ITEMS[] = {
    // TODO(Member 4): replace these entries with the real menu, in the order
    // the example scenario uses, e.g.:
    "Add Contact", "Search by Phone", "Search by Name", "Search by Prefix",
    "Update Contact", "Delete Contact", "Undo", "Recently Viewed",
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

int main() {
#if defined(GX_STUB_M2_HASH) || defined(GX_STUB_M2_BST) || \
    defined(GX_STUB_M4_TRIE) || defined(GX_STUB_M3_MANAGER) || \
    defined(GX_STUB_M4_MENU)
    std::cout << "*** INTEGRATION BUILD: unfinished sections are still stubs ***\n";
    std::cout << "*** TODO owner map: M2 = HashTable/BST, M3 = ContactManager,"
                 " M4 = Trie/menu ***\n\n";
#endif

    ContactManager_GX manager;

    // Load at startup (a missing file on the first run must not crash).
    manager.loadFromFile("contacts.txt");

    std::cout << "=== All Contacts (A-Z) ===\n";
    if (manager.empty()) std::cout << "[Empty] No contacts yet.\n";
    else                 manager.displayAll();

    printMenu_GX();
    const int choice = readInt_GX();

    // TODO(Member 4): real menu loop:
    //   switch (choice) {
    //     case 1: addContact(...)       case 2: searchByPhone(...)
    //     case 3: searchByName(...)     case 4: searchByPrefix(...)
    //     case 5: updateContact(...)    case 6: deleteContact(...)
    //     case 7: undo()                case 8: displayRecentlyViewed()
    //     case 9: displayAll()          case 0: save + exit
    //     default: "[Error] Invalid choice"
    //   }
    //   Static-cast the int to char only after validating the range.
    std::cout << "[Error] Menu is not implemented yet (choice " << choice
              << "). See TODO inside main() for Member 4.\n";

    manager.saveToFile("contacts.txt");
    return 0;
}
