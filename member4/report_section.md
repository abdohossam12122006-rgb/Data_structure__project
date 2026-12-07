### 1.1 `insert(Contact_GX* c)` — O(L)

1. Convert `c->name` to lower case using `toLower_GX`, so `"Ali"` and `"ALI"` follow the exact same character path while preserving original capitalization for display.
2. Walk character-by-character from `root_`, allocating child nodes on demand (`std::unordered_map<char, Node_GX*>`).
3. Append `c` to the terminal node's `contacts` vector (ignoring duplicates of the same pointer).

### 1.2 `remove(Contact_GX* c)` — O(L) with Empty-Branch Pruning

1. Recurse down the characters of `toLower_GX(c->name)` to the terminal node and erase `c` from its `contacts` vector.
2. On the way back up the recursion stack, delete any child node whose `contacts` vector and `children` map are both empty (`isNodeEmpty_GX`). This guarantees deleted names leave no dead branches in memory.

### 1.3 `startsWith(const std::string& prefix)` — O(L + total length of returned results)

1. Reject empty prefixes and walk `L = prefix.size()` steps down `toLower_GX(prefix)`. If any character is missing, return an empty vector immediately.
2. Perform a depth-first traversal (`collectRec_GX`) of the subtree below the prefix node to collect all matching `Contact_GX*` pointers.
3. Order results deterministically with `contactLess_GX` (case-insensitive name A–Z, then phone ascending) so prefix matches appear in the same sorted order as `displayAll()`.

### 1.4 Destructor / `clear()` — O(total characters)

Recursively frees all Trie nodes (`destroySubtree_GX`) without touching any `Contact_GX` objects.

## 2. Complexity Summary (Member 4)

| Operation | Time Complexity | Space Complexity | Notes |
|---|---|---|---|
| `Trie_GX::insert` | **O(L)** | O(L) worst per new name | `L` = length of contact name |
| `Trie_GX::remove` | **O(L)** | O(1) extra | Prunes empty nodes bottom-up |
| `Trie_GX::startsWith` | **O(L + M)** | O(K) for output vector | `L` = prefix length, `M` = total characters in matched subtree/results, `K` = number of matches |
| `Trie_GX::clear` / dtor | **O(C)** | O(H) recursion stack | `C` = total Trie nodes (`O(total characters in all names)`), `H` = max name length |
| Menu input validation | **O(1)** per prompt | O(1) | `cin.clear()` + `cin.ignore()` recovers immediately on bad input |

## 3. Menu, UI & Input Validation (`main()`)

- **Single Menu Constants Table (`GX_MENU_ITEMS`):** All menu labels live in one constant array so option wording or order can be updated in one place.
- **Exact Output Formatting:** Matches the required status tags (`[Success]`, `[Error]`, `[Not Found]`, `[Deleted]`, `[Empty]`) and section headers (`=== All Contacts (A-Z) ===`, `--- Match for '<query>' ---`, `=== Recently Viewed (last 5) ===`).
- **Robust Input Handling:**
  - `readInt_GX()` validates numeric menu selections and recovers via `std::cin.clear()` and `std::cin.ignore(10000, '\n')` when letters or symbols are entered, preventing infinite input loops.
  - `readLine_GX()` uses `std::getline` so multi-word names (e.g., `"Saleh ElSaleh"`) and prefixes with spaces are read intact.
  - Empty required fields and any input containing the file delimiter `'|'` are rejected with clear `[Error]` messages before touching the manager.
  - Automatically loads `contacts.txt` on startup (safely ignoring a missing file on first run) and saves on exit (`0. Save and Exit`).

## 4. Test Log (Inputs, Expected Output, Actual Output)

| # | Test Case | Input | Expected Output | Actual Output | Status |
|---|---|---|---|---|---|
| 1 | Startup with no `contacts.txt` | Launch program on clean folder | Displays `=== All Contacts (A-Z) ===` and `[Empty] No contacts yet.` without crashing | Displayed header + `[Empty] No contacts yet.` | Pass |
| 2 | Non-numeric menu choice | Type `abc` at `Enter choice:` | Prints `[Error] Please enter a number:` and re-prompts cleanly (no infinite loop) | Printed error and waited for valid integer | Pass |
| 3 | Out-of-range menu choice | Type `99` at `Enter choice:` | Prints `[Error] Invalid choice.` and returns to menu | Printed `[Error] Invalid choice.` | Pass |
| 4 | Add contacts (with spaces) | Choice `1` -> `"Ali Ibrahim"`, `"0500-0101"`, `"ali@mail.com"`; add `"Aliaa"`, `"Aly Ahmed"`, `"Mona Adel"` | Prints `[Success] Contact '<name>' added.` for each | Printed `[Success]` for all 4 contacts | Pass |
| 5 | Reject duplicate phone & pipe `\|` | Choice `1` -> duplicate `"0500-0101"`; also test `"Bad\|Name"` | Rejects with `[Error]` and keeps original contact untouched | Rejected both with `[Error]` messages | Pass |
| 6 | Prefix search (case-insensitive) | Choice `4` -> `"Al"` and `"al"` | Prints `--- Match for 'Al' ---` followed by `Ali Ibrahim`, `Aliaa`, and `Aly Ahmed` in A–Z order | Returned all 3 matches in A–Z order | Pass |
| 7 | Prefix equal to full name | Choice `4` -> `"Aliaa"` | Returns exact full-name match `Aliaa` | Returned `Aliaa` | Pass |
| 8 | Prefix matching nothing | Choice `4` -> `"Zzz"` | Prints `[Not Found] No match for 'Zzz'` | Printed `[Not Found] No match for 'Zzz'` | Pass |
| 9 | Delete contact then re-search prefix | Choice `6` -> delete `"Aliaa"`'s phone, then Choice `4` -> `"Al"` | Prints `[Deleted] Removed contact 'Aliaa'.`; subsequent `"Al"` search returns only `Ali Ibrahim` and `Aly Ahmed` | Deleted cleanly; `"Al"` returned only 2 matches | Pass |
| 10 | Save on exit & reload on restart | Choice `0` (Save and Exit), then restart app | Writes sorted contacts to `contacts.txt` and reloads all structures cleanly at next startup | Reloaded all remaining contacts in A–Z order | Pass |

## 5. Demo Walkthrough Notes (Member 4)

- **Why does `Trie_GX` prune empty nodes on `remove()`?** Without pruning, repeatedly adding and deleting unique names would leave unused character nodes allocated until program exit.
- **Why does `Trie_GX` store `Contact_GX*` instead of copying `Contact_GX`?** `DoublyLinkedList_GX` is the single owner of all `Contact_GX` heap memory; sharing pointers keeps memory `O(n)` and prevents double-free bugs.
- **How does `addContact` flow end-to-end?** `main()` validates non-empty/no-`|` input -> `ContactManager_GX::addContact` checks `HashTable_GX` for duplicate phone -> allocates `new Contact_GX` once -> inserts into `DoublyLinkedList_GX` (sorted A–Z), `HashTable_GX` (by phone), `BST_GX` (by lower-cased name), and `Trie_GX` (character-by-character path).
