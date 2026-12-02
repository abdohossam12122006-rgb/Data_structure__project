# Member 1 — Report Section (paste into the group report)

## 1. Foundation: the `Contact_GX` node and the ownership model

Every contact is allocated exactly once on the heap by `ContactManager_GX`, and
from that moment the **doubly linked list is its only owner**. The hash table,
BST, trie and recently-viewed history store non-owning `Contact_GX*` pointers.

```
ContactManager_GX::addContact
        new Contact_GX(...)          <-- the single allocation
                |
        DoublyLinkedList_GX          <-- the single owner (only place with delete)
        /      |       |      \
   HashTable  BST    Trie  RecentlyViewed      (indexes: pointers only)
```

Consequences that made the rest of the project simple:

- **Cleanup is trivial:** `DoublyLinkedList_GX::~DoublyLinkedList_GX()` frees
  every node once; the other structures just forget their pointers.
- **No double frees:** no other class contains `delete contact`.
- **No dangling pointers after a delete,** provided the delete order is
  indexes → history → list (list last, because it frees).

This is documented at the top of the snippet so nobody accidentally adds a
second `delete`.

## 2. `DoublyLinkedList_GX`

A classic doubly linked list with `head_`, `tail_` and `size_`.

### 2.1 `insertSorted(Contact_GX* c)` — O(n)

1. Reject `nullptr` and reject a node that is already linked (prevents a node
   appearing twice, which would corrupt the list into a cycle).
2. Walk forward while `contactLess_GX(cur, c)` is true — the current node must
   stay before the new one.
3. Splice in at head, middle or tail depending on where the walk stopped.

The order is **name lower-cased ascending, ties broken by phone ascending**,
e.g. `Ahmed < ali < Bilal < bilal`, and two contacts both named "Ali" are
ordered by phone. Names are displayed exactly as typed, only the comparison
lower-cases.

### 2.2 `remove(Contact_GX* c)` — O(1)

`unlink(c)` then `delete c`. Because we are handed the node itself, no search is
needed: unlinking is four pointer writes (`prev->next`, `next->prev`,
`head_`/`tail_` adjustments).

### 2.3 `unlink(Contact_GX* c)` — O(1)

Same pointer surgery, **without** the `delete`. This exists for
`ContactManager_GX::updateContact`: the manager detaches the node, edits
`name`/`phone`/`email` in place and re-inserts the *same* node so the list is
still A-Z sorted. Deleting and re-allocating would invalidate every pointer held
by the other structures.

### 2.4 `displayAll()` — O(n)

Prints one line per contact in exactly the required format:

```
Ali Ibrahim | 01000000001 | ali@mail.com
```

The header `=== All Contacts (A-Z) ===` and the empty-state message belong to
the menu layer (Member 4), so `displayAll()` prints nothing at all for an empty
list — that keeps the data layer reusable and testable.

### 2.5 `clear()` and the destructor — O(n)

Iterate with a saved `next` pointer, `delete` each node, then reset `head_`,
`tail_`, `size_`. `clear()` is idempotent, so calling it twice (e.g. on load and
again at exit) is safe.

### 2.6 Safety guards (code quality)

| Guard | Why |
|---|---|
| deleted copy constructor / assignment | a copied list would mean two owners → double free |
| `insertSorted` rejects an already-linked node | no cycles, no duplicated node |
| `remove`/`unlink` ignore foreign or null pointers | the list never frees memory it does not own |
| `owns()` | used by tests and by the manager to assert sync |

## 3. Complexity summary

| Operation | Time | Space |
|---|---|---|
| `insertSorted` | O(n) — walk to position | O(1) extra |
| `remove` | O(1) — node pointer given | O(1) |
| `unlink` | O(1) | O(1) |
| `displayAll` | O(n) | O(1) |
| `size` / `empty` | O(1) | O(1) |
| `clear` / destructor | O(n) | O(1) |
| `owns` (debug) | O(n) | O(1) |
| **RecentlyViewed `touch`** | **O(1)** — history capped at 5 | O(5) = O(1) |
| RecentlyViewed `forget` | O(1) — at most 5 nodes to scan | O(1) |
| RecentlyViewed `display` | O(1) — at most 5 lines | O(1) |

Total memory for n contacts: `n * sizeof(Contact_GX)` + three pointer fields per
node, plus `O(1)` for the list and history headers.

## 4. Bonus: `RecentlyViewed_GX`

A second, tiny doubly linked list whose nodes hold **non-owning**
`Contact_GX*` values — so there are two different node types in the project and
the history nodes are the only ones that are `delete`d by this class.

- `touch(c)`: if `c` is already in the history it is **moved to the front**
  (unlink + push-front, no allocation); otherwise a new history node is pushed
  to the front and, if the length exceeds 5, the oldest (tail) is dropped.
- `forget(c)`: removes `c` from the history. `ContactManager_GX` calls this
  **before** `list_.remove(c)`, which is what prevents a use-after-free when a
  viewed contact is deleted.
- `display()`: most recent first, same `Name | Phone | Email` line format.
- Capacity is a compile-time constant `CAPACITY = 5`, which is also the reason
  every operation is O(1).

## 5. Testing performed (Member 1)

`member1/tests/test_member1.cpp` — 210 assertions, all passing, run both as a
normal build and under **AddressSanitizer + UndefinedBehaviorSanitizer +
LeakSanitizer** (`make test`, `make san`). No warnings with
`-Wall -Wextra -Wpedantic`.

Cases covered:

| Case | Result |
|---|---|
| empty list: display prints nothing, `head`/`tail` null, size 0 | pass |
| `remove(nullptr)`, `unlink(nullptr)` on empty list | pass (no crash) |
| inserting the same node twice | rejected, size unchanged |
| `remove` on a node the list does not own | ignored, no free |
| insert at head / middle / tail | correct order both directions |
| A-Z order with mixed capitalisation | `Ahmed < ali < Bilal < bilal` |
| duplicate names | allowed, ordered by phone |
| delete head / middle / tail / only node | correct, `prev`/`next` consistent |
| `unlink` then rename then re-insert | lands in the new sorted position |
| `clear()` twice | safe, idempotent |
| history cap of 5 with 7 views | oldest 2 dropped |
| re-viewing a contact | moved to front, no allocation |
| `forget` twice / `forget(nullptr)` | safe |
| 200 inserts + delete every 3rd | list valid forward and backward, no leaks |
| no contact still referenced by history after deletion | verified via `owns()` |

Suggested report screenshot / demo: `make demo` (Member 1's demo program).

## 6. What I would do differently / honest limitations

- `insertSorted` is O(n) because the position must be found by walking. Keeping
  a balanced tree as the "sorted view" would give O(log n) inserts, but the
  brief mandates the list as the display structure, so O(n) is the documented
  cost of Add.
- `contactLess_GX` lower-cases both names on every comparison, so a single
  `insertSorted` does O(n) temporary string allocations. It is simple and
  obviously correct; caching a lower-cased key inside `Contact_GX` would remove
  that cost if performance were ever a concern.
- The list is not thread-safe, which is fine for this single-threaded console
  application.
