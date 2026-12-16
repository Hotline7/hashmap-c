/*
 * @file hash_table.h
 * @brief Header file for the hash table implementation.
 *
 * This file contains the definition of the hash table item structure and
 * the public functions of the hash table.
 */
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

typedef struct {
    char* key;
    char* value;
} ht_item;


typedef struct {
    int base_size;
    int size;
    int count;
    ht_item** items;
} ht_hash_table;

// Function declarations for hash table operations
ht_hash_table* ht_new(void);
void ht_del_hash_table(ht_hash_table* ht);

void ht_insert(ht_hash_table* ht, const char* key, const char* value);
char* ht_search(ht_hash_table* ht, const char* key);
void ht_delete(ht_hash_table* ht, const char* key);

#endif /* HASH_TABLE_H */
