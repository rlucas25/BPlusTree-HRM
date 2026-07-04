// Class: 3704.1
// Group 14
// DENNIS FRANCISCO GUIMARÃES DE OLIVEIRA BARACHO; 2024200496
// HEITOR SANTOS MAIA; 2024200498
// LUCAS REBOUÇAS ALMEIDA; 2024200501
// MARCOS VINÍCIUS PIMENTEL GOMES; 2024200500

#include "Bplus.h"
#include <stdio.h>
#include <string.h>

// Helpers for computing page key limits based on the tree order.
int maxPageKeys(BPlusHeader *header, bool isLeaf)
{
    if (isLeaf)
    {
        return header->orderP;
    }
    else
    {
        return header->orderP - 1;
    }
}

int roundedHalf(BPlusHeader *header) { return (header->orderP + 1) / 2; }

int minPageKeys(BPlusHeader *header, bool isLeaf)
{
    int half = roundedHalf(header);
    if (isLeaf)
    {
        return half;
    }
    else
    {
        return half - 1;
    }
}

bool createTree(const char *filename, int order, size_t keySize, size_t recordSize)
{
    if (!filename || !keySize || !recordSize)
    {
        errorMsg("Invalid parameters passed to createTree");
        return false;
    }

    FILE *file = fopen(filename, "wb");

    if (!file)
    {
        errorMsg("Failed to open file in createTree");
        return false;
    }

    BPlusHeader header;
    header.rootPos = NULL_OFFSET;
    header.orderP = order;
    header.keySize = keySize;
    header.recordSize = recordSize;
    header.nextFreeNode = NULL_OFFSET;

    // Move file cursor to the beginning and write the B+ Tree header.
    fseek(file, 0, SEEK_SET);
    size_t written = fwrite(&header, sizeof(BPlusHeader), 1, file);
    fclose(file);
    return (written > 0);
}

FILE *openTree(const char *filename, BPlusHeader *header)
{
    if (!filename || !header)
    {
        errorMsg("Invalid parameters passed to openTree");
        return NULL;
    }

    // Open in "rb+" mode for both reading and writing.
    FILE *file = fopen(filename, "rb+");

    if (!file)
    {
        errorMsg("Failed to open file in openTree");
        return NULL;
    }

    // Seek to start and read the B+ Tree header.
    fseek(file, 0, SEEK_SET);
    fread(header, sizeof(BPlusHeader), 1, file);

    return file;
}

void closeTree(FILE *openFile)
{
    if (!openFile)
    {
        errorMsg("Null or already closed file in closeTree");
        return;
    }

    fclose(openFile);
}

// Read page fields individually so void pointers are not overwritten directly from disk.
BPlusPage readPageFromDisk(FILE *file, long offset, BPlusHeader *header)
{
    BPlusPage page;
    fseek(file, offset, SEEK_SET);

    fread(&page.keyCount, sizeof(int), 1, file);
    fread(&page.isLeaf, sizeof(bool), 1, file);
    fread(&page.nextLeaf, sizeof(long), 1, file);

    // Allocate RAM buffer for keys
    page.keys = calloc(maxPageKeys(header, page.isLeaf) + 1, header->keySize);
    if (!page.keys)
    {
        errorMsg("Memory allocation failed for keys in readPageFromDisk\n");
        return page;
    }

    // Allocate RAM buffer for pointers (records for leaf pages, disk offsets for internal pages)
    if (page.isLeaf)
    {
        page.pointers =
            calloc(maxPageKeys(header, page.isLeaf) + 2, header->recordSize);
    }
    else
    {
        page.pointers = calloc(maxPageKeys(header, page.isLeaf) + 2, sizeof(long));
    }

    if (!page.pointers)
    {
        errorMsg("Memory allocation failed for pointers in readPageFromDisk\n");
        free(page.keys);
        page.keys = NULL;
        page.keyCount = 0;
        return page;
    }

    // Load keys and pointers/records from disk into memory
    fread(page.keys, header->keySize, maxPageKeys(header, page.isLeaf), file);

    if (page.isLeaf)
    {
        fread(page.pointers, header->recordSize,
              maxPageKeys(header, page.isLeaf) + 1, file);
    }
    else
    {
        fread(page.pointers, sizeof(long), maxPageKeys(header, page.isLeaf) + 1,
              file);
    }

    return page;
}

