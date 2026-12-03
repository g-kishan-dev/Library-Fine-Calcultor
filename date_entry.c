
#include "library.h"
void setDefaultDueDate(struct Book *b)
{
    time_t now = time(NULL);
    struct tm dueDate = *localtime(&now);

    dueDate.tm_mday += 7;
    mktime(&dueDate);
    b->dd = dueDate.tm_mday;
    b->mm = dueDate.tm_mon + 1;
    b->yyyy = dueDate.tm_year + 1900;
}
void dateEntry() {
    struct Book b;

    if (count >= 100) {
        printf("\nStorage is full!\n");
        return;
    }

    printf("\nEnter Book Title: ");
    scanf(" %99[^\n]", b.title);

    printf("Enter Student Name: ");
    scanf(" %79[^\n]", b.student);

    // Set default due date (14 days from today)
setDefaultDueDate(&b);

printf("\nDefault Due Date: %02d-%02d-%04d\n",
       b.dd, b.mm, b.yyyy);

printf("Enter Return Date (DD MM YYYY): ");
    scanf("%d %d %d", &b.rd, &b.rm, &b.ry);

    printf("Enter Fine Per Day: ");
    scanf("%f", &b.rate);

    if (b.rate < 0 ||
        b.dd < 1 || b.dd > 31 ||
        b.mm < 1 || b.mm > 12 ||
        b.rd < 1 || b.rd > 31 ||
        b.rm < 1 || b.rm > 12) {

        printf("\nInvalid input!\n");
        return;
    }

    b.lateDays = calculateLateDays(b);
    b.fine = calculateFine(b.lateDays, b.rate);

    books[count] = b;
    count++;

    printf("\nBook details added successfully!\n");
}
