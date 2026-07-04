// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#ifndef HRM_H
#define HRM_H

#include "Bplus.h"

#define HRM_NAME_LEN 100
#define DATA_FILE "employees.hrm"
#define ORDER_P 4

/**
 * @brief Structure representing a calendar date
 */
typedef struct {
    int day;
    int month;
    int year;
} Date;

/**
 * @brief Structure representing an employee's parentage
 */
typedef struct {
    char father[HRM_NAME_LEN];
    char mother[HRM_NAME_LEN];
} Parentage;

/**
 * @brief Structure representing an employee's contact information
 */
typedef struct {
    char address[150];
    char phone[20];
} ContactInfo;

/**
 * @brief Structure representing an employee's contractual information
 */
typedef struct {
    Date hireDate;
    bool activeStatus;
    Date terminationDate;
} ContractInfo;

/**
 * @brief Composite key structure used in the B+ Tree index
 */
typedef struct {
    char name[HRM_NAME_LEN];
    Date birthDate;
} Key;

/**
 * @brief Full employee record stored in B+ Tree leaf pages
 */
typedef struct {
    char name[HRM_NAME_LEN];
    Date birthDate;
    Parentage parentage;
    ContactInfo contactInfo;
    ContractInfo contractInfo;
    float paymentHistory[12];
} Employee;

/**
 * @brief Prints a date formatted as dd/mm/yyyy
 */
void printDate(Date date);

/**
 * @brief Prints a composite key as [Name: xxxx | Birth date: dd/mm/yyyy]
 */
void printKey(void *e);

/**
 * @brief Prints a compact key using only the first name and birth date
 */
void printKeyFirstName(void *e);

/**
 * @brief Prints all details of an employee record
 */
void printEmployee(void *e);

/**
 * @brief Compares two employee keys by name
 */
int compareName(void *a, void *b);

/**
 * @brief Compares two employee keys by name and then birth date
 */
int compareEmployeeKey(void *a, void *b);

/**
 * @brief Validates a date against calendar and bounds rules
 */
bool validateDate(Date date);

/**
 * @brief Registers a new employee or updates an existing one in the B+ Tree
 */
void registerEmployee(FILE *file, BPlusHeader *header);

/**
 * @brief Deletes an employee from the B+ Tree
 */
void deleteEmployee(FILE *file, BPlusHeader *header);

/**
 * @brief Searches and prints employees within an alphabetical name range
 */
void searchEmployeeRange(FILE *file, BPlusHeader *header);

/**
 * @brief Searches for a specific employee by name (disambiguating by birth date if needed)
 */
void searchEmployee(FILE *file, BPlusHeader *header);

/**
 * @brief Prints the full B+ Tree index structure
 */
void printEmployeeTree(FILE *file, BPlusHeader *header);

#endif