bool writePageToDisk(FILE *file, long offset, BPlusPage *page, BPlusHeader *header)
{
    printf("Writing page at offset: %ld (Is leaf? %s | Key count: %d)\n", offset,
           page->isLeaf ? "YES" : "NO", page->keyCount);

    fseek(file, offset, SEEK_SET);

    // Write fixed page metadata (nextLeaf space is reserved on all pages to keep page size uniform)
    fwrite(&page->keyCount, sizeof(int), 1, file);
    fwrite(&page->isLeaf, sizeof(bool), 1, file);
    fwrite(&page->nextLeaf, sizeof(long), 1, file);

    fwrite(page->keys, header->keySize, maxPageKeys(header, page->isLeaf), file);

    if (page->isLeaf)
    {
        fwrite(page->pointers, header->recordSize,
               maxPageKeys(header, page->isLeaf) + 1, file);
    }
    else
    {
        fwrite(page->pointers, sizeof(long), maxPageKeys(header, page->isLeaf) + 1,
               file);
    }

    return true;
}

long searchKey(FILE *openFile, bool *found, BPlusHeader *header, void *key,
               int (*compareKeys)(void *x, void *y), long *path, int *pathLen)
{
    if (!openFile || !header || !key || !compareKeys || !found)
    {
        errorMsg("Invalid parameters passed to searchKey");
        return -1;
    }

    long currentPos = header->rootPos;
    int i;
    *found = false;

    *pathLen = 0;

    if (currentPos == NULL_OFFSET)
    {
        return NULL_OFFSET;
    }

    while (currentPos != NULL_OFFSET)
    {
        BPlusPage currentPage = readPageFromDisk(openFile, currentPos, header);
        i = 0;

        while (i < currentPage.keyCount &&
               compareKeys(key, (char *)currentPage.keys + (i * header->keySize)) > 0)
        {
            i++;
        }

        if (currentPage.isLeaf)
        {
            if (i < currentPage.keyCount &&
                compareKeys(key, (char *)currentPage.keys + (i * header->keySize)) == 0)
            {
                *found = true;
            }
            else
            {
                *found = false;
            }

            free(currentPage.keys);
            free(currentPage.pointers);
            return currentPos;
        }

        if (path != NULL && pathLen != NULL)
        {
            path[*pathLen] = currentPos;
            (*pathLen)++;
        }
        currentPos = *((long *)currentPage.pointers + i);
        free(currentPage.keys);
        free(currentPage.pointers);
    }

    printf("Search error");
    return -1;
}

BPlusPage *splitPage(BPlusPage *page, BPlusHeader *header, void *promotedKey)
{
    BPlusPage *newPage;
    int totalKeys;
    int midIndex;
    int i;

    if (!page || !header || !promotedKey)
    {
        errorMsg("Invalid parameters passed to splitPage");
        return NULL;
    }

    newPage = mallocSafe(sizeof(BPlusPage));
    newPage->isLeaf = page->isLeaf;
    newPage->keyCount = 0;
    newPage->nextLeaf = NULL_OFFSET;

    newPage->keys =
        mallocSafe((maxPageKeys(header, newPage->isLeaf) + 1) * header->keySize);
    if (newPage->isLeaf)
    {
        newPage->pointers = mallocSafe((maxPageKeys(header, newPage->isLeaf) + 1) *
                                       header->recordSize);
    }
    else
    {
        newPage->pointers =
            mallocSafe((maxPageKeys(header, newPage->isLeaf) + 1) * sizeof(long));
    }

    totalKeys = page->keyCount;
    midIndex = totalKeys / 2;

    if (page->isLeaf)
    {
        // In leaf splits, the middle key stays in the right leaf and is also copied up to the parent.
        memcpy(promotedKey, (char *)page->keys + (midIndex * header->keySize),
               header->keySize);

        for (i = midIndex; i < totalKeys; i++)
        {
            memcpy((char *)newPage->keys + (newPage->keyCount * header->keySize),
                   (char *)page->keys + (i * header->keySize), header->keySize);
            memcpy((char *)newPage->pointers +
                       (newPage->keyCount * header->recordSize),
                   (char *)page->pointers + (i * header->recordSize),
                   header->recordSize);

            newPage->keyCount++;
        }

        page->keyCount = midIndex;
    }
    else
    {
        // In internal splits, the middle key is moved up to the parent and excluded from both children.
        memcpy(promotedKey, (char *)page->keys + (midIndex * header->keySize),
               header->keySize);

        for (i = midIndex + 1; i < totalKeys; i++)
        {
            memcpy((char *)newPage->keys + (newPage->keyCount * header->keySize),
                   (char *)page->keys + (i * header->keySize), header->keySize);
            newPage->keyCount++;
        }

        for (i = midIndex + 1; i <= totalKeys; i++)
        {
            memcpy((char *)newPage->pointers + ((i - midIndex - 1) * sizeof(long)),
                   (char *)page->pointers + (i * sizeof(long)), sizeof(long));
        }

        page->keyCount = midIndex;
    }

    return newPage;
}

