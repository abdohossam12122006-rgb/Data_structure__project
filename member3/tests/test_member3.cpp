// ============================================================================
//  MEMBER 3  -  standalone test main for ContactManager_GX.
//
//  Not part of the submission (the brief wants a single .cpp). It compiles the
//  merged ContactManager_GX.cpp with -DGX_NO_APP_MAIN and checks the manager:
//  add / delete / update stay in sync, file load skips bad lines, undo stores
//  copies, and a missing file does not crash.
//
//  Build:  make test3
//          g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
//              -DGX_NO_APP_MAIN member3/tests/test_member3.cpp -o build/test_member3
// ============================================================================

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// The merged file also contains main(); test builds pass -DGX_NO_APP_MAIN.
#include "../../ContactManager_GX.cpp"

// ----------------------------------------------------------------------------
//  Tiny assertion framework (same style as Member 1 / Member 2)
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

static void checkEqStr(const std::string& actual, const std::string& expected,
                       const std::string& what, int line) {
    ++g_checks;
    if (actual != expected) {
        ++g_failures;
        std::cout << "  FAIL (line " << line << "): " << what << "\n    expected ["
                  << expected << "]\n    got      [" << actual << "]\n";
    }
}

#define CHECK_EQ_STR(actual, expected) checkEqStr((actual), (expected), #actual, __LINE__)

static void section(const std::string& name) { std::cout << "- " << name << "\n"; }

// Adds through the real (non-silent) path, but swallows the [Success] line
// so the test log stays readable. The message itself is checked separately.
static bool add(ContactManager_GX& manager, const std::string& name,
                const std::string& phone, const std::string& email) {
    std::ostringstream sink;
    std::streambuf* old = std::cout.rdbuf(sink.rdbuf());
    const bool ok = manager.addContact(name, phone, email, false);
    std::cout.rdbuf(old);
    return ok;
}

static std::string shown(const ContactManager_GX& manager) {
    std::ostringstream out;
    manager.displayAll(out);
    return out.str();
}

// Every listed contact is reachable by phone and by its exact name, and the
// list length matches manager.size(). This is the sync check.
static void checkInSync(ContactManager_GX& manager, int line) {
    std::istringstream in(shown(manager));
    std::string row;
    int rows = 0;
    while (std::getline(in, row)) {
        if (row.empty()) continue;
        ++rows;
        const std::string::size_type bar1 = row.find('|');
        const std::string::size_type bar2 = row.find('|', bar1 + 1);
        check(bar1 != std::string::npos && bar2 != std::string::npos,
              "display row has two separators", line);
        if (bar1 == std::string::npos || bar2 == std::string::npos) continue;
        // "Name | Phone | Email" — printContact_GX puts spaces around '|'.
        const std::string name = row.substr(0, bar1 - 1);
        const std::string phone = row.substr(bar1 + 2, bar2 - bar1 - 3);
        Contact_GX* byPhone = manager.findByPhone(phone);
        check(byPhone != nullptr && byPhone->name == name, "phone index matches list", line);
        const std::vector<Contact_GX*> byName = manager.searchByName(name);
        bool found = false;
        for (std::vector<Contact_GX*>::size_type i = 0; i < byName.size(); ++i) {
            if (byName[i] == byPhone) found = true;
        }
        check(found, "name index matches list", line);
    }
    checkEqInt(rows, manager.size(), "displayed rows", line);
}

