// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#include "HRM.h"
#include "Bplus.h"
#include <stdio.h>

void printDate(Date date) { printf("%d/%d/%d", date.day, date.month, date.year); }

void printKey(void *e) {
    Key *key = (Key *)e;
    printf("[Name: %s | Birth date: ", key->name);
    printDate(key->birthDate);
    printf("]");
}

void printKeyFirstName(void *e) {
    Key *key = (Key *)e;
    int len = strcspn(key->name, " ");

    printf("[%.*s | ", len, key->name);
    printDate(key->birthDate);
    printf("]");
}

void printEmployee(void *e) {
    Employee employee = *(Employee *)e;

    printf("\n| Name: %s\n| Birth date: ", employee.name);
    printDate(employee.birthDate);
    printf("\n| Father: %s\n| Mother: %s\n", employee.parentage.father,
           employee.parentage.mother);
    printf("| Contract Info:\n");
    printf("|\t Hire Date: ");
    printDate(employee.contractInfo.hireDate);
    printf("\n");
    printf("|\t Activity Status: ");

    if (employee.contractInfo.activeStatus) {
        printf("Active\n");
    } else {
        printf("Inactive\n|\t Termination Date: ");
        printDate(employee.contractInfo.terminationDate);
        printf("\n");
    }

    printf("| Contact Info:\n");
    printf("|\t Address: %s\n", employee.contactInfo.address);
    printf("|\t Phone: %s\n", employee.contactInfo.phone);
    printf("| Payment History: | ");
    for (int i = 0; i < 12; i++) {
        printf("%.2f |", employee.paymentHistory[i]);
    }
    printf("\n");
}

bool validateDate(Date date) {
    if (date.day < 1 || date.day > 31 || date.month < 1 || date.month > 12 ||
        date.year > 2026) {
        return false;
    }

    if ((date.month == 4 || date.month == 6 || date.month == 9 ||
         date.month == 11) &&
        date.day > 30) {
        return false;
    }

    if (date.month == 2) {
        if ((date.year % 4 == 0 && date.year % 100 != 0) ||
            (date.year % 400 == 0)) {
            if (date.day > 29) {
                return false;
            }
        } else {
            if (date.day > 28) {
                return false;
            }
        }
    }

    if (date.year == 2026 && date.month > 7) {
        return false;
    }

    return true;
}

int compareName(void *a, void *b) {
    const Key *keyA = (const Key *)a;
    const Key *keyB = (const Key *)b;

    return strcmp(keyA->name, keyB->name);
}

int compareEmployeeKey(void *a, void *b) {
    int nameResult = compareName(a, b);
    if (nameResult != 0) {
        return nameResult;
    }

    Key *keyA = (Key *)a;
    Key *keyB = (Key *)b;

    if (keyA->birthDate.year != keyB->birthDate.year) {
        return keyA->birthDate.year - keyB->birthDate.year;
    }

    if (keyA->birthDate.month != keyB->birthDate.month) {
        return keyA->birthDate.month - keyB->birthDate.month;
    }

    return keyA->birthDate.day - keyB->birthDate.day;
}