// Finds a disk offset for a new page, reusing a freed page from the free list if available.
long allocatePage(FILE *openFile, BPlusHeader *header)
{
    long newPos;

    if (header->nextFreeNode != NULL_OFFSET)
    {
        newPos = header->nextFreeNode;

        BPlusPage freePage = readPageFromDisk(openFile, newPos, header);
        header->nextFreeNode = freePage.nextLeaf;

        free(freePage.keys);
        free(freePage.pointers);
    }
    else
    {
        fseek(openFile, 0, SEEK_END);
        newPos = ftell(openFile);
    }

    fseek(openFile, 0, SEEK_SET);
    fwrite(header, sizeof(BPlusHeader), 1, openFile);

    return newPos;
}

bool insertKey(FILE *openFile, BPlusHeader *header, void *key, const void *record,
               int (*compareKeys)(void *x, void *y))
{
    int (*cmpKeys)(const void *, const void *) =
        (int (*)(const void *, const void *))compareKeys;
    if (!openFile || !header || !key || !record || !compareKeys)
    {
        errorMsg("Invalid parameters passed to insertKey");
        return false;
    }

    BPlusPage newPage;
    // Case 1: Completely empty tree
    if (header->rootPos == NULL_OFFSET)
    {
        newPage.isLeaf = true;
        newPage.keyCount = 1;
        newPage.nextLeaf = NULL_OFFSET;

        // Allocate with overflow room
        newPage.keys = mallocSafe((maxPageKeys(header, newPage.isLeaf) + 1) *
                                  header->keySize);
        newPage.pointers = mallocSafe((maxPageKeys(header, newPage.isLeaf) + 2) *
                                      header->recordSize);

        memcpy(newPage.keys, key, header->keySize);
        memcpy(newPage.pointers, record, header->recordSize);

        header->rootPos = sizeof(BPlusHeader);
        writePageToDisk(openFile, header->rootPos, &newPage, header);

        fseek(openFile, 0, SEEK_SET);
        fwrite(header, sizeof(BPlusHeader), 1, openFile);

        free(newPage.keys);
        free(newPage.pointers);

        return true;
    }

    // Case 2: Tree already contains elements
    bool found = false;
    long path[50];
    int pathLen = 0;

    long leafPos = searchKey(openFile, &found, header, key, compareKeys, path, &pathLen);

    if (found)
    {
        errorMsg("Key already registered");
        return false;
    }

    BPlusPage currentPage = readPageFromDisk(openFile, leafPos, header);
    int i = currentPage.keyCount - 1;
    while (i >= 0)
    {
        void *currentKey = (char *)currentPage.keys + (i * header->keySize);

        if (cmpKeys(key, currentKey) < 0)
        {
            memcpy((char *)currentPage.keys + ((i + 1) * header->keySize),
                   (char *)currentKey, header->keySize);
            void *currentRecord = (char *)currentPage.pointers + (i * header->recordSize);
            memcpy((char *)currentPage.pointers + ((i + 1) * header->recordSize),
                   currentRecord, header->recordSize);
            i--;
        }
        else
        {
            break;
        }
    }

    memcpy((char *)currentPage.keys + ((i + 1) * header->keySize), (char *)key,
           header->keySize);
    memcpy((char *)currentPage.pointers + ((i + 1) * header->recordSize), (char *)record,
           header->recordSize);

    currentPage.keyCount++;

    long currentPos = leafPos;
    int pathIndex = pathLen - 1;

    void *promotedKey = mallocSafe(header->keySize);
    memcpy(promotedKey, key, header->keySize);

    long newRightPagePos = NULL_OFFSET;

    // Split bottom-up while overflow occurs
    while (currentPage.keyCount > header->orderP - 1)
    {
        BPlusPage parentPage;
        BPlusPage *splitRightPage = NULL;
        long parentPos = NULL_OFFSET;

        if (pathIndex < 0)
        {
            // Root split: create a new root page, increasing tree height by 1
            parentPage.isLeaf = false;
            parentPage.keyCount = 0;
            parentPage.nextLeaf = NULL_OFFSET;

            parentPage.keys = mallocSafe((maxPageKeys(header, parentPage.isLeaf) + 1) *
                                         header->keySize);
            parentPage.pointers =
                mallocSafe((maxPageKeys(header, parentPage.isLeaf) + 2) * sizeof(long));

            long *parentPointers = (long *)parentPage.pointers;
            parentPointers[0] = currentPos;
        }
        else
        {
            parentPos = path[pathIndex];
            parentPage = readPageFromDisk(openFile, parentPos, header);
        }

        splitRightPage = splitPage(&currentPage, header, promotedKey);
        newRightPagePos = allocatePage(openFile, header);

        // Update linked list of leaf pages
        if (currentPage.isLeaf)
        {
            splitRightPage->nextLeaf = currentPage.nextLeaf;
            currentPage.nextLeaf = newRightPagePos;
        }

        // Insert promoted key into parent page
        int j = parentPage.keyCount - 1;
        long *parentPointers = (long *)parentPage.pointers;

        while (j >= 0)
        {
            void *currentParentKey = (char *)parentPage.keys + (j * header->keySize);
            if (compareKeys(promotedKey, currentParentKey) < 0)
            {
                memcpy((char *)parentPage.keys + ((j + 1) * header->keySize),
                       currentParentKey, header->keySize);
                parentPointers[j + 2] = parentPointers[j + 1];
                j--;
            }
            else
            {
                break;
            }
        }

        memcpy((char *)parentPage.keys + ((j + 1) * header->keySize), promotedKey,
               header->keySize);

        parentPointers[j + 2] = newRightPagePos;
        parentPage.keyCount++;

        writePageToDisk(openFile, currentPos, &currentPage, header);
        writePageToDisk(openFile, newRightPagePos, splitRightPage, header);

        free(splitRightPage->keys);
        free(splitRightPage->pointers);
        free(splitRightPage);

        free(currentPage.keys);
        free(currentPage.pointers);

        if (pathIndex < 0)
        {
            long newRootPos = allocatePage(openFile, header);
            writePageToDisk(openFile, newRootPos, &parentPage, header);

            header->rootPos = newRootPos;
            fseek(openFile, 0, SEEK_SET);
            fwrite(header, sizeof(BPlusHeader), 1, openFile);

            free(parentPage.keys);
            free(parentPage.pointers);
            free(promotedKey);
            return true;
        }

        currentPage = parentPage;
        currentPos = parentPos;
        pathIndex--;
    }

    writePageToDisk(openFile, currentPos, &currentPage, header);

    free(currentPage.pointers);
    free(currentPage.keys);
    free(promotedKey);
    return true;
}

