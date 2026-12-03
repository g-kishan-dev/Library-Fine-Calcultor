#include "library.h"

static void csvWrite(FILE *fp, const char *s) {
    fputc('"', fp);
    while (*s) { if (*s == '"') fputc('"', fp); fputc(*s++, fp); }
    fputc('"', fp);
}

void fileExporter(void) {
    FILE *fp = fopen("data/library_fine_summary.csv", "w");
    if (!fp) { printf("\nUnable to create CSV file!\n"); return; }
    fprintf(fp, "Book Title,Student Name,Due Date,Return Date,Fine Rate,Late Days,Total Fine\n");
    for (int i = 0; i < count; i++) {
        books[i].lateDays = calculateLateDays(books[i]);
        books[i].fine = calculateFine(books[i].lateDays, books[i].rate);
        csvWrite(fp, books[i].title); fputc(',', fp);
        csvWrite(fp, books[i].student); fputc(',', fp);
        fprintf(fp, "%04d-%02d-%02d,%04d-%02d-%02d,%.2f,%d,%.2f\n",
            books[i].yyyy, books[i].mm, books[i].dd,
            books[i].ry, books[i].rm, books[i].rd,
            books[i].rate, books[i].lateDays, books[i].fine);
    }
    fclose(fp);
    printf("\nCSV file saved: data/library_fine_summary.csv\n");
}