// ----------------------------------------------------------------------------
//  Add
// ----------------------------------------------------------------------------
static void testAddValidationAndOrder() {
    section("add: validation, duplicate phone, A-Z order");
    ContactManager_GX manager;

    CHECK(manager.empty());
    CHECK(!add(manager, "", "0100", "a@x.com"));          // empty name
    CHECK(!add(manager, "Ali", "", "a@x.com"));           // empty phone
    CHECK(!add(manager, "A|li", "0100", "a@x.com"));      // pipe in the name
    CHECK(!add(manager, "Ali", "01|00", "a@x.com"));      // pipe in the phone
    CHECK(!add(manager, "Ali", "0100", "a|x.com"));       // pipe in the email
    CHECK(manager.empty());
    CHECK(manager.undoEmpty());                           // a rejected add is not recorded

    CHECK(add(manager, "Zeina Ismail", "0500-0102", "zeina@example.com"));
    CHECK(add(manager, "Hend Ragab", "0500-0103", "hend@example.com"));
    CHECK(add(manager, "Saleh ElSaleh", "0500-0101", "saleh@example.com"));
    CHECK(!add(manager, "Someone Else", "0500-0101", "x@x.com"));  // duplicate phone
    CHECK_EQ_INT(manager.size(), 3);
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 3);

    // Case-insensitive A-Z, displayed as typed. Same name would tie-break by phone.
    CHECK_EQ_STR(shown(manager),
                 "Hend Ragab | 0500-0103 | hend@example.com\n"
                 "Saleh ElSaleh | 0500-0101 | saleh@example.com\n"
                 "Zeina Ismail | 0500-0102 | zeina@example.com\n");

    // Empty email is allowed. Capitalisation does not create a second BST key.
    CHECK(add(manager, "ali", "0500-0200", ""));
    CHECK(add(manager, "ALI", "0500-0199", "Ali@x.com"));
    const std::vector<Contact_GX*> alis = manager.searchByName("Ali");
    CHECK_EQ_INT(static_cast<int>(alis.size()), 2);
    CHECK(alis[0]->phone == "0500-0199");  // same name, ordered by phone
    CHECK(alis[1]->phone == "0500-0200");
    CHECK(alis[0]->name == "ALI");         // displayed as typed
    CHECK(alis[1]->email.empty());
    checkInSync(manager, __LINE__);
}

static void testAddSuccessMessage() {
    section("add: [Success] message, silent add stays quiet");
    ContactManager_GX manager;
    std::ostringstream loud;
    std::streambuf* old = std::cout.rdbuf(loud.rdbuf());
    CHECK(manager.addContact("Sham Anas", "0500-33455", "sham@example", false));
    std::cout.rdbuf(old);
    CHECK_EQ_STR(loud.str(), "[Success] Contact 'Sham Anas' added.\n");

    std::ostringstream quiet;
    old = std::cout.rdbuf(quiet.rdbuf());
    CHECK(manager.addContact("No Print", "0500-9999", "n@x.com", true));
    std::cout.rdbuf(old);
    CHECK(quiet.str().empty());
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 1);  // silent add is not undone
}

// ----------------------------------------------------------------------------
//  Search + Recently Viewed
// ----------------------------------------------------------------------------
static void testSearchTouchesHistory() {
    section("search: phone, name, missing, recently viewed");
    ContactManager_GX manager;
    add(manager, "Ali Ibrahim", "0100", "a@x.com");
    add(manager, "Ali Ibrahim", "0101", "b@x.com");
    add(manager, "Mona Adel", "0102", "m@x.com");
    CHECK(manager.recentlyViewedEmpty());

    CHECK(manager.searchByPhone("0199") == nullptr);
    CHECK(manager.recentlyViewedEmpty());          // a miss is not a view

    Contact_GX* mona = manager.searchByPhone("0102");
    CHECK(mona != nullptr);
    CHECK(mona->name == "Mona Adel");
    CHECK_EQ_INT(manager.recentlyViewedSize(), 1);

    const std::vector<Contact_GX*> none = manager.searchByName("Nobody");
    CHECK(none.empty());
    const std::vector<Contact_GX*> alis = manager.searchByName("ali ibrahim");
    CHECK_EQ_INT(static_cast<int>(alis.size()), 2);
    CHECK_EQ_INT(manager.recentlyViewedSize(), 3);  // Mona + both Alis

    // Delete must forget the history entry, otherwise it dangles.
    CHECK(manager.deleteContact("0102"));
    CHECK(manager.findByPhone("0102") == nullptr);
    CHECK_EQ_INT(manager.recentlyViewedSize(), 2);
    std::ostringstream history;
    manager.displayRecentlyViewed(history);
    CHECK(history.str().find("Mona") == std::string::npos);
    CHECK(history.str().find("0100") != std::string::npos);
    checkInSync(manager, __LINE__);
}

