#include <stdio.h>
#include <string.h>
#include "hash_table.h"

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } \
} while (0)

int main(void)
{
    ht_hash_table* ht = ht_new();
    char key[32], value[32];

    // Basic insert / search / update / delete
    ht_insert(ht, "cat", "meow");
    ht_insert(ht, "dog", "woof");
    CHECK(strcmp(ht_search(ht, "cat"), "meow") == 0);
    CHECK(strcmp(ht_search(ht, "dog"), "woof") == 0);
    CHECK(ht_search(ht, "cow") == NULL);

    ht_insert(ht, "cat", "purr");
    CHECK(strcmp(ht_search(ht, "cat"), "purr") == 0);
    CHECK(ht->count == 2);

    ht_delete(ht, "cat");
    CHECK(ht_search(ht, "cat") == NULL);
    CHECK(ht->count == 1);

    ht_delete(ht, "missing");          // must not change count
    CHECK(ht->count == 1);
    ht_delete(ht, "dog");
    CHECK(ht->count == 0);

    // Non-ASCII keys
    ht_insert(ht, "caf\xC3\xA9", "coffee");
    CHECK(strcmp(ht_search(ht, "caf\xC3\xA9"), "coffee") == 0);
    ht_delete(ht, "caf\xC3\xA9");

    // Many inserts force resize up (with deleted markers present)
    for (int i = 0; i < 2000; i++)
    {
        sprintf(key, "key%d", i);
        sprintf(value, "value%d", i);
        ht_insert(ht, key, value);
    }
    CHECK(ht->count == 2000);
    for (int i = 0; i < 2000; i++)
    {
        sprintf(key, "key%d", i);
        sprintf(value, "value%d", i);
        const char* got = ht_search(ht, key);
        CHECK(got != NULL && strcmp(got, value) == 0);
    }

    // Deletes force resize down
    for (int i = 0; i < 1990; i++)
    {
        sprintf(key, "key%d", i);
        ht_delete(ht, key);
    }
    CHECK(ht->count == 10);
    for (int i = 1990; i < 2000; i++)
    {
        sprintf(key, "key%d", i);
        CHECK(ht_search(ht, key) != NULL);
    }

    // Insert/delete churn must not hang when deleted markers pile up
    for (int round = 0; round < 50; round++)
    {
        for (int i = 0; i < 30; i++)
        {
            sprintf(key, "churn%d_%d", round, i);
            ht_insert(ht, key, "x");
        }
        for (int i = 0; i < 30; i++)
        {
            sprintf(key, "churn%d_%d", round, i);
            ht_delete(ht, key);
        }
    }
    CHECK(ht->count == 10);
    CHECK(ht_search(ht, "not-there") == NULL);

    printf("size=%d count=%d\n", ht->size, ht->count);
    ht_del_hash_table(ht);

    printf(failures == 0 ? "All tests passed\n" : "%d test(s) failed\n", failures);
    return failures != 0;
}
