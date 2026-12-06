// ============================================================================
//  MEMBER 2  -  standalone test main for HashTable_GX and BST_GX.
//
//  Not part of the submission (the brief wants a single .cpp). It compiles the
//  merged ContactManager_GX.cpp and tests Member 2's sections directly, exactly
//  like the snippet tests Members 1/2 were asked to write before integration.
//
//  Build:  make test2      (or)
//          g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
//              member2/tests/test_member2.cpp -o build/test_member2
//
//  NOTE: main() comes from this file, so the merged file's main() is renamed
//  away with -Dmain=gx_app_main - see the Makefile target.
// ============================================================================

#include <iostream>
#include <string>
#include <vector>

// The merged file also contains main(); test builds pass -DGX_NO_APP_MAIN
// (see the Makefile) so that main() is left out and this file can own it.
#include "../../ContactManager_GX.cpp"   // Member 1 (done) + Member 2 (your sections)

// ----------------------------------------------------------------------------
//  Tiny assertion framework (same style as Member 1's tests)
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

static void checkEqInt(int actual, int expected, const std::string& what, int line) {
    ++g_checks;
    if (actual != expected) {
        ++g_failures;
        std::cout << "  FAIL (line " << line << "): " << what << " expected "
                  << expected << " got " << actual << "\n";
    }
}

#define CHECK_EQ_INT(actual, expected) checkEqInt((actual), (expected), #actual, __LINE__)

static void section(const std::string& name) { std::cout << "- " << name << "\n"; }

// Phone list of a vector of contacts, e.g. "0101 0102".
static std::string phones(const std::vector<Contact_GX*>& v) {
    std::string out;
    for (std::vector<Contact_GX*>::size_type i = 0; i < v.size(); ++i) {
        if (!out.empty()) out += ' ';
        out += v[i]->phone;
    }
    return out;
}

// Names in the order the vector holds them.
static std::string names(const std::vector<Contact_GX*>& v) {
    std::string out;
    for (std::vector<Contact_GX*>::size_type i = 0; i < v.size(); ++i) {
        if (!out.empty()) out += ' ';
        out += v[i]->name;
    }
    return out;
}

// ----------------------------------------------------------------------------
//  HashTable_GX
// ----------------------------------------------------------------------------
static void testHashInsertFind() {
    section("hash: insert, find, duplicate rejection");
    HashTable_GX hash;
    Contact_GX* a = new Contact_GX("Ali", "0100", "a@x.com");
    Contact_GX* b = new Contact_GX("Mona", "0101", "m@x.com");

    CHECK(hash.empty());
    CHECK(hash.insert(a));
    CHECK(hash.insert(b));
    CHECK_EQ_INT(hash.size(), 2);

    CHECK(hash.find("0100") == a);
    CHECK(hash.find("0101") == b);
    CHECK(hash.find("0999") == nullptr);       // unknown phone
    CHECK(hash.find("") == nullptr);           // empty key

    // Duplicate phone -> rejected, and the first owner of that key is kept.
    Contact_GX* dup = new Contact_GX("Other Name", "0100", "d@x.com");
    CHECK(!hash.insert(dup));                  // <- the "duplicate phone" rule
    CHECK_EQ_INT(hash.size(), 2);
    CHECK(hash.find("0100") == a);             // still the original contact

    // Bad input is rejected instead of corrupting the table.
    CHECK(!hash.insert(nullptr));
    Contact_GX* noPhone = new Contact_GX("No Phone", "", "n@x.com");
    CHECK(!hash.insert(noPhone));
    CHECK_EQ_INT(hash.size(), 2);

    delete dup;
    delete noPhone;
    hash.clear();                              // index only: contacts stay alive
    CHECK(hash.empty());
    CHECK(hash.find("0100") == nullptr);
    delete a;
    delete b;
}

static void testHashErase() {
    section("hash: erase");
    HashTable_GX hash;
    Contact_GX* a = new Contact_GX("Ali", "0100", "a@x.com");
    hash.insert(a);
    CHECK(hash.erase("0100"));
    CHECK(!hash.erase("0100"));                // already gone
    CHECK(!hash.erase(""));
    CHECK(hash.empty());

    // Erasing from the index does not free the contact (the list owns it):
    // the fields must still be readable here -> no use-after-free.
    CHECK_EQ_INT(hash.size(), 0);
    CHECK(a->phone == "0100");
    CHECK(a->name == "Ali");
    delete a;
}

