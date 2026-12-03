
#include "library.h"

float calculateFine(int days, float rate) {
    return days * rate;
}

void fineLogic() {
    int i;

    if (count == 0) {
        printf("\nNo book records available!\n");
        return;
    }

    for (i = 0; i < count; i++) {
        books[i].lateDays =
            calculateLateDays(books[i]);

        books[i].fine =
            calculateFine(
                books[i].lateDays,
                books[i].rate
            );
    }

    printf("\nFine calculation completed successfully!\n");
}
