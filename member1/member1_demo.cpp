// ============================================================================
//  MEMBER 1  -  demo program (for the demo walkthrough / report screenshots)
//
//  Not part of the submission; it just exercises DoublyLinkedList_GX and
//  RecentlyViewed_GX and prints output you can paste into the report.
//
//  Build & run:  make demo
// ============================================================================

#include <iostream>

#include "member1_snippet.cpp"

int main() {
    DoublyLinkedList_GX list;
    RecentlyViewed_GX recent;

    // Insert deliberately out of order, with mixed capitalisation and a
    // duplicated name, to show the A-Z rules in one run.
    list.insertSorted(new Contact_GX("Ziad Hassan", "01111111111", "ziad@mail.com"));
    list.insertSorted(new Contact_GX("ali ibrahim", "01000000001", "ali@mail.com"));
    list.insertSorted(new Contact_GX("Mona Adel", "01222222222", "mona@mail.com"));
    list.insertSorted(new Contact_GX("Aliaa Mahmoud", "01000000002", "aliaa@mail.com"));
    list.insertSorted(new Contact_GX("ALI IBRAHIM", "01000000003", "ali2@mail.com"));

    std::cout << "=== All Contacts (A-Z) ===\n";
    list.displayAll();

    std::cout << "\n=== Recently Viewed (newest first) ===\n";
    Contact_GX* ziad = list.head();
    while (ziad != nullptr && ziad->name != "Ziad Hassan") ziad = ziad->next;

    recent.touch(ziad);
    recent.touch(list.head());                 // ali ibrahim
    recent.touch(list.head()->next);           // Aliaa Mahmoud
    recent.touch(ziad);                        // viewed again -> moves to front
    recent.display();

    std::cout << "\n=== Delete 'Mona Adel' (forget first, then list removes the node) ===\n";
    Contact_GX* mona = list.head();
    while (mona != nullptr && mona->name != "Mona Adel") mona = mona->next;
    recent.forget(mona);
    list.remove(mona);
    list.displayAll();

    std::cout << "\nsize = " << list.size() << "   (destructors clean up here)\n";
    return 0;
}
