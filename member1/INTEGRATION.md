# Member 1 — Integration Guide (Integration Lead)

> **Status: the merge is done and all eight sections are finished.** The merged
> submission file is `ContactManager_GX.cpp` in the repo root: sections 1–3 are
> Member 1's, 4–5 Member 2's, 7 Member 3's, and 6 (`Trie_GX`) and 8 (`main()` +
> menu) were filled in by Member 4, who also added `member4/report_section.md`.
> No stub is left in the file. The team now edits that one file; the "Merging
> order" section below is kept for the record / in case a snippet has to be
> re-merged from scratch.

This folder is Member 1's deliverable. Everything the submission needs is inside
`member1_snippet.cpp`, between the markers:

```
// ===== BEGIN MEMBER 1 SNIPPET =====
...
// ===== END MEMBER 1 SNIPPET ======
```

The file also carries its own `#include`s so it compiles and unit-tests on its
own; during integration you keep **one** copy of the includes at the top of the
merged `.cpp` and delete the duplicate ones inside the snippet (or simply leave
this file's include block where it is, at the top, if Member 1's part is pasted
first — it is first in the agreed order anyway).

## 1. What Member 1 delivers

| Item | Where | Notes |
|---|---|---|
| `Contact_GX` struct | snippet | fields exactly as in the contract + deleted copy ctor |
| `toLower_GX`, `contactLess_GX`, `printContact_GX` | snippet | shared helpers for M2/M4 (case-insensitive compare, A-Z order, display line) |
| `DoublyLinkedList_GX` | snippet | `insertSorted`, `remove`, `unlink`, `displayAll`, `size`, `clear`, dtor |
| `RecentlyViewed_GX` (bonus) | snippet | cap of 5, move-to-front, `forget` on delete |
| Unit test main | `tests/test_member1.cpp` | 210 checks, not submitted |
| Demo program | `member1_demo.cpp` | for screenshots / demo, not submitted |
| Report section | `report_section.md` | paste into the report |
| Merge + packaging steps | this file | |

## 2. Merging order (from the brief)

Concatenate the snippets into `ContactManager_GX.cpp` (single submission file) in
this order, keeping the includes at the very top exactly once:

```
includes  ->  Contact  ->  DoublyLinkedList  ->  HashTable  ->  BST
          ->  Trie  ->  ContactManager  ->  main
```

Practical merge recipe:

1. `cp member1/member1_snippet.cpp ContactManager_GX.cpp`
2. Delete the `BEGIN/END MEMBER 1 SNIPPET` comment lines.
3. Paste Member 2's `HashTable_GX` + `BST_GX` after `printContact_GX`.
4. Paste Member 4's `Trie_GX` after the BST.
5. Paste Member 3's `ContactManager_GX` after the Trie.
6. Paste Member 4's `main()` last.
7. Fix the duplicate helpers: only Member 1's `toLower_GX` / `contactLess_GX` /
   `printContact_GX` stay; delete identical copies that arrived with the other
   snippets (grep for `toLower`).
8. Compile:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g ContactManager_GX.cpp -o ContactManager
```

Zero errors, **zero warnings** (`-Wpedantic` is extra self-discipline; the brief
requires `-Wall -Wextra`).

## 3. Contract points other members must respect

- **Ownership.** `DoublyLinkedList_GX::remove()` is the *only* `delete` of a
  `Contact_GX`. Nobody else deletes contacts. `unlink()` detaches without
  freeing, and is what `updateContact` uses.
- **Where the contact is allocated.** `ContactManager_GX::addContact` does
  `Contact_GX* c = new Contact_GX(name, phone, email);` then
  `if (!list_.insertSorted(c)) { delete c; return false; }` — the manager is the
  allocator, the list is the owner. Never allocate a second node for the same
  phone.
- **Duplicate phone** is rejected by `HashTable_GX::insert` returning `false`
  (that check must happen *before* the list insert so nothing is half-added).
- **`insertSorted` returns `nullptr`** when the pointer is null or already
  linked. Use that as a guard, not as a normal failure path.
- **Delete order** (Member 3): `hash.erase(phone)` → `bst.remove(c)` →
  `trie.remove(c)` → `recent_.forget(c)` → `list_.remove(c)` (last: it frees).
- **Update order** (Member 3): unlink from hash/BST/Trie →
  `list_.unlink(c)` → edit fields → check the new phone is free (roll back on
  failure) → `list_.insertSorted(c)` → re-insert into hash/BST/Trie.
- **Touching history**: call `recent_.touch(c)` on every successful
  `searchByPhone` / `searchByName` / `searchByPrefix` hit, and in the
  Recently Viewed menu option use `recent_.display()`.
- **Comparison rule** everywhere: lower-cased name, then phone as tie-break.
  Use `contactLess_GX` / `toLower_GX` instead of re-writing it.

## 4. Menu glue Member 1 owns (Member 4 calls it)

Member 4's `main()` only needs:

```cpp
std::cout << "=== All Contacts (A-Z) ===\n";
if (manager.isEmpty()) std::cout << "[Empty] No contacts yet.\n";
else                   manager.displayAll();          // -> list_.displayAll()

std::cout << "\n=== Recently Viewed (last 5) ===\n";
if (manager.recentlyViewedEmpty()) std::cout << "[Empty] Nothing viewed yet.\n";
else                              manager.displayRecentlyViewed();
```

so the empty-state text stays in the menu layer and the data layer stays clean.

## 5. Before you submit (Member 1 checklist)

- [ ] Single `.cpp` compiles with `-Wall -Wextra` and prints **no warnings**.
- [ ] `make san` equivalent on the final file:
      `g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined ContactManager_GX.cpp -o cm && ./cm`
      → no `ERROR: LeakSanitizer`, no `heap-use-after-free` (Valgrind alternative:
      `valgrind --leak-check=full --error-exitcode=1 ./cm`).
- [ ] Deleting a contact that is in Recently Viewed leaves no dangling pointer
      (`forget` called before `remove`).
- [ ] Delete every contact, then quit: exit code 0, nothing leaked.
- [ ] Load → save round trip: file bytes unchanged for a clean file.
- [ ] Zip `ID1_ID2_ID3_ID4.zip` = `ContactManager_GX.cpp` + `report.pdf`
      (fill the real IDs!). Do not ship `build/`, `tests/`, `.git`.
- [ ] Demo rehearsal: be able to trace Add (list → hash → BST → Trie) and Delete
      (hash → BST → Trie → history → list-deletes) out loud.

## 6. Answers Member 1 must have ready at the demo

- **Why does only the list delete memory?** One owner per allocation avoids
  double frees and dangling pointers; the other structures are pure indexes.
- **Why does `update` unlink instead of delete?** The node keeps its address, so
  after editing the fields we re-insert the *same* node into the re-sorted list —
  no reallocation, no stale pointers.
- **What happens if the same contact is inserted twice?** `insertSorted` detects
  it (`isLinked_GX`) and returns `nullptr`; nothing is corrupted.
- **Why is `remove` O(1) but `insertSorted` O(n)?** We already hold the node
  pointer, so unlinking is two pointer writes; inserting needs a walk to find
  the A-Z position.
- **Why is Recently Viewed O(1) if it is a list?** It is capped at 5, so the
  "search" inside it is a constant 5 steps.