void redistributePages(BPlusPage *current, BPlusPage *sibling, bool isLeft,
                       int currentChildIdx, BPlusPage *parent, BPlusHeader *header)
{
    if (current->isLeaf)
    {
        if (isLeft)
        {
            // Redistribute from left leaf sibling
            memmove((char *)current->keys + header->keySize, current->keys,
                    current->keyCount * header->keySize);
            memmove((char *)current->pointers + header->recordSize, current->pointers,
                    current->keyCount * header->recordSize);

            void *lastSiblingKey =
                (char *)sibling->keys + ((sibling->keyCount - 1) * header->keySize);
            void *lastSiblingReg =
                (char *)sibling->pointers + ((sibling->keyCount - 1) * header->recordSize);

            memcpy(current->keys, lastSiblingKey, header->keySize);
            memcpy(current->pointers, lastSiblingReg, header->recordSize);

            sibling->keyCount--;
            current->keyCount++;

            // Update separator key in parent to reflect new minimum key in current leaf
            void *parentKey = (char *)parent->keys + ((currentChildIdx - 1) * header->keySize);
            memcpy(parentKey, current->keys, header->keySize);
        }
        else
        {
            // Redistribute from right leaf sibling
            void *destKey =
                (char *)current->keys + (current->keyCount * header->keySize);
            void *destReg =
                (char *)current->pointers + (current->keyCount * header->recordSize);

            memcpy(destKey, sibling->keys, header->keySize);
            memcpy(destReg, sibling->pointers, header->recordSize);

            memmove(sibling->keys, (char *)sibling->keys + header->keySize,
                    (sibling->keyCount - 1) * header->keySize);
            memmove(sibling->pointers, (char *)sibling->pointers + header->recordSize,
                    (sibling->keyCount - 1) * header->recordSize);

            sibling->keyCount--;
            current->keyCount++;

            // Update separator key in parent to reflect new first key in right leaf
            void *parentKey = (char *)parent->keys + (currentChildIdx * header->keySize);
            memcpy(parentKey, sibling->keys, header->keySize);
        }
    }
    else
    {
        // Redistribution for internal pages
        if (isLeft)
        {
            memmove((char *)current->keys + header->keySize, current->keys,
                    current->keyCount * header->keySize);
            memmove((long *)current->pointers + 1, current->pointers,
                    (current->keyCount + 1) * sizeof(long));

            void *parentKey = (char *)parent->keys + ((currentChildIdx - 1) * header->keySize);
            memcpy(current->keys, parentKey, header->keySize);

            long *lastSiblingPtr = (long *)sibling->pointers + sibling->keyCount;
            long *firstCurrentPtr = (long *)current->pointers;
            *firstCurrentPtr = *lastSiblingPtr;

            void *lastSiblingKey =
                (char *)sibling->keys + ((sibling->keyCount - 1) * header->keySize);
            memcpy(parentKey, lastSiblingKey, header->keySize);

            sibling->keyCount--;
            current->keyCount++;
        }
        else
        {
            void *destKey =
                (char *)current->keys + (current->keyCount * header->keySize);
            void *parentKey = (char *)parent->keys + (currentChildIdx * header->keySize);
            memcpy(destKey, parentKey, header->keySize);

            long *firstSiblingPtr = (long *)sibling->pointers;
            long *destPtr = (long *)current->pointers + (current->keyCount + 1);
            *destPtr = *firstSiblingPtr;

            memcpy(parentKey, sibling->keys, header->keySize);

            memmove(sibling->keys, (char *)sibling->keys + header->keySize,
                    (sibling->keyCount - 1) * header->keySize);
            memmove(sibling->pointers, (long *)sibling->pointers + 1,
                    sibling->keyCount * sizeof(long));

            sibling->keyCount--;
            current->keyCount++;
        }
    }
}