void registerEmployee(FILE *file, BPlusHeader *header) {
    int update = 0;

    if (!file || !header) {
        errorMsg("File and header were not properly initialized while "
                 "registering employee");
        return;
    }

    Employee employee;
    Employee existing;
    bool inserted = false;
    int i;

    printf("Enter the employee's name: ");
    fgets(employee.name, HRM_NAME_LEN, stdin);
    employee.name[strcspn(employee.name, "\n")] = '\0';

    while (1) {
        printf("Enter the employee's birth date (dd/mm/yyyy): ");
        int readCount = scanf("%d/%d/%d", &employee.birthDate.day,
                              &employee.birthDate.month, &employee.birthDate.year);
        while (getchar() != '\n')
            ;

        if (readCount == 3) {
            if (validateDate(employee.birthDate)) {
                break;
            } else {
                errorMsg("Invalid date. Please enter again.");
            }
        } else {
            errorMsg("Incorrect format. Use numbers only in dd/mm/yyyy format.");
        }
    }

    Key employeeKey;
    strcpy(employeeKey.name, employee.name);
    employeeKey.birthDate.day = employee.birthDate.day;
    employeeKey.birthDate.month = employee.birthDate.month;
    employeeKey.birthDate.year = employee.birthDate.year;

    int keyCount = searchRange(file, header, &employeeKey, &employeeKey,
                               compareEmployeeKey, printEmployee, false, &existing);

    if (keyCount == 1) {
        printf("Do you want to update this employee?\n0. No\n1. Yes\n>> ");
        scanf("%d", &update);
        while (getchar() != '\n')
            ;

        if (update >= 1) {
            removeKey(file, header, &employeeKey, compareEmployeeKey);
        } else {
            return;
        }
    }

    printf("Enter the father's name: ");
    fgets(employee.parentage.father, HRM_NAME_LEN, stdin);
    employee.parentage.father[strcspn(employee.parentage.father, "\n")] = '\0';

    printf("Enter the mother's name: ");
    fgets(employee.parentage.mother, HRM_NAME_LEN, stdin);
    employee.parentage.mother[strcspn(employee.parentage.mother, "\n")] = '\0';

    printf("Enter the employee's address: ");
    fgets(employee.contactInfo.address, 150, stdin);
    employee.contactInfo.address[strcspn(employee.contactInfo.address, "\n")] = '\0';

    printf("Enter the employee's phone: ");
    fgets(employee.contactInfo.phone, 20, stdin);
    employee.contactInfo.phone[strcspn(employee.contactInfo.phone, "\n")] = '\0';

    while (1) {
        printf("Enter the hire date (dd/mm/yyyy): ");
        int readCount = scanf("%d/%d/%d", &employee.contractInfo.hireDate.day,
                              &employee.contractInfo.hireDate.month,
                              &employee.contractInfo.hireDate.year);
        while (getchar() != '\n')
            ;

        if (readCount == 3) {
            if (validateDate(employee.contractInfo.hireDate)) {
                break;
            } else {
                errorMsg("Invalid date. Please enter again.");
            }
        } else {
            errorMsg("Incorrect format. Use numbers only in dd/mm/yyyy format.");
        }
    }

    int statusAux = -1;
    while (1) {
        printf("Enter the employee's activity status:\n1. Active\n0. Inactive\n>> ");
        int readCount = scanf("%d", &statusAux);
        while (getchar() != '\n')
            ;

        if (readCount == 1 && (statusAux == 0 || statusAux == 1)) {
            break;
        } else {
            errorMsg("Invalid input. Enter 1 (Active) or 0 (Inactive) only.");
        }
    }

    employee.contractInfo.activeStatus = statusAux > 0 ? true : false;

    if (!employee.contractInfo.activeStatus) {
        while (1) {
            printf("Enter the termination date (dd/mm/yyyy): ");
            int readCount = scanf("%d/%d/%d", &employee.contractInfo.terminationDate.day,
                                  &employee.contractInfo.terminationDate.month,
                                  &employee.contractInfo.terminationDate.year);
            while (getchar() != '\n')
                ;

            if (readCount == 3) {
                if (validateDate(employee.contractInfo.terminationDate)) {
                    break;
                } else {
                    errorMsg("Invalid date. Please enter again.");
                }
            } else {
                errorMsg("Incorrect format. Use numbers only in dd/mm/yyyy format.");
            }
        }
    } else {
        employee.contractInfo.terminationDate.day = 0;
        employee.contractInfo.terminationDate.month = 0;
        employee.contractInfo.terminationDate.year = 0;
    }

    if (update >= 1) {
        printf("Enter the employee's payment history (12 months):\n");
        for (i = 0; i < 12; i++) {
            while (1) {
                printf("Month %d: ", i + 1);
                int readCount = scanf("%f", &employee.paymentHistory[i]);
                while (getchar() != '\n')
                    ;
                if (readCount == 1) {
                    break;
                } else {
                    errorMsg("Invalid value. Please enter a valid numeric amount.");
                }
            }
        }
    } else {
        for (i = 0; i < 12; i++) {
            employee.paymentHistory[i] = 0;
        }
    }

    inserted =
        insertKey(file, header, &employeeKey, &employee, compareEmployeeKey);

    if (inserted) {
        successMsg("Employee registered successfully!");
    } else {
        errorMsg("Could not register employee.");
    }
}

