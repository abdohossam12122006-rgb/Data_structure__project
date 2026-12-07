# Member 3 — Report Section (paste into the group report)

## 1. What the manager owns

`ContactManager_GX` is the only object the menu talks to. It owns the four
structures and is responsible for keeping them in sync:

| Member | Role | Owns the `Contact_GX`? |
|---|---|---|
| `DoublyLinkedList_GX` | A–Z order | **Yes. The only owner.** |
| `HashTable_GX` | exact phone lookup | No, stores `Contact_GX*` |
| `BST_GX` | exact name lookup | No, stores `Contact_GX*` |
| `Trie_GX` | name-prefix lookup | No, stores `Contact_GX*` |
| `RecentlyViewed_GX` | last 5 views | No, stores `Contact_GX*` |

`addContact` allocates the node **once** (`new Contact_GX`). Every later
operation passes that same pointer into the indexes. `deleteContact` removes
the pointer from the indexes first and only then calls `list_.remove`, which
is the one place the node is freed.

```
addContact
  validate  ->  reject duplicate phone  ->  new Contact_GX
  -> list.insertSorted  ->  hash.insert  ->  bst.insert  ->  trie.insert
```

## 2. Time complexity

`n` is the number of contacts. `L` is the length of a name. "Average" for the
BST means the tree is balanced; a sorted sequence of names makes it a chain
and the BST part degrades to O(n). That limit belongs to Member 2's BST and
is inherited by every manager call that touches it.

| Operation | What dominates | Time |
|---|---|---|
| `addContact` | walking the sorted list to find the A–Z slot. Hash is O(1) average, BST is O(log n) average, Trie is O(L). | **O(n)** |
| `deleteContact` | BST remove O(log n) average + Trie remove O(L). Hash erase and list unlink are O(1). Recently Viewed is O(1) because it holds at most 5 entries. | **O(log n + L)** average |
| `updateContact` | same as a delete from the indexes plus an `insertSorted` is **not** the whole story: the list unlink is O(1), then `insertSorted` walks the list again. | **O(n)** worst for the re-sort, **O(log n + L)** average if the list walk is counted as the brief states for update. See the note under the table. |
| `searchByPhone` | one hash lookup | O(1) average, O(n) worst (collisions) |
| `searchByName` | one BST walk | O(log n) average, O(n) worst |
| `searchByPrefix` | Trie walk | O(L + length of the matches) once the Trie is implemented |
| `saveToFile` | one pass over the list | **O(n)** |
| `loadFromFile` | `clear` is O(n), then every kept line calls `addContact` | **O(n · cost of add) = O(n²)** |
| `undo` push / pop | stack of strings | **O(1)**; the undone add or delete then costs whatever that operation costs |
| `displayAll` | list walk | O(n) |

Note on `updateContact`. The brief asks us to document update as
**O(log n + L) average**, because the interesting index work is the BST and
the Trie, and the list unlink is O(1). Re-inserting into the sorted list is
still a walk, so a fully honest bound for the whole function is **O(n)** from
`insertSorted`, with the BST + Trie work cheaper than that on average. Both
numbers are worth saying out loud in the demo: the brief's figure is the
index cost, the list re-sort is the same O(n) walk as `addContact`.

Space stays **O(n)**: one heap node per contact, plus a pointer in the hash
table, a pointer in one BST node, and (once the Trie exists) characters of
the name. The undo stack stores a copy of the three strings per recorded
action, so a long session adds O(number of undo records) extra strings, not
extra contacts.

## 3. `addContact`

1. Reject an empty name, an empty phone, or a `'|'` in any field. The pipe
   rule is what makes `name|phone|email` unambiguous on disk.
2. Reject the phone if `hash_.find` already returns a contact. This happens
   **before** `new`, so a duplicate does not allocate and does not touch the
   list, the BST or the Trie.
3. `new Contact_GX` once.
4. `list_.insertSorted`. If the list refuses the pointer, the node was never
   linked, so it is `delete`d here. That is the only `delete` outside the
   list, and it only runs for a node the list does not own.
5. `hash_.insert`, `bst_.insert`, `trie_.insert`.
6. Unless `silent` is true, print
   `[Success] Contact '<name>' added.` and push an ADD record.

`loadFromFile` and the "undo a delete" path call `addContact(..., silent = true)`.
Silent means no message and no new undo record.

## 4. `deleteContact`

Order is the whole bug fix. The indexes and Recently Viewed hold raw
pointers, so they must drop the pointer **before** the node is freed:

1. `hash_.erase(phone)`
2. `bst_.remove(c)` — BST nodes only, never the contact
3. `trie_.remove(c)`
4. `recent_.forget(c)` — otherwise the history dangles
5. copy `name` / `phone` / `email` into the undo record
6. `list_.remove(c)` — this is the `delete`

A missing phone returns false and pushes nothing.

## 5. `updateContact`

The node keeps its address. That is why update unlinks instead of
delete-and-allocate: Recently Viewed and any other holder of the pointer
stay valid, and we do not free memory we are about to reuse.

1. Reject a bad new name / phone / email, or an unknown old phone, before
   anything is unlinked.
2. Remember the old fields.
3. Erase the hash entry, the BST entry and the Trie entry **while the name
   is still the old name** (both trees are keyed by the name).
4. `list_.unlink` — O(1), the node stays alive.
5. Write the new fields.
6. If `hash_.find(newPhone)` hits a *different* contact, write the old fields
   back, `insertSorted` + re-index, and return false. The book is unchanged.
7. Otherwise `insertSorted` (the A–Z slot may have moved) and re-insert into
   the hash, the BST and the Trie.

Changing the phone to the contact's own current phone is allowed: the old
entry was erased in step 3, so the phone is free. Update is not pushed onto
the undo stack. The brief only defines ADD and DELETE.

## 6. File persistence

Format, one contact per line, already in A–Z order because we walk the list:

```
name|phone|email
```

- `saveToFile` returns false if the file cannot be opened.
- `loadFromFile` on a **missing** file returns false and does not throw and
  does not clear memory. Startup can call it on the first run.
- When the file **does** open, `clear()` runs first, then each line is parsed.
  A line is kept only when it contains exactly two `'|'` characters and
  `addContact(..., silent)` accepts it. Empty lines, too few fields, extra
  pipes, empty name or phone, and a repeated phone are skipped. A Windows
  `\r` at the end of a line is stripped.
- Because rebuild goes through `addContact`, the list, the hash, the BST and
  the Trie are filled by the same path as a manual add. There is no second
  loader that could forget an index.

## 7. Undo (bonus)

`std::stack<UndoAction_GX>`. Each record is `{ Add or Delete, name, phone, email }`.

The record stores **copies of the strings, not a `Contact_GX*`**. After a
delete the node is gone, so a pointer would be a dangling pointer. Undo of a
delete has to `new` a fresh node from the saved fields.

| User action | Stack | What `undo()` does |
|---|---|---|
| successful `addContact` (not silent) | push ADD | `deleteContact(phone)` |
| successful `deleteContact` | push DELETE | `addContact(saved fields, silent)` |
| `undo()` itself | pop only | does **not** push the reverse action |

`suppressUndo_` is set for the duration of `undo()` so the inner add/delete
does not push. If the inner call fails (the phone was changed by a later
update, or the phone was taken again), the record is pushed back and `undo`
returns false. An empty stack returns false.

## 8. Edge cases covered by `member3/tests/test_member3.cpp`

- Empty name, empty phone, `'|'` in any field, duplicate phone.
- Two contacts with the same name, different phones; delete only one.
- Delete of a missing phone; delete of the last contact.
- Update that changes the name (list is re-sorted, old name is gone from the BST).
- Update that changes the phone; update onto a phone that already exists (rollback).
- Search by phone / name records Recently Viewed; delete forgets that entry.
- Undo on an empty stack; undo add; undo delete restores the saved copy; a
  second undo does not grow the stack.
- Missing file does not crash and does not wipe contacts already in memory.
- Save is A–Z. Load of an empty file clears. Load skips a corrupt line, a
  `\r\n` line, and a duplicate phone, and it does not fill the undo stack.
- `clear()` drops contacts, history and undo, and is safe to call twice.

## 9. Demo answers

- **Why does only the list delete the contact?** One owner. The hash, BST,
  Trie and history are indexes. Two owners means a double free.
- **Why remove from the indexes before `list_.remove`?** Those structures
  hold the raw pointer. Free first, and any of them dangles.
- **Why does update re-insert into the list?** The A–Z position depends on
  the name and the phone. After either changes, the old slot is wrong.
  Unlink keeps the same address; `insertSorted` picks the new slot.
- **Why does undo store a copy?** The deleted node does not exist anymore.
- **Why is `addContact` O(n)?** The hash, BST and Trie are all cheaper than
  walking the sorted list.
