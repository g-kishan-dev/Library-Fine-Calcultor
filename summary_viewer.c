
#include "library.h"

void summaryViewer() {
    int i, late = 0;
    float total = 0;

    if (count == 0) {
        printf("\nNo books available!\n");
        return;
    }

    printf("\n========== FINE SUMMARY ==========\n");

    for (i = 0; i < count; i++) {

        books[i].lateDays =
            calculateLateDays(books[i]);

        books[i].fine =
            calculateFine(
                books[i].lateDays,
                books[i].rate
            );

        printf("\nBook: %s", books[i].title);
        printf("\nStudent: %s", books[i].student);

        printf("\nDue Date: %02d-%02d-%04d",
            books[i].dd, books[i].mm, books[i].yyyy);

        printf("\nReturn Date: %02d-%02d-%04d",
            books[i].rd, books[i].rm, books[i].ry);

        printf("\nLate Days: %d", books[i].lateDays);
        printf("\nFine: Rs. %.2f\n", books[i].fine);

        if (books[i].lateDays > 0)
            late++;

        total += books[i].fine;
    }

    printf("\n==================================");
    printf("\nTotal Books: %d", count);
    printf("\nOverdue Books: %d", late);
    printf("\nTotal Fine: Rs. %.2f", total);
    printf("\n==================================\n");
}

// Search Book

void searchBook() {
    char name[100];
    int i, found = 0;

    printf("\nEnter Book Title to Search: ");
    scanf(" %99[^\n]", name);

    for (i = 0; i < count; i++) {
        if (strstr(books[i].title, name) != NULL) {

            printf("\nBook Found: %s", books[i].title);
            printf("\nStudent: %s", books[i].student);
            printf("\nFine: Rs. %.2f\n", books[i].fine);

            found = 1;
        }
    }

    if (!found)
        printf("\nBook not found!\n");
}

// Delete Book

void deleteBook() {
    int pos, i;

    if (count == 0) {
        printf("\nNo records to delete!\n");
        return;
    }

    printf("\nEnter Book Number (1-%d): ", count);
    scanf("%d", &pos);

    if (pos < 1 || pos > count) {
        printf("\nInvalid book number!\n");
        return;
    }

    for (i = pos - 1; i < count - 1; i++) {
        books[i] = books[i + 1];
    }

    count--;

    printf("\nBook deleted successfully!\n");
}
