# Contact Manager — Data Structures Course Project (C++17)

Single-file console contact manager. Each contact is heap-allocated once and is
owned by the **doubly linked list**; the hash table, BST and trie are non-owning
indexes over the same nodes.

- Deadline: **7-12-2026**
- Submission: `ID1_ID2_ID3_ID4.zip` = one `.cpp` + report
- Compile flags: `g++ -std=c++17 -Wall -Wextra -g` → zero errors, zero warnings

## Repository layout

```
ContactManager_GX.cpp     <- THE submission file (merged, ready for the team)
member1/
  member1_snippet.cpp     <- the code to paste into the merged .cpp
  member1_demo.cpp        <- demo program for screenshots / walkthrough
  tests/test_member1.cpp  <- 210-assertion unit test main (not submitted)

Single-file console contact manager. Each contact is heap-allocated once and is
owned by the **doubly linked list**; the hash table, BST and trie are non-owning
indexes over the same nodes.

- Deadline: **7-12-2026**
- Submission: `ID1_ID2_ID3_ID4.zip` = one `.cpp` + report
- Compile flags: `g++ -std=c++17 -Wall -Wextra -g` → zero errors, zero warnings

## Repository layout

```
ContactManager_GX.cpp     <- THE submission file (merged, ready for the team)
member1/
  member1_snippet.cpp     <- the code to paste into the merged .cpp
  member1_demo.cpp        <- demo program for screenshots / walkthrough
  tests/test_member1.cpp  <- 210-assertion unit test main (not submitted)
  report_section.md       <- Member 1's part of the report
  INTEGRATION.md          <- merge order, contract notes, demo Q&A
member2/
  tests/test_member2.cpp  <- 101-assertion unit test main for hash + BST (not submitted)
  report_section.md       <- Member 2's part of the report
member3/
  tests/test_member3.cpp  <- unit tests for the manager, file I/O and undo (not submitted)
  report_section.md       <- Member 3's part of the report
member4/
  report_section.md       <- Member 4's part of the report
Makefile                  <- make app | test3 | san3 | test2 | san2 | test | san | demo
```

Quick start:

```bash
make app     # build + run the merged ContactManager_GX.cpp
make app-san # same file under AddressSanitizer / UBSan / LeakSanitizer
make test2   # Member 2 unit tests (hash + BST), zero warnings
make san2    # Member 2 tests under ASan / UBSan / LeakSanitizer
make test3   # Member 3 unit tests (manager, file I/O, undo)
make san3    # Member 3 tests under ASan / UBSan / LeakSanitizer
make test    # Member 1 unit tests (zero warnings)
make san     # Member 1 tests + demo under ASan / UBSan / LeakSanitizer
make demo    # prints sample A-Z list + recently viewed output
```

## Where each member writes

Everything is merged into `ContactManager_GX.cpp`, split into 8 marked sections:

| Section | Contents | Owner | State |
|---|---|---|---|
| 1 | `Contact_GX` + shared helpers | Member 1 | done |
| 2 | `DoublyLinkedList_GX` | Member 1 | done |
| 3 | `RecentlyViewed_GX` (bonus) | Member 1 | done |
| 4 | `HashTable_GX` | Member 2 | ✅ done |
| 5 | `BST_GX` | Member 2 | ✅ done |
| 6 | `Trie_GX` (bonus) | Member 4 | ✅ done |
| 7 | `ContactManager_GX` | Member 3 | done |
| 8 | `main()` + menu | Member 4 | ✅ done |

Remaining stubs: none. All eight sections are done and no `#define GX_STUB_... 1`
line is left in `ContactManager_GX.cpp`, so the program no longer prints the
"INTEGRATION BUILD" banner at startup. The convention is kept for the record:
an unfinished section carries a `#define GX_STUB_... 1` line, and **delete that
line when your section is done** — while any is defined the program prints the
banner, so nobody can submit a half-finished file by accident.

## Team status (task tracking)

| Owner | Deliverable | Status |
|---|---|---|
| **Member 1** | `Contact_GX`, `DoublyLinkedList_GX`, ownership, warnings, report (§2, §3, §4 of the report), integration | ✅ **done** — code, tests, demo, report section, integration guide |
| Member 1 | Merged single `.cpp` (sections 1–3 finished; sections 4–8 were compiling stubs at hand-off) | ✅ **done** in `ContactManager_GX.cpp` |
| **Member 2** | `HashTable_GX`, `BST_GX` + unit tests + report section | ✅ **done** — `member2/tests/test_member2.cpp`, `member2/report_section.md` (101 checks green, ASan clean) |
| **Member 3** | `ContactManager_GX`, save/load, undo + unit tests + report section | ✅ **done** — `member3/tests/test_member3.cpp`, `member3/report_section.md` |
| **Member 4** | `Trie_GX`, menu in `main()` + report section | ✅ **done** — sections 6 and 8 of `ContactManager_GX.cpp`, `member4/report_section.md` |
| Member 1 | `ID1_ID2_ID3_ID4.zip` packaging | ⏳ next — sections 6–8 are finished, so packaging is all that is left |

## Contract everyone codes against (do not change silently)

```cpp
struct Contact_GX { std::string name, phone, email; Contact_GX *prev, *next; };

class DoublyLinkedList_GX {          // Member 1 — SOLE OWNER of Contact_GX memory
  Contact_GX* insertSorted(Contact_GX* c);  // nullptr if null or already linked
  void remove(Contact_GX* c);               // O(1): unlink + delete
  void unlink(Contact_GX* c);               // O(1): unlink only (used by update)
  void displayAll(std::ostream& out = std::cout) const;
  int size() const;  bool empty() const;  void clear();
  Contact_GX* head() const;  Contact_GX* tail() const;  bool owns(const Contact_GX*) const;
};

class RecentlyViewed_GX {            // Member 1 (bonus) — last 5, non-owning
  static constexpr int CAPACITY = 5;
  void touch(Contact_GX* c);  void forget(Contact_GX* c);
  void display(std::ostream& out = std::cout) const;
  bool empty() const;  int size() const;  bool contains(const Contact_GX*) const;
};
```

Shared helpers exported by Member 1 for everyone to reuse instead of
re-implementing them: `toLower_GX(s)`, `contactLess_GX(a, b)`,
`printContact_GX(c, out)`.

## Project-wide rules

- Every class ends with `_GX` (group number goes where the `X` is).
- Names compare **case-insensitively** but are displayed as typed.
- Phone number is the unique ID: duplicate phones are rejected, duplicate names
  are allowed (A-Z ties broken by phone).
- File format: `name|phone|email`, one contact per line; `|` is rejected in input.
- Only `DoublyLinkedList_GX::remove()` / `clear()` / its destructor free
  contacts.
- Delete order in the manager: hash → BST → trie → recently-viewed `forget` →
  list `remove` (last, because it frees).