void concatenatePages(FILE *file, BPlusPage *current, BPlusPage *sibling,
                      const void *parentKey, BPlusHeader *header)
{
    void *destKeys = (char *)current->keys + (current->keyCount * header->keySize);

    if (current->isLeaf)
    {
        memcpy(destKeys, sibling->keys, sibling->keyCount * header->keySize);

        void *destRecords =
            (char *)current->pointers + (current->keyCount * header->recordSize);
        memcpy(destRecords, sibling->pointers, sibling->keyCount * header->recordSize);

        current->nextLeaf = sibling->nextLeaf;
        current->keyCount += sibling->keyCount;
    }
    else
    {
        if (parentKey != NULL)
        {
            memcpy(destKeys, parentKey, header->keySize);
            destKeys = (char *)destKeys + header->keySize;
            current->keyCount++;
        }

        memcpy(destKeys, sibling->keys, sibling->keyCount * header->keySize);
        void *destPointers = (long *)current->pointers + current->keyCount;
        memcpy(destPointers, sibling->pointers, (sibling->keyCount + 1) * sizeof(long));

        current->keyCount += sibling->keyCount;
    }
}

bool removeKey(FILE *openFile, BPlusHeader *header, void *key,
               int (*compareKeys)(void *x, void *y))
{
    if (!openFile || !header || !key || !compareKeys)
    {
        errorMsg("Invalid parameters passed to removeKey");
        return false;
    }

    if (header->rootPos == NULL_OFFSET)
    {
        return false;
    }

    bool found = false;
    long path[50];
    int pathLen = 0;
    long leafPos = searchKey(openFile, &found, header, key, compareKeys, path, &pathLen);

    if (!found || leafPos == -1)
    {
        errorMsg("Key not found");
        return false;
    }

    BPlusPage leaf = readPageFromDisk(openFile, leafPos, header);

    int index = 0;
    while (index < leaf.keyCount &&
           compareKeys(key, (char *)leaf.keys + (index * header->keySize)) > 0)
    {
        index++;
    }

    int elementsToShift = leaf.keyCount - 1 - index;
    if (elementsToShift > 0)
    {
        void *destKey = (char *)leaf.keys + (index * header->keySize);
        void *srcKey = (char *)leaf.keys + ((index + 1) * header->keySize);
        memmove(destKey, srcKey, elementsToShift * header->keySize);

        void *destRecord = (char *)leaf.pointers + (index * header->recordSize);
        void *srcRecord = (char *)leaf.pointers + ((index + 1) * header->recordSize);
        memmove(destRecord, srcRecord, elementsToShift * header->recordSize);
    }

    leaf.keyCount--;

    int minKeys = minPageKeys(header, leaf.isLeaf);

    // Simple removal without underflow
    if (leaf.keyCount >= minKeys || leafPos == header->rootPos)
    {
        writePageToDisk(openFile, leafPos, &leaf, header);

        free(leaf.keys);
        free(leaf.pointers);
        return true;
    }

    // Underflow occurred: persist current leaf state and rebalance bottom-up
    writePageToDisk(openFile, leafPos, &leaf, header);

    rebalanceUnderflow(openFile, header, leafPos, path, pathLen);

    free(leaf.keys);
    free(leaf.pointers);
    return true;
}