// ----------------------------------------------------------------------------
//  BST_GX
// ----------------------------------------------------------------------------
static void testBstInsertFind() {
    section("bst: insert, exact find, case-insensitive");
    BST_GX bst;
    Contact_GX* ali = new Contact_GX("Ali Ibrahim", "01000000001", "a@x.com");
    Contact_GX* mona = new Contact_GX("Mona Adel", "01200000000", "m@x.com");
    Contact_GX* ziad = new Contact_GX("Ziad", "01100000000", "z@x.com");

    bst.insert(mona);
    bst.insert(ali);
    bst.insert(ziad);
    CHECK_EQ_INT(bst.size(), 3);               // three nodes
    CHECK_EQ_INT(bst.contactCount(), 3);

    std::vector<Contact_GX*> hit = bst.findByName("Ali Ibrahim");
    CHECK_EQ_INT(static_cast<int>(hit.size()), 1);
    CHECK(hit[0] == ali);

    // Case-insensitive lookup, display keeps the original spelling.
    hit = bst.findByName("ALI IBRAHIM");
    CHECK_EQ_INT(static_cast<int>(hit.size()), 1);
    CHECK(hit[0]->name == "Ali Ibrahim");
    hit = bst.findByName("ali ibrahim");
    CHECK_EQ_INT(static_cast<int>(hit.size()), 1);
    CHECK(hit[0] == ali);

    CHECK(bst.findByName("Nobody").empty());   // absent name
    CHECK(bst.findByName("").empty());
    CHECK(bst.findByName("Ali").empty());      // prefix is NOT an exact match

    // In-order traversal must come out A-Z.
    std::vector<Contact_GX*> all;
    bst.collectAll(all);
    CHECK_EQ_INT(static_cast<int>(all.size()), 3);
    CHECK_EQ_INT(static_cast<int>(names(all) == "Ali Ibrahim Mona Adel Ziad"), 1);

    bst.clear();
    CHECK(bst.empty());
    CHECK_EQ_INT(bst.size(), 0);
    delete ali;
    delete mona;
    delete ziad;
}

static void testBstDuplicateNames() {
    section("bst: duplicate names live in one node, ordered by phone");
    BST_GX bst;
    Contact_GX* a1 = new Contact_GX("Ali", "0300", "1@x.com");
    Contact_GX* a2 = new Contact_GX("Ali", "0100", "2@x.com");
    Contact_GX* a3 = new Contact_GX("ALI", "0200", "3@x.com");

    bst.insert(a1);
    bst.insert(a2);
    bst.insert(a3);                            // different case, same key
    CHECK_EQ_INT(bst.size(), 1);               // ONE node for the name "ali"
    CHECK_EQ_INT(bst.contactCount(), 3);
    CHECK_EQ_INT(static_cast<int>(phones(bst.findByName("Ali") ) == "0100 0200 0300"), 1);

    // Deleting one of them must not touch the node or the other two.
    CHECK(bst.remove(a1));
    CHECK_EQ_INT(bst.size(), 1);
    CHECK_EQ_INT(bst.contactCount(), 2);
    CHECK_EQ_INT(static_cast<int>(phones(bst.findByName("ali")) == "0100 0200"), 1);
    CHECK(!bst.remove(a1));                    // already removed

    // Removing the last one deletes the now-empty BST node.
    CHECK(bst.remove(a2));
    CHECK(bst.remove(a3));
    CHECK_EQ_INT(bst.size(), 0);
    CHECK_EQ_INT(bst.contactCount(), 0);
    CHECK(bst.empty());
    delete a1;
    delete a2;
    delete a3;
}

