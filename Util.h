// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#ifndef UTIL_H
#define UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Displays a formatted error message to the user
 *
 * @details The message is printed in red text
 * @param message Pointer to the message string to display
 */
void errorMsg(const char *message);

/**
 * @brief Displays a formatted success message to the user
 *
 * @details The message is printed in green text
 * @param message Pointer to the message string to display
 */
void successMsg(const char *message);

/**
 * @brief Allocates memory and verifies that allocation succeeded
 *
 * @param nbytes Number of bytes to allocate
 * @return void* Pointer to the allocated memory
 */
void *mallocSafe(size_t nbytes);

#endif
