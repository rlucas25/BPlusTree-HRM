// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#include "Util.h"

void errorMsg(const char *message) {
    // Print formatted error message
    printf("\n\033[31mError: %s\033[0m\n", message);
}

void successMsg(const char *message) {
    // Print formatted success message
    printf("\n\033[32m%s\033[0m\n", message);
}

void *mallocSafe(size_t nbytes) {
    // Validate requested allocation size (must be greater than zero)
    if (nbytes <= 0) {
        errorMsg("Attempted to allocate invalid size (zero or negative)");
        exit(1);
    }
    void *ptr = malloc(nbytes);

    if (ptr == NULL) {
        errorMsg("Memory allocation failed");
        exit(1);
    }

    return ptr;
}