static void testPrefixForwardsToTrie() {
    section("search: prefix forwards to the trie");
    ContactManager_GX manager;
    add(manager, "Ali Ibrahim", "0100", "a@x.com");
    add(manager, "Mona Adel", "0102", "m@x.com");

    // "zzz" matches nothing even after Member 4 fills the Trie in.
    // Every pointer that DOES come back must still be a live contact, and a
    // hit must be recorded in Recently Viewed.
    const std::vector<Contact_GX*> none = manager.searchByPrefix("zzz");
    CHECK(none.empty());
    CHECK(manager.recentlyViewedEmpty());

    const std::vector<Contact_GX*> hits = manager.searchByPrefix("Al");
    for (std::vector<Contact_GX*>::size_type i = 0; i < hits.size(); ++i) {
        CHECK(manager.findByPhone(hits[i]->phone) == hits[i]);
    }
    if (hits.empty()) CHECK(manager.recentlyViewedEmpty());
    else CHECK(!manager.recentlyViewedEmpty());
}

// ----------------------------------------------------------------------------
//  Delete + Update
// ----------------------------------------------------------------------------
static void testDelete() {
    section("delete: missing phone, last node, one of a duplicated name");
    ContactManager_GX manager;
    CHECK(!manager.deleteContact("0100"));
    CHECK(manager.undoEmpty());

    add(manager, "Hend Ragab", "0500-0103", "hend@example.com");
    add(manager, "Ali", "0100", "a@x.com");
    add(manager, "Ali", "0101", "b@x.com");
    CHECK(manager.deleteContact("0500-0103"));
    CHECK(!manager.deleteContact("0500-0103"));       // already gone
    CHECK(manager.findByPhone("0500-0103") == nullptr);
    CHECK(manager.searchByName("Hend Ragab").empty());

    CHECK(manager.deleteContact("0100"));
    const std::vector<Contact_GX*> left = manager.searchByName("ALI");
    CHECK_EQ_INT(static_cast<int>(left.size()), 1);
    CHECK(left[0]->phone == "0101");
    CHECK_EQ_INT(manager.size(), 1);
    checkInSync(manager, __LINE__);

    CHECK(manager.deleteContact("0101"));
    CHECK(manager.empty());
    CHECK_EQ_STR(shown(manager), "");
}

static void testUpdate() {
    section("update: re-sort, phone change, rollback when the phone is taken");
    ContactManager_GX manager;
    add(manager, "Mona Adel", "0102", "m@x.com");
    add(manager, "Ali Hassan", "0100", "a@x.com");
    add(manager, "Ziad Nabil", "0105", "z@x.com");

    CHECK(!manager.updateContact("0199", "Nope", "0108", "n@x.com"));  // missing
    CHECK(!manager.updateContact("0100", "", "0108", "n@x.com"));      // empty name
    CHECK(!manager.updateContact("0100", "Ali", "0108", "a|x.com"));   // pipe
    CHECK_EQ_INT(manager.size(), 3);                                   // nothing changed

    // New name: the node is unlinked and re-inserted, so A-Z moves it.
    CHECK(manager.updateContact("0105", "Adam Nabil", "0105", "adam@x.com"));
    CHECK(manager.findByPhone("0105")->name == "Adam Nabil");
    CHECK(manager.searchByName("Ziad Nabil").empty());
    CHECK_EQ_INT(static_cast<int>(manager.searchByName("adam nabil").size()), 1);

    // New phone, same contact. The old phone must disappear.
    CHECK(manager.updateContact("0100", "Ali Hassan", "0109", "ali@x.com"));
    CHECK(manager.findByPhone("0100") == nullptr);
    CHECK(manager.findByPhone("0109") != nullptr);
    CHECK(manager.findByPhone("0109")->email == "ali@x.com");

    // Phone already used -> roll back. Ali stays Ali, Mona stays Mona.
    CHECK(!manager.updateContact("0109", "Stolen", "0102", "nope@x.com"));
    CHECK(manager.findByPhone("0109") != nullptr);
    CHECK(manager.findByPhone("0109")->name == "Ali Hassan");
    CHECK(manager.findByPhone("0102")->name == "Mona Adel");
    CHECK(manager.searchByName("Stolen").empty());

    CHECK_EQ_STR(shown(manager),
                 "Adam Nabil | 0105 | adam@x.com\n"
                 "Ali Hassan | 0109 | ali@x.com\n"
                 "Mona Adel | 0102 | m@x.com\n");
    checkInSync(manager, __LINE__);

    // Update is not one of the undoable actions (ADD / DELETE only).
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 3);
}

