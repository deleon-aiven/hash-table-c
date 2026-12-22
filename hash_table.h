#ifndef HASH_TABLE_H
#define HASH_TABLE_H

/* One key/value pair. Both strings are owned by the item (malloc'd copies). */
typedef struct {
    char *key;
    char *value;
} ht_item;

/* The table: an array of POINTERS to items. A NULL slot means EMPTY. */
typedef struct {
    int size;        /* number of slots (M in CPS305 notation) */
    int count;       /* number of items currently stored */
    int used; /*items + tombstones */
    ht_item **items; /* array of size `size`, each entry NULL or an ht_item* */
} ht_hash_table;

/* Step 1: create and destroy */
ht_hash_table *ht_new(void);
void ht_del_hash_table(ht_hash_table *ht);

/* Step 3: the API (later) */
void ht_insert(ht_hash_table *ht, const char *key, const char *value);
char *ht_search(ht_hash_table *ht, const char *key);
void ht_delete(ht_hash_table *ht, const char *key);

#endif
