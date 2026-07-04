// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#ifndef BPLUS_H
#define BPLUS_H

#include "Util.h"
#include <string.h>

#define NULL_OFFSET -1

/**
 * @brief Structure representing metadata for the B+ Tree stored on disk
 */
typedef struct {
    long rootPos;          /* Disk offset of the root page */
    long orderP;           /* Pointer order adopted by the B+ Tree */
    size_t keySize;        /* Size in bytes of each key stored in the tree */
    size_t recordSize;     /* Total size in bytes of each employee record */
    long nextFreeNode;     /* Next free offset available on disk */
} BPlusHeader;

/**
 * @brief Structure representing an in-memory B+ Tree page loaded from disk
 */
typedef struct {
    int keyCount;          /* Number of keys currently stored in the page */
    void *keys;            /* Pointer to array of keys */
    void *pointers;        /* Pointer to array of child or record disk offsets */
    bool isLeaf;           /* Indicates whether this page is a leaf */
    long nextLeaf;         /* Disk offset of the next leaf page */
} BPlusPage;

/**
 * @brief Computes the maximum number of keys allowed in a page
 */
int maxPageKeys(BPlusHeader *header, bool isLeaf);

/**
 * @brief Computes rounded half of (order + 1)
 */
int roundedHalf(BPlusHeader *header);

/**
 * @brief Computes the minimum number of keys required in a page
 */
int minPageKeys(BPlusHeader *header, bool isLeaf);

/**
 * @brief Creates and initializes a new B+ Tree binary file on disk
 */
bool createTree(const char *filename, int order, size_t keySize, size_t recordSize);

/**
 * @brief Opens an existing B+ Tree file and reads its header
 */
FILE *openTree(const char *filename, BPlusHeader *header);

/**
 * @brief Reads a page directly from disk at the specified offset
 */
BPlusPage readPageFromDisk(FILE *file, long offset, BPlusHeader *header);

/**
 * @brief Writes a page directly to disk at the specified offset
 */
bool writePageToDisk(FILE *file, long offset, BPlusPage *page, BPlusHeader *header);

/**
 * @brief Closes an open B+ Tree file
 */
void closeTree(FILE *openFile);

/**
 * @brief Searches for a key in the B+ Tree and records the traversed path
 */
long searchKey(FILE *openFile, bool *found, BPlusHeader *header, void *key,
               int (*compareKeys)(void *x, void *y), long *path, int *pathLen);

/**
 * @brief Splits a full page and promotes the separator key
 */
BPlusPage *splitPage(BPlusPage *page, BPlusHeader *header, void *promotedKey);

/**
 * @brief Allocates space for a new page at the end of the file
 */
long allocatePage(FILE *openFile, BPlusHeader *header);

/**
 * @brief Inserts a new key and record into the B+ Tree
 */
bool insertKey(FILE *openFile, BPlusHeader *header, void *key, const void *record,
               int (*compareKeys)(void *x, void *y));

/**
 * @brief Removes a key from the B+ Tree
 */
bool removeKey(FILE *openFile, BPlusHeader *header, void *key,
               int (*compareKeys)(void *x, void *y));

/**
 * @brief Merges an underflowing page with a sibling page
 */
void concatenatePages(FILE *file, BPlusPage *current, BPlusPage *sibling,
                      const void *parentKey, BPlusHeader *header);

/**
 * @brief Redistributes keys/pointers between an underflowing page and a sibling
 */
void redistributePages(BPlusPage *current, BPlusPage *sibling, bool isLeft,
                       int currentChildIdx, BPlusPage *parent, BPlusHeader *header);

/**
 * @brief Rebalances the B+ Tree bottom-up after an underflow
 */
void rebalanceUnderflow(FILE *openFile, BPlusHeader *header, long currentNodePos,
                        long *path, int pathLen);

/**
 * @brief Prints all keys of a single page
 */
void printPage(BPlusPage page, BPlusHeader *header, void (*printKeyFn)(void *key));

/**
 * @brief Recursively prints the B+ Tree hierarchy
 */
void printBPlus(FILE *file, BPlusHeader *header, long pagePos, const char *prefix,
                bool isLast, void (*printNodeFn)(void *key));

/**
 * @brief Searches for all keys/records within the inclusive range [keyA, keyB]
 */
int searchRange(FILE *file, BPlusHeader *header, void *keyA, void *keyB,
                int compare(void *a, void *b), void printFn(void *a), bool isKeyOnly,
                void *foundRecord);

#endif
