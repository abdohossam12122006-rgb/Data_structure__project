# Member 2 — Report Section (paste into the group report)

## 1. The two indexes

Member 1's doubly linked list owns every `Contact_GX`. Member 2 adds two
*indexes* over the same heap nodes:

- **`HashTable_GX`** — `std::unordered_map<std::string, Contact_GX*>` keyed by
  the phone number, for exact lookup by phone.
- **`BST_GX`** — a binary search tree keyed by the **lower-cased name**, for
  exact lookup by name. Each BST node holds a `std::vector<Contact_GX*>` so
  several contacts can share one name.

Both store **non-owning pointers**. They never call `delete` on a `Contact_GX`;
`DoublyLinkedList_GX` remains the only owner. The BST frees only its own nodes,
in a **post-order** destructor.

```
                DoublyLinkedList_GX  (owner)
                  ^     ^      ^
        HashTable_GX   BST_GX   Trie_GX      (indexes: pointers only)
          phone         name      prefix
```

## 2. `HashTable_GX` — exact lookup by phone

| Operation | Implementation | Time |
|---|---|---|
| `insert(c)` | `table_.insert({c->phone, c})`; returns `second` | O(1) avg / O(n) worst |
| `find(phone)` | `table_.find(phone)` | O(1) avg / O(n) worst |
| `erase(phone)` | `table_.erase(phone)` | O(1) avg / O(n) worst |
| `size` / `empty` | map size | O(1) |
| `clear` | `table_.clear()` | O(n) |

Design notes:

- **Duplicate phone rejection** is the hash table's job: `insert` returns
  `false` when the key already exists, and the manager turns that into
  `[Error] Phone number already exists` *before* allocating anything, so no
  structure is ever half-updated.
- `insert` also rejects `nullptr` and an empty phone, so a malformed contact can
  never become the key of a broken entry.
- `erase` removes the **index entry only**; the contact stays alive because the
  list owns it. The test suite reads the contact's fields after `erase` to prove
  there is no use-after-free.
- No case folding is needed here: phones are digits and are the unique ID.
- Worst case O(n) happens when many phones collide in the same bucket; with
  `std::unordered_map` and 11-digit phone strings the average case is what we
  actually observe.

## 3. `BST_GX` — exact lookup by name

### 3.1 Insert — O(log n) average

1. Key = `toLower_GX(name)` (shared helper from Member 1), so `Ali`, `ALI` and
   `ali` are the same name.
2. Walk left/right like a classic BST.
3. If the key is **new**, create one node and link it as a leaf.
4. If the key **already exists**, append the contact to that node's vector,
   inserted in **phone order** so the output is deterministic (the same tie-break
   rule as the A-Z list). A second node is never created for the same name.

### 3.2 `findByName(name)` — O(log n) average

Lower-case the query, walk to the node, return a **copy** of its vector (the
caller cannot corrupt our storage). Missing name → empty vector, so the menu
prints `[Not Found]` without a special case.

### 3.3 `remove(contact)` — all three cases

The contact is identified by **pointer**, not by name, otherwise "delete Ali
(0100)" could delete the wrong Ali.

1. Descend by the lower-cased name.
2. Erase that pointer from the node's vector. If the vector still has contacts,
   **keep the node** — this is the "two contacts with the same name, delete one"
   case.
3. If the vector becomes empty, the node must go, and the three classic cases
   apply:
   - **no children** → unlink and delete;
   - **one child** → splice the child into the parent's link;
   - **two children** → find the in-order successor (left-most node of the right
     subtree), move its key **and** its contact vector into the node being
     removed, then delete the successor node (which by construction has no left
     child). Contact pointers are moved, never duplicated, so ownership stays
     with the list.

### 3.4 Destructor / `clear()` — post-order, O(n)

`destroyRec` frees the left subtree, then the right, then the node itself.
Contacts are untouched: a leak-free run under ASan proves it.

### 3.5 Honest worst case — O(n)

The tree is **not** balanced. If contacts arrive in sorted name order the tree
degenerates into a chain and `insert` / `find` / `remove` become O(n). The brief
asks for a plain BST, so we document it instead of hiding it: the test
`bst: sorted input degenerates into a chain` inserts 50 sorted names and verifies
that correctness (in-order traversal, removal, cleanup) still holds in the worst
shape. A red-black/AVL tree would give O(log n) worst case but changes the
required data structure.

Space: `O(n)` BST nodes, and `O(number of distinct names)` vectors.

## 4. Complexity summary

| Operation | Average | Worst case | Why |
|---|---|---|---|
| Hash insert / find / erase | O(1) | O(n) | bucket collisions |
| BST insert | O(log n) | O(n) | sorted input → chain |
| BST `findByName` | O(log n) | O(n) | same |
| BST `remove` | O(log n) | O(n) | same, plus a vector erase |
| BST `clear` / destructor | O(n) | O(n) | post-order visit |
| BST in-order dump (`collectAll`) | O(n) | O(n) | used by tests |

Overall `addContact` stays **O(n)**: the sorted list insert dominates, the hash
is O(1) and the BST is O(log n) average.

## 5. Testing performed (Member 2)

`member2/tests/test_member2.cpp` — **101 assertions, all passing**, in a normal
build and under **AddressSanitizer + UndefinedBehaviorSanitizer +
LeakSanitizer** (`make test2`, `make san2`). Zero warnings with
`-Wall -Wextra -Wpedantic`. The test file `#include`s the merged
`ContactManager_GX.cpp` with `-DGX_NO_APP_MAIN`, so it tests the *real* code
that ships, not a copy.

| Case | Result |
|---|---|
| hash insert / find hit, find miss, find `""` | pass |
| duplicate phone rejected, original entry kept | pass |
| `insert(nullptr)`, contact with empty phone | pass (rejected) |
| hash erase existing / already-erased / `""` | pass |
| contact still readable after `erase` (no free by the index) | pass |
| BST insert / exact find | pass |
| case-insensitive find (`ALI IBRAHIM` → `Ali Ibrahim`) | pass |
| prefix is *not* an exact match (`"Ali"` ≠ `"Ali Ibrahim"`) | pass |
| absent name, empty name | pass (empty result) |
| two/three contacts with the same name → **one** BST node, phone order | pass |
| delete one of several same-name contacts → node kept | pass |
| delete the last same-name contact → node deleted | pass |
| delete leaf / one child / two children / root with two children | pass |
| inserting names in sorted order (degenerate chain) then removing half | pass |
| in-order traversal comes out A-Z | pass |
| `nullptr` / empty name ignored by `insert` and `remove` | pass |

Run it with:

```bash
make test2     # normal build
make san2      # AddressSanitizer + UBSan + LeakSanitizer
```

## 6. What I would improve

- Balance the BST (AVL / red-black) to make the O(log n) a guarantee rather
  than an average; the current trade-off is simplicity and matching the brief.
- The BST node's vector is kept sorted by phone with an insertion loop, which is
  O(k) for k same-name contacts. A `std::set` with a pointer comparator would
  make it O(log k) — irrelevant unless many contacts share one name.
- `collectAll` exists only for tests/report evidence; it is not used by the menu.
