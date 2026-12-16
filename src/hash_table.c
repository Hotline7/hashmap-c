#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash_table.h"
#include "prime.h"

#define HT_PRIME_1 151
#define HT_PRIME_2 163
#define HT_INITIAL_BASE_SIZE 50

// Marker left in a bucket whose item was deleted, so probe chains stay intact.
static ht_item HT_DELETED_ITEM = {NULL, NULL};

static void ht_resize_up(ht_hash_table* ht);
static void ht_resize_down(ht_hash_table* ht);

// Allocation helpers that abort instead of returning NULL.
static void* xmalloc(size_t size)
{
    void* p = malloc(size);
    if (p == NULL)
    {
        fprintf(stderr, "hash_table: out of memory\n");
        abort();
    }
    return p;
}

static void* xcalloc(size_t n, size_t size)
{
    void* p = calloc(n, size);
    if (p == NULL)
    {
        fprintf(stderr, "hash_table: out of memory\n");
        abort();
    }
    return p;
}

// Portable strdup (strdup is POSIX, not C99).
static char* ht_strdup(const char* s)
{
    size_t len = strlen(s) + 1;
    char* copy = xmalloc(len);
    memcpy(copy, s, len);
    return copy;
}

static ht_item* ht_new_item(const char* k, const char* v)
{
    ht_item* i = xmalloc(sizeof(ht_item));
    i->key = ht_strdup(k);
    i->value = ht_strdup(v);
    return i;
}

static void ht_del_item(ht_item* i)
{
    free(i->key);
    free(i->value);
    free(i);
}

static ht_hash_table* ht_new_sized(const int base_size)
{
    ht_hash_table* ht = xmalloc(sizeof(ht_hash_table));
    ht->base_size = base_size;
    ht->size = next_prime(ht->base_size);
    ht->count = 0;
    ht->items = xcalloc((size_t)ht->size, sizeof(ht_item*));
    return ht;
}

ht_hash_table* ht_new(void)
{
    return ht_new_sized(HT_INITIAL_BASE_SIZE);
}

void ht_del_hash_table(ht_hash_table* ht)
{
    for (int i = 0; i < ht->size; i++)
    {
        ht_item* item = ht->items[i];
        if (item != NULL && item != &HT_DELETED_ITEM)
        {
            ht_del_item(item);
        }
    }
    free(ht->items);
    free(ht);
}

// Hash Function (Horner's method, reduced mod m at every step so it never overflows)
static int ht_hash(const char* s, const int a, const int m)
{
    long long hash = 0;
    for (const unsigned char* p = (const unsigned char*)s; *p != '\0'; p++)
    {
        hash = (hash * a + *p) % m;
    }
    return (int)hash;
}

// Double hashing. The step is in [1, num_buckets - 1]; since num_buckets is
// prime, the first num_buckets attempts visit every bucket exactly once.
static int ht_get_hash(const char* s, const int num_buckets, const int attempt)
{
    const int hash_a = ht_hash(s, HT_PRIME_1, num_buckets);
    const int hash_b = ht_hash(s, HT_PRIME_2, num_buckets - 1);
    const long long step = (long long)hash_b + 1;
    return (int)((hash_a + (long long)attempt * step) % num_buckets);
}

void ht_insert(ht_hash_table* ht, const char* key, const char* value)
{
    const int load = ht->count * 100 / ht->size;
    if (load > 70)
    {
        ht_resize_up(ht);
    }

    int target = -1;    // first deleted bucket seen, reused if the key is new
    for (int i = 0; i < ht->size; i++)
    {
        const int index = ht_get_hash(key, ht->size, i);
        ht_item* cur_item = ht->items[index];
        if (cur_item == NULL)
        {
            if (target == -1)
            {
                target = index;
            }
            break;
        }
        if (cur_item == &HT_DELETED_ITEM)
        {
            if (target == -1)
            {
                target = index;
            }
            continue;
        }
        if (strcmp(cur_item->key, key) == 0)
        {
            // Key exists: replace its value.
            char* new_value = ht_strdup(value);
            free(cur_item->value);
            cur_item->value = new_value;
            return;
        }
    }

    // Load is kept below 100%, so a free or deleted bucket always exists.
    ht->items[target] = ht_new_item(key, value);
    ht->count++;
}

// Returns the index of key's bucket, or -1 if the key is not in the table.
static int ht_find_index(ht_hash_table* ht, const char* key)
{
    for (int i = 0; i < ht->size; i++)
    {
        const int index = ht_get_hash(key, ht->size, i);
        ht_item* item = ht->items[index];
        if (item == NULL)
        {
            return -1;
        }
        if (item != &HT_DELETED_ITEM && strcmp(item->key, key) == 0)
        {
            return index;
        }
    }
    return -1;
}

char* ht_search(ht_hash_table* ht, const char* key)
{
    const int index = ht_find_index(ht, key);
    return index == -1 ? NULL : ht->items[index]->value;
}

void ht_delete(ht_hash_table* ht, const char* key)
{
    const int load = ht->count * 100 / ht->size;
    if (load < 10)
    {
        ht_resize_down(ht);
    }

    const int index = ht_find_index(ht, key);
    if (index == -1)
    {
        return;
    }
    ht_del_item(ht->items[index]);
    ht->items[index] = &HT_DELETED_ITEM;
    ht->count--;
}

static void ht_resize(ht_hash_table* ht, const int base_size)
{
    if (base_size < HT_INITIAL_BASE_SIZE)
    {
        return;
    }

    ht_hash_table* new_ht = ht_new_sized(base_size);
    for (int i = 0; i < ht->size; i++)
    {
        ht_item* item = ht->items[i];
        if (item != NULL && item != &HT_DELETED_ITEM)
        {
            ht_insert(new_ht, item->key, item->value);
        }
    }

    ht->base_size = new_ht->base_size;
    ht->count = new_ht->count;

    // To delete new_ht, we give it ht's size and items
    const int tmp_size = ht->size;
    ht->size = new_ht->size;
    new_ht->size = tmp_size;

    ht_item** tmp_items = ht->items;
    ht->items = new_ht->items;
    new_ht->items = tmp_items;

    ht_del_hash_table(new_ht);
}

static void ht_resize_up(ht_hash_table* ht)
{
    const int new_size = ht->base_size * 2;
    ht_resize(ht, new_size);
}

static void ht_resize_down(ht_hash_table* ht)
{
    const int new_size = ht->base_size / 2;
    ht_resize(ht, new_size);
}
