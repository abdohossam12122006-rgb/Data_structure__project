// ============================================================================
//  MEMBER 1  -  standalone test main for DoublyLinkedList_GX and
//  RecentlyViewed_GX.
//
//  This file is NOT part of the submission: the brief asks for a single .cpp.
//  It exists so Member 1 can unit-test the classes before integration day.
//
//  Build:  make test          (or)
//          g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
//              member1/tests/test_member1.cpp -o build/test_member1
// ============================================================================

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../member1_snippet.cpp"

// ----------------------------------------------------------------------------
//  Tiny assertion framework (no external dependencies)
// ----------------------------------------------------------------------------
static int g_checks = 0;
static int g_failures = 0;

static void check(bool condition, const std::string& what, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cout << "  FAIL (line " << line << "): " << what << "\n";
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

static void checkEq(const std::string& actual, const std::string& expected,
                    const std::string& what, int line) {
    ++g_checks;
    if (actual != expected) {
        ++g_failures;
        std::cout << "  FAIL (line " << line << "): " << what << "\n"
                  << "    expected: [" << expected << "]\n"
                  << "    actual  : [" << actual << "]\n";
    }
}

#define CHECK_EQ(actual, expected) checkEq((actual), (expected), #actual, __LINE__)

static void section(const std::string& name) {
    std::cout << "- " << name << "\n";
}

// Creates a contact on the heap (the list will own it).
static Contact_GX* makeContact(const std::string& name, const std::string& phone,
                               const std::string& email = "x@example.com") {
    return new Contact_GX(name, phone, email);
}

// Human readable dump of a list.
static std::string dump(const DoublyLinkedList_GX& list) {
    std::ostringstream out;
    list.displayAll(out);
    return out.str();
}

// "Name|Phone" chain, convenient for order assertions.
static std::string chain(const DoublyLinkedList_GX& list) {
    std::string result;
    for (const Contact_GX* c = list.head(); c != nullptr; c = c->next) {
        if (!result.empty()) result += ' ';
        result += c->name + "|" + c->phone;
    }
    return result;
}

// ----------------------------------------------------------------------------
//  Tests
// ----------------------------------------------------------------------------
static void testEmptyList() {
    section("empty list");
    DoublyLinkedList_GX list;
    CHECK(list.empty());
    CHECK_EQ(std::to_string(list.size()), "0");
    CHECK(list.head() == nullptr);
    CHECK(list.tail() == nullptr);
    CHECK_EQ(dump(list), "");            // nothing at all, no header
    CHECK(!list.owns(nullptr));
    list.remove(nullptr);                // must not crash
    list.unlink(nullptr);
}

static void testOwnershipGuards() {
    section("ownership guards");
    DoublyLinkedList_GX list;
    Contact_GX* a = list.insertSorted(makeContact("Ali", "0100"));
    CHECK(a != nullptr);
    CHECK(list.insertSorted(a) == nullptr);      // already linked -> rejected
    CHECK(list.insertSorted(nullptr) == nullptr);
    CHECK_EQ(std::to_string(list.size()), "1");

    // A detached contact (never inserted) must not be freed by remove().
    Contact_GX* orphan = makeContact("Orphan", "0999");
    list.remove(orphan);
    CHECK(list.size() == 1);
    delete orphan;                                // the test owns it here

    // A contact that was unlinked is no longer owned either.
    list.unlink(a);
    list.remove(a);
    CHECK(list.empty());
    delete a;
}

static void testInsertSortedOrder() {
    section("sorted insert: head, middle, tail");
    DoublyLinkedList_GX list;
    list.insertSorted(makeContact("Mona", "0100"));
    list.insertSorted(makeContact("Ali", "0101"));     // before head
    list.insertSorted(makeContact("Ziad", "0102"));    // after tail
    list.insertSorted(makeContact("Hana", "0103"));    // between
    CHECK_EQ(chain(list), "Ali|0101 Hana|0103 Mona|0100 Ziad|0102");
    CHECK_EQ(list.head()->name, "Ali");
    CHECK_EQ(list.tail()->name, "Ziad");
    CHECK_EQ(std::to_string(list.size()), "4");

    // Display format is exactly "Name | Phone | Email"
    CHECK_EQ(dump(list),
             "Ali | 0101 | x@example.com\n"
             "Hana | 0103 | x@example.com\n"
             "Mona | 0100 | x@example.com\n"
             "Ziad | 0102 | x@example.com\n");
}

static void testCaseInsensitiveOrder() {
    section("case-insensitive A-Z, displayed as typed");
    DoublyLinkedList_GX list;
    list.insertSorted(makeContact("ali", "0100"));
    list.insertSorted(makeContact("Bilal", "0101"));
    list.insertSorted(makeContact("Ahmed", "0102"));
    list.insertSorted(makeContact("bilal", "0103"));
    // Lower-cased comparison: ahmed < ali < bilal (ties by phone: 0101 < 0103)
    CHECK_EQ(chain(list), "Ahmed|0102 ali|0100 Bilal|0101 bilal|0103");
    // Display keeps the author's capitalisation.
    std::ostringstream out;
    list.displayAll(out);
    CHECK(out.str().find("ali | 0100") != std::string::npos);
    CHECK(out.str().find("Bilal | 0101") != std::string::npos);
    CHECK(out.str().find("bilal | 0103") != std::string::npos);
}

static void testDuplicateNamesTieBrokenByPhone() {
    section("duplicate names allowed, tie broken by phone");
    DoublyLinkedList_GX list;
    list.insertSorted(makeContact("Ali", "0300"));
    list.insertSorted(makeContact("Ali", "0100"));
    list.insertSorted(makeContact("Ali", "0200"));
    list.insertSorted(makeContact("ALI", "0150"));
    CHECK_EQ(chain(list), "Ali|0100 ALI|0150 Ali|0200 Ali|0300");
    CHECK_EQ(std::to_string(list.size()), "4");
}

static void testRemoveHeadTailMiddleOnlyNode() {
    section("remove head / middle / tail / only node");
    DoublyLinkedList_GX list;
    Contact_GX* a = list.insertSorted(makeContact("A", "01"));
    Contact_GX* b = list.insertSorted(makeContact("B", "02"));
    Contact_GX* c = list.insertSorted(makeContact("C", "03"));
    Contact_GX* d = list.insertSorted(makeContact("D", "04"));

    list.remove(b);                                  // middle
    CHECK_EQ(chain(list), "A|01 C|03 D|04");
    list.remove(a);                                  // head
    CHECK_EQ(chain(list), "C|03 D|04");
    CHECK_EQ(list.head()->name, "C");
    CHECK(list.head()->prev == nullptr);
    list.remove(d);                                  // tail
    CHECK_EQ(chain(list), "C|03");
    CHECK_EQ(list.tail()->name, "C");
    CHECK(list.tail()->next == nullptr);
    list.remove(c);                                  // only node
    CHECK(list.empty());
    CHECK(list.head() == nullptr);
    CHECK(list.tail() == nullptr);
    CHECK_EQ(std::to_string(list.size()), "0");
}

static void testUnlinkThenReinsert() {
    section("unlink keeps the node alive (updateContact path)");
    DoublyLinkedList_GX list;
    list.insertSorted(makeContact("Ali", "0100"));
    Contact_GX* mona = list.insertSorted(makeContact("Mona", "0101"));
    list.insertSorted(makeContact("Ziad", "0102"));

    list.unlink(mona);
    CHECK_EQ(chain(list), "Ali|0100 Ziad|0102");
    CHECK_EQ(std::to_string(list.size()), "2");
    CHECK(mona->prev == nullptr && mona->next == nullptr);   // detached
    CHECK(!list.owns(mona));

    // Rename in place, then re-insert: it must land in the new position.
    mona->name = "Ahmed";
    CHECK(list.insertSorted(mona) != nullptr);
    CHECK_EQ(chain(list), "Ahmed|0101 Ali|0100 Ziad|0102");
    CHECK_EQ(std::to_string(list.size()), "3");
}

static void testClear() {
    section("clear");
    DoublyLinkedList_GX list;
    for (int i = 0; i < 20; ++i) {
        list.insertSorted(makeContact("Name" + std::to_string(i),
                                      "010" + std::to_string(100 + i)));
    }
    CHECK(list.size() == 20);
    list.clear();
    CHECK(list.empty());
    CHECK_EQ(std::to_string(list.size()), "0");
    CHECK(list.head() == nullptr && list.tail() == nullptr);
    list.clear();                                    // clearing twice is safe
    CHECK(list.empty());
}

static void testRecentlyViewedBasics() {
    section("recently viewed: cap of 5, most recent first");
    DoublyLinkedList_GX list;
    RecentlyViewed_GX recent;
    std::vector<Contact_GX*> all;
    for (int i = 0; i < 7; ++i) {
        all.push_back(list.insertSorted(makeContact("Name" + std::to_string(i),
                                                    "010" + std::to_string(i))));
    }

    CHECK(recent.empty());
    CHECK_EQ(std::to_string(recent.size()), "0");

    for (int i = 0; i < 7; ++i) recent.touch(all[static_cast<std::size_t>(i)]);
    CHECK_EQ(std::to_string(recent.size()), "5");     // capped at CAPACITY
    CHECK(recent.contains(all[6]));                   // newest
    CHECK(recent.contains(all[2]));
    CHECK(!recent.contains(all[1]));                  // dropped as oldest
    CHECK(!recent.contains(all[0]));

    std::vector<Contact_GX*> snap = recent.snapshot();
    CHECK(snap.size() == 5);
    CHECK(snap.front() == all[6]);
    CHECK(snap.back() == all[2]);
}

static void testRecentlyViewedMoveToFrontAndForget() {
    section("recently viewed: move to front, forget on delete");
    DoublyLinkedList_GX list;
    RecentlyViewed_GX recent;
    Contact_GX* a = list.insertSorted(makeContact("Ali", "0100"));
    Contact_GX* b = list.insertSorted(makeContact("Bilal", "0101"));
    Contact_GX* c = list.insertSorted(makeContact("Cara", "0102"));

    recent.touch(a);
    recent.touch(b);
    recent.touch(c);
    CHECK(recent.snapshot().front() == c);

    recent.touch(a);                                  // re-view -> front
    std::vector<Contact_GX*> snap = recent.snapshot();
    CHECK(snap.size() == 3);
    CHECK(snap[0] == a);
    CHECK(snap[1] == c);
    CHECK(snap[2] == b);

    // Deletion order used by ContactManager_GX: forget first, then remove.
    recent.forget(b);
    CHECK(!recent.contains(b));
    CHECK_EQ(std::to_string(recent.size()), "2");
    list.remove(b);

    recent.forget(b);                                 // forgetting twice is safe
    recent.forget(nullptr);
    CHECK_EQ(std::to_string(recent.size()), "2");

    std::ostringstream out;
    recent.display(out);
    CHECK_EQ(out.str(),
             "Ali | 0100 | x@example.com\n"
             "Cara | 0102 | x@example.com\n");

    list.remove(a);
    list.remove(c);
    recent.clear();
    CHECK(recent.empty());
}

static void testRecentlyViewedEmptyDisplay() {
    section("recently viewed: empty display prints nothing");
    RecentlyViewed_GX recent;
    std::ostringstream out;
    recent.display(out);
    CHECK_EQ(out.str(), "");
    CHECK(recent.snapshot().empty());
}

static void testNoDanglingAfterDeleteAll() {
    section("stress: 200 inserts, delete every 3rd, then clear");
    DoublyLinkedList_GX list;
    RecentlyViewed_GX recent;
    std::vector<Contact_GX*> all;
    for (int i = 0; i < 200; ++i) {
        char phone[16];
        std::snprintf(phone, sizeof(phone), "01%03d", i);
        Contact_GX* c = list.insertSorted(
            makeContact(((i % 3 == 0) ? "ali" : "Name") + std::to_string(i % 17), phone));
        all.push_back(c);
        recent.touch(c);                       // history keeps the newest 5
    }
    CHECK(list.size() == 200);

    int deleted = 0;
    for (int i = 0; i < 200; i += 3) {
        Contact_GX* victim = all[static_cast<std::size_t>(i)];
        recent.forget(victim);                 // avoid a dangling history entry
        list.remove(victim);
        ++deleted;
    }
    CHECK_EQ(std::to_string(list.size()), std::to_string(200 - deleted));

    // The list must still be a valid doubly linked list in both directions.
    Contact_GX* prev = nullptr;
    int forward = 0;
    for (Contact_GX* c = list.head(); c != nullptr; c = c->next) {
        CHECK(c->prev == prev);
        prev = c;
        ++forward;
    }
    CHECK(forward == list.size());
    CHECK(prev == list.tail());
    int backward = 0;
    for (Contact_GX* c = list.tail(); c != nullptr; c = c->prev) ++backward;
    CHECK(backward == list.size());

    for (std::vector<Contact_GX*>::size_type i = 0; i < recent.snapshot().size(); ++i) {
        CHECK(list.owns(recent.snapshot()[i]));   // no dangling inside history
    }
    list.clear();                                  // frees every contact
    recent.clear();
    CHECK(list.empty() && recent.empty());
}

int main() {
    std::cout << "=== Member 1 unit tests: DoublyLinkedList_GX + RecentlyViewed_GX ===\n";

    testEmptyList();
    testOwnershipGuards();
    testInsertSortedOrder();
    testCaseInsensitiveOrder();
    testDuplicateNamesTieBrokenByPhone();
    testRemoveHeadTailMiddleOnlyNode();
    testUnlinkThenReinsert();
    testClear();
    testRecentlyViewedBasics();
    testRecentlyViewedMoveToFrontAndForget();
    testRecentlyViewedEmptyDisplay();
    testNoDanglingAfterDeleteAll();

    std::cout << "=== " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed";
    if (g_failures == 0) std::cout << "  --  ALL TESTS PASSED";
    std::cout << " ===\n";
    return g_failures == 0 ? 0 : 1;
}
