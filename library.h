
#ifndef LIBRARY_H
#define LIBRARY_H
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Structure to store book details
struct Book {
    char title[100];
    char student[80];

    int dd, mm, yyyy;
    int rd, rm, ry;

    int lateDays;

    float rate;
    float fine;
};

// Global variable declarations
extern struct Book books[100];
extern int count;

// Module 1: Date Entry Module
void dateEntry();

// Module 2: Late Day Calculator
int isLeapYear(int year);
int daysInMonth(int month, int year);
long dateToDays(int d, int m, int y);
int calculateLateDays(struct Book b);

// Module 3: Fine Logic Module
float calculateFine(int days, float rate);
void fineLogic();

// Module 4: Summary Viewer Module
void summaryViewer();
void searchBook();
void deleteBook();

// Module 5: File Exporter Module
void fileExporter();
void setDefaultDueDate(struct Book *b);

#endif
