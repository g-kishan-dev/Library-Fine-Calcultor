
#include "library.h"

int isLeapYear(int year) {
    return (year % 400 == 0 ||
           (year % 4 == 0 && year % 100 != 0));
}

int daysInMonth(int month, int year) {
    int days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (month == 2 && isLeapYear(year))
        return 29;

    return days[month - 1];
}

long dateToDays(int d, int m, int y) {
    long total = 0;
    int i;

    for (i = 1; i < y; i++) {
        total += isLeapYear(i) ? 366 : 365;
    }

    for (i = 1; i < m; i++) {
        total += daysInMonth(i, y);
    }

    total += d;

    return total;
}

int calculateLateDays(struct Book b) {
    long due, returned;

    due = dateToDays(b.dd, b.mm, b.yyyy);

    returned = dateToDays(b.rd, b.rm, b.ry);

    if (returned <= due)
        return 0;

    return (int)(returned - due);
}