// ----------------------------------------------------------------------------
//  Undo
// ----------------------------------------------------------------------------
static void testUndo() {
    section("undo: empty stack, undo add, undo delete, no re-push");
    ContactManager_GX manager;
    CHECK(!manager.undo());
    CHECK(manager.undoEmpty());

    CHECK(add(manager, "Saleh ElSaleh", "0500-0101", "saleh@example.com"));
    CHECK(add(manager, "Sham Anas", "0500-33455", "sham@example"));
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 2);

    CHECK(manager.undo());                                 // undo the add of Sham
    CHECK(manager.findByPhone("0500-33455") == nullptr);
    CHECK_EQ_INT(manager.size(), 1);
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 1);  // undo itself was not pushed

    CHECK(manager.deleteContact("0500-0101"));
    CHECK(manager.empty());
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 2);  // ADD then DELETE

    CHECK(manager.undo());                                 // undo the delete: re-add the copy
    Contact_GX* saleh = manager.findByPhone("0500-0101");
    CHECK(saleh != nullptr);
    CHECK(saleh->name == "Saleh ElSaleh");
    CHECK(saleh->email == "saleh@example.com");
    CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 1);

    CHECK(manager.undo());                                 // undo the original add
    CHECK(manager.empty());
    CHECK(manager.undoEmpty());
    CHECK(!manager.undo());
}

// ----------------------------------------------------------------------------
//  File persistence
// ----------------------------------------------------------------------------
static const char* const kFile = "member3_tmp_contacts.txt";

static void writeRaw(const std::string& body) {
    std::ofstream out(kFile);
    out << body;
}

static void testFiles() {
    section("file: save/load, missing file, corrupt lines, restart");
    std::remove(kFile);

    ContactManager_GX manager;
    CHECK(!manager.loadFromFile("member3_no_such_file.txt"));  // first run
    CHECK(manager.empty());

    add(manager, "Zeina Ismail", "0500-0102", "zeina@example.com");
    add(manager, "Hend Ragab", "0500-0103", "hend@example.com");
    CHECK(!manager.loadFromFile("member3_no_such_file.txt"));  // keep what we have
    CHECK_EQ_INT(manager.size(), 2);

    CHECK(manager.saveToFile(kFile));
    {
        std::ifstream in(kFile);
        std::stringstream buffer;
        buffer << in.rdbuf();
        // Saved in list order, not insertion order.
        // File format has no spaces around '|'. Display does; the file does not.
        CHECK_EQ_STR(buffer.str(),
                     "Hend Ragab|0500-0103|hend@example.com\n"
                     "Zeina Ismail|0500-0102|zeina@example.com\n");
    }

    // A later session: load rebuilds every index through addContact(silent).
    ContactManager_GX restarted;
    CHECK(restarted.loadFromFile(kFile));
    CHECK_EQ_INT(restarted.size(), 2);
    CHECK(restarted.undoEmpty());             // loading must not fill the undo stack
    CHECK(restarted.findByPhone("0500-0103")->name == "Hend Ragab");
    CHECK_EQ_INT(static_cast<int>(restarted.searchByName("zeina ismail").size()), 1);
    CHECK_EQ_STR(shown(restarted), shown(manager));

    // Opening a file replaces memory. A third in-memory contact is dropped.
    add(manager, "Extra Person", "0500-9999", "e@x.com");
    CHECK_EQ_INT(manager.size(), 3);
    CHECK(manager.loadFromFile(kFile));
    CHECK_EQ_INT(manager.size(), 2);
    CHECK(manager.findByPhone("0500-9999") == nullptr);

    // Corrupt file: bad lines are skipped, valid ones are kept, order is rebuilt.
    writeRaw(
        "this line is garbage\n"
        "\n"
        "Alice Ahmed|0100|a@x.com\r\n"
        "only-one-field\n"
        "Bob|0101|b@x.com|EXTRA\n"
        "|0102|missing-name\n"
        "Carol||missing-phone\n"
        "Dave Samir|0103|d@x.com\n"
        "Alice Ahmed|0100|duplicate-phone\n");
    CHECK(manager.loadFromFile(kFile));
    CHECK_EQ_INT(manager.size(), 2);
    CHECK(manager.findByPhone("0100")->name == "Alice Ahmed");
    CHECK(manager.findByPhone("0100")->email == "a@x.com");  // first copy wins
    CHECK(manager.findByPhone("0103")->name == "Dave Samir");
    CHECK(manager.findByPhone("0101") == nullptr);
    CHECK_EQ_STR(shown(manager),
                 "Alice Ahmed | 0100 | a@x.com\n"
                 "Dave Samir | 0103 | d@x.com\n");
    checkInSync(manager, __LINE__);

    // An empty file is valid and clears the book.
    writeRaw("");
    CHECK(manager.loadFromFile(kFile));
    CHECK(manager.empty());
    CHECK(manager.undoEmpty());

    CHECK(!manager.saveToFile(""));  // cannot create a file with an empty path
    std::remove(kFile);
}