void deleteEmployee(FILE *file, BPlusHeader *header) {
    if (!file || !header) {
        errorMsg("File and header were not properly initialized while "
                 "deleting employee");
        return;
    }

    Key key;
    bool removed = false;

    printf("Enter the employee's name: ");
    fgets(key.name, HRM_NAME_LEN, stdin);
    key.name[strcspn(key.name, "\n")] = '\0';

    key.birthDate.day = 0;
    key.birthDate.month = 0;
    key.birthDate.year = 0;
    printf("\n");

    Employee found;
    int keyCount = searchRange(file, header, &key, &key, compareName, printKey,
                               false, &found);

    printf("\n");
    if (keyCount <= 0) {
        printf("No employee found with the name '%s'.\n", key.name);
    } else if (keyCount == 1) {
        printf("Are you sure you want to remove '%s'?\n0. No\n1. Yes\n>> ",
               key.name);
        short int confirm = 1;
        scanf("%hd", &confirm);
        while (getchar() != '\n')
            ;

        if (confirm >= 1) {
            key.birthDate.day = found.birthDate.day;
            key.birthDate.month = found.birthDate.month;
            key.birthDate.year = found.birthDate.year;
            removed = removeKey(file, header, &key, compareEmployeeKey);
        } else {
            printf("Returning to main menu...\n");
            return;
        }
    } else {
        printf("Found %d employees with the name '%s'.\n", keyCount, key.name);
        while (1) {
            printf("Enter the employee's birth date (dd/mm/yyyy): ");
            int readCount = scanf("%d/%d/%d", &key.birthDate.day,
                                  &key.birthDate.month, &key.birthDate.year);
            while (getchar() != '\n')
                ;

            if (readCount == 3) {
                if (validateDate(key.birthDate)) {
                    break;
                } else {
                    errorMsg("Invalid date. Please enter again.");
                }
            } else {
                errorMsg("Incorrect format. Use numbers only in dd/mm/yyyy format.");
            }
        }
        removed = removeKey(file, header, &key, compareEmployeeKey);
    }

    if (removed) {
        successMsg("Employee removed successfully!");
    } else {
        errorMsg("Could not remove employee.");
    }
}

void searchEmployeeRange(FILE *file, BPlusHeader *header) {
    if (!file || !header) {
        errorMsg("Invalid parameters passed to searchEmployeeRange");
        return;
    }

    Key keyA, keyB;

    printf("Enter the employee name to search (range start): ");
    fgets(keyA.name, HRM_NAME_LEN, stdin);
    keyA.name[strcspn(keyA.name, "\n")] = '\0';

    printf("Enter the employee name to search (range end): ");
    fgets(keyB.name, HRM_NAME_LEN, stdin);
    keyB.name[strcspn(keyB.name, "\n")] = '\0';

    Employee employee;
    searchRange(file, header, &keyA, &keyB, compareName, printEmployee, false,
                &employee);
}

void searchEmployee(FILE *file, BPlusHeader *header) {
    if (!file || !header) {
        errorMsg("Invalid parameters passed to searchEmployee");
        return;
    }

    Key keyA;
    Employee employee;

    printf("Enter the employee name to search: ");
    fgets(keyA.name, HRM_NAME_LEN, stdin);
    keyA.name[strcspn(keyA.name, "\n")] = '\0';

    strcpy(employee.name, keyA.name);
    keyA.birthDate.day = 0;
    keyA.birthDate.month = 0;
    keyA.birthDate.year = 0;
    printf("\n");

    int keyCount = searchRange(file, header, &keyA, &keyA, compareName, printKey,
                               true, &employee);
    if (keyCount == 0) {
        printf("No employee found with the name '%s'.\n", keyA.name);
    } else if (keyCount == 1) {
        printEmployee(&employee);
        return;
    } else {
        printf("Found %d employees with the name '%s'.\n", keyCount, keyA.name);
        printf("Enter the employee's birth date (dd/mm/yyyy): ");
        scanf("%d/%d/%d", &keyA.birthDate.day, &keyA.birthDate.month,
              &keyA.birthDate.year);
        while (getchar() != '\n')
            ;
        searchRange(file, header, &keyA, &keyA, compareEmployeeKey,
                    printEmployee, false, &employee);
    }
}

void printEmployeeTree(FILE *file, BPlusHeader *header) {
    bool isLast = false;
    char prefix[100] = " ";
    long pagePos = header->rootPos;
    printBPlus(file, header, pagePos, prefix, isLast, printKeyFirstName);
}