void rebalanceUnderflow(FILE *openFile, BPlusHeader *header, long currentNodePos,
                        long *path, int pathLen)
{
    // Empty root case (tree height reduction)
    if (currentNodePos == header->rootPos)
    {
        BPlusPage root = readPageFromDisk(openFile, currentNodePos, header);

        if (!root.isLeaf && root.keyCount == 0)
        {
            long newRoot = *((long *)root.pointers + 0);

            header->rootPos = newRoot;
            root.nextLeaf = header->nextFreeNode;
            writePageToDisk(openFile, currentNodePos, &root, header);

            header->nextFreeNode = currentNodePos;

            fseek(openFile, 0, SEEK_SET);
            fwrite(header, sizeof(BPlusHeader), 1, openFile);
        }

        free(root.keys);
        free(root.pointers);
        return;
    }

    long parentPos = path[pathLen - 1];
    BPlusPage parent = readPageFromDisk(openFile, parentPos, header);
    BPlusPage currentNode = readPageFromDisk(openFile, currentNodePos, header);

    int minKeys = minPageKeys(header, currentNode.isLeaf);
    int minParentKeys = minPageKeys(header, false);

    int currentChildIdx = 0;
    while (currentChildIdx <= parent.keyCount &&
           *((long *)parent.pointers + currentChildIdx) != currentNodePos)
    {
        currentChildIdx++;
    }

    long leftSiblingPos = (currentChildIdx > 0)
                              ? *((long *)parent.pointers + (currentChildIdx - 1))
                              : NULL_OFFSET;

    long rightSiblingPos = (currentChildIdx < parent.keyCount)
                               ? *((long *)parent.pointers + (currentChildIdx + 1))
                               : NULL_OFFSET;

    bool resolved = false;

    // Try redistribution from left sibling
    if (leftSiblingPos != NULL_OFFSET)
    {
        BPlusPage leftSibling = readPageFromDisk(openFile, leftSiblingPos, header);

        if (leftSibling.keyCount > minKeys)
        {
            redistributePages(&currentNode, &leftSibling, true, currentChildIdx, &parent, header);

            writePageToDisk(openFile, currentNodePos, &currentNode, header);
            writePageToDisk(openFile, leftSiblingPos, &leftSibling, header);
            writePageToDisk(openFile, parentPos, &parent, header);

            free(leftSibling.keys);
            free(leftSibling.pointers);
            resolved = true;
        }
        else
        {
            free(leftSibling.keys);
            free(leftSibling.pointers);
        }
    }

    // Try redistribution from right sibling
    if (!resolved && rightSiblingPos != NULL_OFFSET)
    {
        BPlusPage rightSibling = readPageFromDisk(openFile, rightSiblingPos, header);

        if (rightSibling.keyCount > minKeys)
        {
            redistributePages(&currentNode, &rightSibling, false, currentChildIdx, &parent, header);

            writePageToDisk(openFile, currentNodePos, &currentNode, header);
            writePageToDisk(openFile, rightSiblingPos, &rightSibling, header);
            writePageToDisk(openFile, parentPos, &parent, header);

            free(rightSibling.keys);
            free(rightSibling.pointers);
            resolved = true;
        }
        else
        {
            free(rightSibling.keys);
            free(rightSibling.pointers);
        }
    }

    // Concatenation / merge fallback
    if (!resolved)
    {
        if (leftSiblingPos != NULL_OFFSET)
        {
            BPlusPage leftSibling = readPageFromDisk(openFile, leftSiblingPos, header);

            void *parentKey = (char *)parent.keys + ((currentChildIdx - 1) * header->keySize);

            concatenatePages(openFile, &leftSibling, &currentNode, parentKey, header);
            writePageToDisk(openFile, leftSiblingPos, &leftSibling, header);

            int removeKeyIdx = currentChildIdx - 1;
            int elementsToMove = parent.keyCount - 1 - removeKeyIdx;
            if (elementsToMove > 0)
            {
                memmove((char *)parent.keys + (removeKeyIdx * header->keySize),
                        (char *)parent.keys + ((removeKeyIdx + 1) * header->keySize),
                        elementsToMove * header->keySize);

                memmove((long *)parent.pointers + currentChildIdx,
                        (long *)parent.pointers + (currentChildIdx + 1),
                        elementsToMove * sizeof(long));
            }

            parent.keyCount--;

            // Push freed page onto the free list
            currentNode.nextLeaf = header->nextFreeNode;
            writePageToDisk(openFile, currentNodePos, &currentNode, header);
            header->nextFreeNode = currentNodePos;

            writePageToDisk(openFile, parentPos, &parent, header);
            fseek(openFile, 0, SEEK_SET);
            fwrite(header, sizeof(BPlusHeader), 1, openFile);

            free(leftSibling.keys);
            free(leftSibling.pointers);
        }
        else if (rightSiblingPos != NULL_OFFSET)
        {
            BPlusPage rightSibling = readPageFromDisk(openFile, rightSiblingPos, header);

            void *parentKey = (char *)parent.keys + (currentChildIdx * header->keySize);

            concatenatePages(openFile, &currentNode, &rightSibling, parentKey, header);
            writePageToDisk(openFile, currentNodePos, &currentNode, header);

            int removeKeyIdx = currentChildIdx;
            int elementsToMove = parent.keyCount - 1 - removeKeyIdx;

            if (elementsToMove > 0)
            {
                memmove((char *)parent.keys + (removeKeyIdx * header->keySize),
                        (char *)parent.keys + ((removeKeyIdx + 1) * header->keySize),
                        elementsToMove * header->keySize);

                memmove((long *)parent.pointers + (currentChildIdx + 1),
                        (long *)parent.pointers + (currentChildIdx + 2),
                        elementsToMove * sizeof(long));
            }

            parent.keyCount--;

            // Push freed right sibling onto the free list
            rightSibling.nextLeaf = header->nextFreeNode;
            writePageToDisk(openFile, rightSiblingPos, &rightSibling, header);
            header->nextFreeNode = rightSiblingPos;

            writePageToDisk(openFile, parentPos, &parent, header);

            fseek(openFile, 0, SEEK_SET);
            fwrite(header, sizeof(BPlusHeader), 1, openFile);

            free(rightSibling.keys);
            free(rightSibling.pointers);
        }

        if (parent.keyCount < minParentKeys)
        {
            rebalanceUnderflow(openFile, header, parentPos, path, pathLen - 1);
        }

        resolved = true;
    }

    free(parent.keys);
    free(parent.pointers);
    free(currentNode.keys);
    free(currentNode.pointers);
}