static void testBstRemoveCases() {
    section("bst: remove leaf / one child / two children / root");
    BST_GX bst;
    const char* namesIn[] = {"Mona", "Ali", "Ziad", "Bilal", "Nour", "Yara", "Wael"};
    const char* phonesIn[] = {"01", "02", "03", "04", "05", "06", "07"};
    std::vector<Contact_GX*> c;
    for (int i = 0; i < 7; ++i)
        c.push_back(new Contact_GX(namesIn[i], phonesIn[i], "x@x.com"));

    // Insert order chosen so the tree is: Mona root, Ali/Bilal left subtree,
    // Ziad/Nour/Yara/Wael right subtree -> all three cases are reachable.
    for (int i = 0; i < 7; ++i) bst.insert(c[static_cast<std::size_t>(i)]);
    CHECK_EQ_INT(bst.size(), 7);

    CHECK(bst.remove(c[6]));                   // Wael: leaf
    CHECK_EQ_INT(bst.size(), 6);
    CHECK(bst.remove(c[3]));                   // Bilal: leaf under Ali
    CHECK(bst.remove(c[1]));                   // Ali: has a child chain now
    CHECK_EQ_INT(static_cast<int>(bst.findByName("Ali").size()), 0);
    CHECK(bst.remove(c[0]));                   // Mona: root with two children
    CHECK_EQ_INT(bst.size(), 3);
    CHECK(bst.remove(c[2]));                   // Ziad: root with two children
    CHECK(bst.remove(c[4]));                   // Nour
    CHECK(bst.remove(c[5]));                   // Yara: last node
    CHECK_EQ_INT(bst.size(), 0);
    CHECK_EQ_INT(bst.contactCount(), 0);
    CHECK(bst.empty());

    std::vector<Contact_GX*> empty;
    bst.collectAll(empty);
    CHECK(empty.empty());
    for (std::vector<Contact_GX*>::size_type i = 0; i < c.size(); ++i) delete c[i];
}

static void testBstSortedInputWorstCase() {
    section("bst: sorted input degenerates into a chain (documented O(n))");
    BST_GX bst;
    std::vector<Contact_GX*> c;
    for (int i = 0; i < 50; ++i) {
        char phone[8];
        std::snprintf(phone, sizeof(phone), "01%03d", i);
        // Sorted names -> the plain BST becomes a right-leaning chain.
        c.push_back(new Contact_GX("Name" + std::to_string(1000 + i), phone, "x@x.com"));
        bst.insert(c.back());
    }
    CHECK_EQ_INT(bst.size(), 50);
    // Correctness must survive the bad shape.
    std::vector<Contact_GX*> all;
    bst.collectAll(all);
    CHECK_EQ_INT(static_cast<int>(all.size()), 50);
    CHECK(all.front() == c.front());
    CHECK(all.back() == c.back());
    for (int i = 0; i < 50; i += 2) CHECK(bst.remove(c[static_cast<std::size_t>(i)]));
    CHECK_EQ_INT(bst.size(), 25);
    CHECK_EQ_INT(bst.contactCount(), 25);
    bst.clear();                                // post-order free of the chain
    for (std::vector<Contact_GX*>::size_type i = 0; i < c.size(); ++i) delete c[i];
}

static void testBstRejectsBadInput() {
    section("bst: null / empty names are ignored");
    BST_GX bst;
    bst.insert(nullptr);
    Contact_GX* noName = new Contact_GX("", "0100", "x@x.com");
    bst.insert(noName);
    CHECK(bst.empty());
    CHECK_EQ_INT(bst.size(), 0);
    CHECK(!bst.remove(nullptr));
    CHECK(!bst.remove(noName));                // not stored
    delete noName;
}

int main() {
    // Keep Member 4's menu helpers referenced: this test build omits main(), so
    // otherwise -Wunused-function would warn about them (tests must stay clean).
    (void)&printMenu_GX;
    (void)&readInt_GX;

    std::cout << "=== Member 2 unit tests: HashTable_GX + BST_GX ===\n";

    testHashInsertFind();
    testHashErase();
    testBstInsertFind();
    testBstDuplicateNames();
    testBstRemoveCases();
    testBstSortedInputWorstCase();
    testBstRejectsBadInput();

    std::cout << "=== " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed";
    if (g_failures == 0) std::cout << "  --  ALL TESTS PASSED";
    std::cout << " ===\n";
    return g_failures == 0 ? 0 : 1;
}
