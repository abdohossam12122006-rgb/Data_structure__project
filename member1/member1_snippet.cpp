// ============================================================================
//  Contact Manager  -  MEMBER 1 SNIPPET  (Foundation, Doubly Linked List,
//  Integration Lead)
//
//  Everything between the BEGIN/END markers below is pasted into the merged
//  single .cpp file, in the order stated by the brief:
//      Contact -> DoublyLinkedList -> HashTable -> BST -> Trie
//      -> ContactManager -> main
//  Select the marked region and replace the <REPLACE THIS BLOCK> placeholder
//  that Member 1 left in the merged file (see member1/INTEGRATION.md).
//
//  OWNERSHIP RULE OF THE WHOLE PROJECT (please do not break it):
//      DoublyLinkedList_GX is the ONLY owner of Contact_GX memory.
//      HashTable_GX / BST_GX / Trie_GX / RecentlyViewed_GX store
//      non-owning Contact_GX* pointers and must never call delete on a
//      Contact_GX.
//
//  Compiles with:  g++ -std=c++17 -Wall -Wextra -Wpedantic -g
//  (zero errors, zero warnings)
// ============================================================================

#include <cctype>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

// ============================================================================
//  BEGIN MEMBER 1 SNIPPET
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
//  END MEMBER 1 SNIPPET
// ============================================================================