void printPage(BPlusPage page, BPlusHeader *header, void (*printKeyFn)(void *key))
{
    printf("[");
    for (int i = 0; i < page.keyCount; i++)
    {
        void *currentKey = (char *)page.keys + (i * header->keySize);
        printKeyFn(currentKey);

        if (page.isLeaf)
        {
            printf("*");
        }
        if (i < page.keyCount - 1)
        {
            printf(", ");
        }
    }
    printf("]");
}

void printBPlus(FILE *file, BPlusHeader *header, long pagePos, const char *prefix,
                bool isLast, void (*printNodeFn)(void *key))
{
    if (pagePos == NULL_OFFSET)
        return;

    BPlusPage page = readPageFromDisk(file, pagePos, header);
    bool isRoot = (pagePos == header->rootPos);

    if (isRoot)
    {
        printPage(page, header, printNodeFn);
        printf("\n");
    }
    else
    {
        printf("%s", prefix);
        printf(isLast ? "└── " : "├── ");

        printPage(page, header, printNodeFn);
        printf("\n");
    }

    if (!page.isLeaf)
    {
        char newPrefix[256];

        for (int i = 0; i <= page.keyCount; i++)
        {
            long childPos = ((long *)page.pointers)[i];

            if (childPos == NULL_OFFSET)
                continue;

            if (isRoot)
            {
                snprintf(newPrefix, sizeof(newPrefix), " ");
            }
            else
            {
                snprintf(newPrefix, sizeof(newPrefix), "%s%s", prefix,
                         isLast ? "    " : "│   ");
            }

            printBPlus(file, header, childPos, newPrefix, i == page.keyCount,
                       printNodeFn);
        }
    }

    free(page.keys);
    free(page.pointers);
}

