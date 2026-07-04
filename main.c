// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#include "Bplus.h"
#include "HRM.h"

int main() {
    int option;
    BPlusHeader *header = mallocSafe(sizeof(BPlusHeader));
    FILE *file = NULL;

    // Open the database file, or create a new B+ Tree if it does not exist yet.
    FILE *existingCheck = fopen(DATA_FILE, "rb");
    if (!existingCheck) {
        createTree(DATA_FILE, ORDER_P, sizeof(Key), sizeof(Employee));
    } else {
        successMsg("Existing employee file found, opening...");
        fclose(existingCheck);
    }
    file = openTree(DATA_FILE, header);

    // Display menu loop until the user selects '6'.
    do {
        printf("\n\t===== MENU =====\n"
               "1. Insert Employee\n"
               "2. Search Employee\n"
               "3. Delete Employee\n"
               "4. Range Listing\n"
               "5. Display Index Structure\n"
               "6. Exit\n");

        printf(">> ");
        if (scanf("%d", &option) != 1) {
            option = 0;
        }
        while (getchar() != '\n')
            ;

        switch (option) {
        case 1:
            registerEmployee(file, header);
            break;
        case 2:
            searchEmployee(file, header);
            break;
        case 3:
            deleteEmployee(file, header);
            break;
        case 4:
            searchEmployeeRange(file, header);
            break;
        case 5:
            printEmployeeTree(file, header);
            break;
        case 6:
            free(header);
            closeTree(file);
            printf("Exiting program...\n");
            return 0;
        default:
            errorMsg("Invalid option!");
            break;
        }
    } while (option != 6);

    return 0;
}
