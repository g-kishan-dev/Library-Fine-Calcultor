
#include "library.h"

struct Book books[100];
int count = 0;

int main() {
    int choice;

    do {
        printf("\n==================================");
        printf("\n  ONLINE LIBRARY FINE CALCULATOR");
        printf("\n==================================");

        printf("\n1. Add Book Details");
        printf("\n2. Calculate Fine");
        printf("\n3. View Fine Summary");
        printf("\n4. Search Book");
        printf("\n5. Delete Book");
        printf("\n6. Export Fine Summary");
        printf("\n7. Exit");

        printf("\n\nEnter Your Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                dateEntry();
                break;

            case 2:
                fineLogic();
                break;

            case 3:
                summaryViewer();
                break;

            case 4:
                searchBook();
                break;

            case 5:
                deleteBook();
                break;

            case 6:
                fileExporter();
                break;

            case 7:
                printf("\nThank You!\n");
                break;

            default:
                printf("\nInvalid Choice!\n");
        }

    } while (choice != 7);

    return 0;
}