int searchRange(FILE *file, BPlusHeader *header, void *keyA, void *keyB,
                int compare(void *a, void *b), void printFn(void *a), bool isKeyOnly,
                void *foundRecord)
{
    if (!file || !header || !keyA || !keyB || !compare || !printFn)
    {
        errorMsg("Invalid parameters passed to searchRange");
        return -1;
    }

    long path[50];
    int pathLen = 0;
    int printedKeyCount = 0;
    bool found = false;
    long pagePos = NULL_OFFSET;

    pagePos = searchKey(file, &found, header, keyA, compare, path, &pathLen);

    if (pagePos == NULL_OFFSET)
    {
        return 0;
    }

    char auxRecord[header->recordSize];
    BPlusPage currentPage;

    // Scan linked leaf pages sequentially
    while (pagePos != NULL_OFFSET)
    {
        currentPage = readPageFromDisk(file, pagePos, header);

        for (int i = 0; i < currentPage.keyCount; i++)
        {
            void *currentKey = (char *)currentPage.keys + (i * header->keySize);

            if (compare(currentKey, keyB) > 0)
            {
                pagePos = NULL_OFFSET;
                break;
            }
            if (compare(currentKey, keyA) < 0)
            {
                continue;
            }

            void *currentRecord =
                ((char *)currentPage.pointers + (i * header->recordSize));

            printedKeyCount++;
            memcpy(auxRecord, currentRecord, header->recordSize);

            if (isKeyOnly)
            {
                printFn(currentKey);
            }
            else
            {
                printFn(currentRecord);
            }
        }

        if (pagePos != NULL_OFFSET)
        {
            pagePos = currentPage.nextLeaf;
        }
        if (currentPage.keys)
            free(currentPage.keys);
        if (currentPage.pointers)
            free(currentPage.pointers);
    }

    if (printedKeyCount == 1)
    {
        memcpy(foundRecord, auxRecord, header->recordSize);
    }
    printf("\n");

    return printedKeyCount;
}