static void testClear() {
    section("clear: contacts, history and undo all drop");
    ContactManager_GX manager;
    add(manager, "Ali", "0100", "a@x.com");
    manager.searchByPhone("0100");
    CHECK(!manager.recentlyViewedEmpty());
    CHECK(!manager.undoEmpty());
    manager.clear();
    CHECK(manager.empty());
    CHECK(manager.recentlyViewedEmpty());
    CHECK(manager.undoEmpty());
    CHECK(manager.findByPhone("0100") == nullptr);
    manager.clear();  // safe to call twice
    CHECK(manager.empty());
}

// ----------------------------------------------------------------------------
//  Added after review: stale undo records, trimming, empty-email round trip,
//  Trie synchronisation (runs as soon as Member 4 removes GX_STUB_M4_TRIE)
// ----------------------------------------------------------------------------
static void testUndoStaleRecords() {
    section("undo: a stale record (phone changed by update) never blocks the stack");
    {
        ContactManager_GX manager;
        add(manager, "A", "0100", "a@x.com");
        add(manager, "B", "0200", "b@x.com");
        CHECK(manager.updateContact("0100", "A", "0109", "a@x.com"));  // not undoable
        CHECK_EQ_INT(static_cast<int>(manager.undoDepth()), 2);

        CHECK(manager.undo());                       // ADD B -> removed
        CHECK(manager.findByPhone("0200") == nullptr);
        CHECK(!manager.undo());                      // ADD A is stale -> dropped
        CHECK(manager.undoEmpty());                  // stack is NOT stuck
        CHECK(manager.findByPhone("0109") != nullptr);   // A itself is untouched
        CHECK_EQ_INT(manager.size(), 1);
    }
    {
        ContactManager_GX manager;
        add(manager, "A", "0100", "a@x.com");
        add(manager, "B", "0200", "b@x.com");
        CHECK(manager.updateContact("0200", "B", "0209", "b@x.com"));
        // Top record (ADD B, 0200) is stale; the next one (ADD A) is valid.
        CHECK(manager.undo());
        CHECK(manager.findByPhone("0100") == nullptr);
        CHECK(manager.findByPhone("0209") != nullptr);
        CHECK(manager.undoEmpty());
    }
    {
        ContactManager_GX manager;                   // undo DELETE, phone reused
        add(manager, "A", "0100", "a@x.com");
        CHECK(manager.deleteContact("0100"));
        CHECK(add(manager, "C", "0100", "c@x.com"));
        CHECK(manager.undo());                       // ADD C
        CHECK(manager.findByPhone("0100") == nullptr);
        CHECK(manager.undo());                       // DELETE A -> comes back
        CHECK(manager.findByPhone("0100")->name == "A");
        CHECK(manager.undo());                       // ADD A
        CHECK(manager.empty());
    }
}

static void testTrimming() {
    section("trim: blanks around fields are ignored, blank-only fields are empty");
    ContactManager_GX manager;
    CHECK(!add(manager, "   ", "0100", "a@x.com"));
    CHECK(!add(manager, "Ali", "  \t ", "a@x.com"));
    CHECK(manager.empty());

    CHECK(add(manager, "  Ali Hassan  ", " 0100 ", "  a@x.com "));
    CHECK(manager.findByPhone("0100")->name == "Ali Hassan");
    CHECK(manager.findByPhone("0100")->email == "a@x.com");
    CHECK(manager.findByPhone("  0100\t") != nullptr);          // lookups trim too
    CHECK_EQ_INT(static_cast<int>(manager.searchByName("  ali hassan ").size()), 1);
    CHECK(!add(manager, "Other", "0100 ", "o@x.com"));          // same phone

    CHECK(manager.updateContact(" 0100 ", " Ali H ", " 0100", ""));
    CHECK(manager.findByPhone("0100")->name == "Ali H");
    CHECK(!manager.updateContact("0100", "Ali", "01|00", ""));   // pipe in new phone
    CHECK(!manager.updateContact("0100", "  ", "0100", ""));     // blank name
    CHECK(manager.deleteContact("  0100  "));
    CHECK(manager.empty());
}

static void testEmptyEmailRoundTrip() {
    section("file: empty email survives save + load");
    ContactManager_GX manager;
    add(manager, "No Mail", "0100", "");
    add(manager, "Has Mail", "0101", "h@x.com");
    CHECK(manager.saveToFile(kFile));
    ContactManager_GX again;
    CHECK(again.loadFromFile(kFile));
    CHECK_EQ_INT(again.size(), 2);
    CHECK(again.findByPhone("0100") != nullptr);
    CHECK(again.findByPhone("0100")->email.empty());
    CHECK_EQ_STR(shown(again), shown(manager));
    std::remove(kFile);
}

static void testUpdateKeepsHistoryPointerValid() {
    section("update: Recently Viewed still points at the live (renamed) contact");
    ContactManager_GX manager;
    add(manager, "Mona", "0102", "m@x.com");
    manager.searchByPhone("0102");
    CHECK_EQ_INT(manager.recentlyViewedSize(), 1);
    CHECK(manager.updateContact("0102", "Aya", "0150", "a@x.com"));
    CHECK_EQ_INT(manager.recentlyViewedSize(), 1);
    std::ostringstream history;
    manager.displayRecentlyViewed(history);
    CHECK_EQ_STR(history.str(), "Aya | 0150 | a@x.com\n");
    CHECK(manager.deleteContact("0150"));
    CHECK(manager.recentlyViewedEmpty());
}

static void testTrieSync() {
#ifdef GX_STUB_M4_TRIE
    section("trie sync: SKIPPED (Trie_GX is still a stub - remove GX_STUB_M4_TRIE)");
#else
    section("trie sync: add / delete / update / undo keep prefix search correct");
    ContactManager_GX manager;
    add(manager, "Ali Ibrahim", "0100", "a@x.com");
    add(manager, "Aliaa", "0101", "b@x.com");
    add(manager, "Aly Ahmed", "0102", "c@x.com");
    add(manager, "Mona", "0103", "m@x.com");
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Al").size()), 3);
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("al").size()), 3);   // case
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Ali").size()), 2);
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Zed").size()), 0);

    CHECK(manager.deleteContact("0101"));
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Ali").size()), 1);

    CHECK(manager.updateContact("0102", "Zed Ahmed", "0102", "c@x.com"));
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Al").size()), 1);
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Zed").size()), 1);

    CHECK(manager.undo());                           // undoes DELETE of Aliaa
    CHECK_EQ_INT(static_cast<int>(manager.searchByPrefix("Ali").size()), 2);
    checkInSync(manager, __LINE__);
#endif
}

int main() {
    // Keep Member 4's menu helpers referenced so -Wunused-function stays quiet.
    (void)&printMenu_GX;
    (void)&readInt_GX;

    std::cout << "=== Member 3 unit tests: ContactManager_GX ===\n";

    testAddValidationAndOrder();
    testAddSuccessMessage();
    testSearchTouchesHistory();
    testPrefixForwardsToTrie();
    testDelete();
    testUpdate();
    testUndo();
    testFiles();
    testClear();
    testUndoStaleRecords();
    testTrimming();
    testEmptyEmailRoundTrip();
    testUpdateKeepsHistoryPointerValid();
    testTrieSync();

    std::cout << "=== " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed";
    if (g_failures == 0) std::cout << "  --  ALL TESTS PASSED";
    std::cout << " ===\n";
    return g_failures == 0 ? 0 : 1;
}
