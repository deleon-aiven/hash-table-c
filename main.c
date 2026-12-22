#include <stdio.h>
#include <string.h>

#include "hash_table.h"

void ht_debug_put(ht_hash_table *ht, int index, const char *k, const char *v);

static int failures = 0;

static void check(int ok, const char *what) {
    printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

int main(void) {
    /* ---- Step 1 tests ---- */
    ht_hash_table *ht = ht_new();
    check(ht != NULL, "ht_new returns a table");
    if (ht == NULL) return 1;

    check(ht->size == 53, "size is 53");
    check(ht->count == 0, "count starts at 0");

    int all_null = 1;
    for (int i = 0; i < ht->size; i++)
        if (ht->items[i] != NULL) all_null = 0;
    check(all_null, "every slot starts NULL");

    char key[] = "cat";
    ht_debug_put(ht, 0, key, "meow");
    ht_debug_put(ht, 52, "", "empty key");   /* edge case: empty string */
    key[0] = 'b';                            /* change the caller's buffer... */

    check(ht->items[0] != NULL, "item created in slot 0");
    check(ht->items[0] && strcmp(ht->items[0]->key, "cat") == 0,
          "item kept its OWN copy of the key");
    check(ht->items[52] && strcmp(ht->items[52]->key, "") == 0,
          "empty-string key works");
    check(ht->count == 2, "count is 2");

    ht_del_hash_table(ht);   /* valgrind should report 0 leaks */


 /* ---- Step 3 tests: insert ---- */
    ht_hash_table *ht2 = ht_new();
    ht_insert(ht2, "cat", "meow");
    ht_insert(ht2, "dog", "woof");
    ht_insert(ht2, "cow", "moo");
    check(ht2->count == 3, "insert: count is 3 after 3 inserts");

    int found = 0;
    for (int i = 0; i < ht2->size; i++)
        if (ht2->items[i] && strcmp(ht2->items[i]->key, "dog") == 0 &&
            strcmp(ht2->items[i]->value, "woof") == 0)
            found = 1;
    check(found, "insert: \"dog\" -> \"woof\" is somewhere in the table");
    ht_del_hash_table(ht2);

    /* ---- Collisions: 40 keys in 53 slots ---- */
    ht_hash_table *ht3 = ht_new();
    char buf[16];
    for (int i = 0; i < 40; i++) {
        sprintf(buf, "key%d", i);
        ht_insert(ht3, buf, "v");
    }
    check(ht3->count == 40, "collisions: count is 40");

    int used = 0;
    for (int i = 0; i < ht3->size; i++)
        if (ht3->items[i]) used++;
    check(used == 40, "collisions: 40 different slots used (nothing overwritten)");
    ht_del_hash_table(ht3);

 /* ---- Search + delete ---- */
    ht_hash_table *t = ht_new();
    ht_insert(t, "cat", "meow");
    ht_insert(t, "dog", "woof");

    char *v = ht_search(t, "dog");
    check(v && strcmp(v, "woof") == 0, "search: finds dog -> woof");
    check(ht_search(t, "fish") == NULL, "search: missing key gives NULL");

    ht_delete(t, "dog");
    check(ht_search(t, "dog") == NULL, "delete: dog is gone");
    check(t->count == 1, "delete: count is 1");
    check(ht_search(t, "cat") != NULL, "delete: cat still there");
    ht_delete(t, "fish");   /* deleting a missing key must not crash */
    check(t->count == 1, "delete: missing key changes nothing");
    ht_del_hash_table(t);

    /* ---- The tombstone test: delete in the middle of collision chains ---- */
    ht_hash_table *t2 = ht_new();
    char k[16];
    for (int i = 0; i < 40; i++) { sprintf(k, "key%d", i); ht_insert(t2, k, "v"); }
    for (int i = 0; i < 40; i += 2) { sprintf(k, "key%d", i); ht_delete(t2, k); }

    int ok = 1;
    for (int i = 0; i < 40; i++) {
        sprintf(k, "key%d", i);
        char *r = ht_search(t2, k);
        if (i % 2 == 0 && r != NULL) ok = 0;   /* deleted: must be gone */
        if (i % 2 == 1 && r == NULL) ok = 0;   /* kept: must still be found */
    }
    check(ok, "tombstones: odd keys found, even keys gone");
    check(t2->count == 20, "tombstones: count is 20");
    ht_del_hash_table(t2);


    /* ---- Insert improvements ---- */
    ht_hash_table *t3 = ht_new();
    ht_insert(t3, "cat", "meow");
    ht_insert(t3, "cat", "purr");          /* same key again */
    char *c = ht_search(t3, "cat");
    check(c && strcmp(c, "purr") == 0, "update: cat now -> purr");
    check(t3->count == 1, "update: count still 1 (no duplicate)");

    ht_delete(t3, "cat");
    ht_insert(t3, "cat", "hiss");          /* should reuse the tombstone */
    c = ht_search(t3, "cat");
    check(c && strcmp(c, "hiss") == 0, "reuse: cat -> hiss after delete");
    check(t3->count == 1, "reuse: count is 1");
    ht_del_hash_table(t3);

    /* ---- Resize ---- */
    ht_hash_table *big = ht_new();
    char rk[16];
    for (int i = 0; i < 1000; i++) { sprintf(rk, "k%d", i); ht_insert(big, rk, "v"); }
    check(big->count == 1000, "resize: 1000 inserts, count is 1000");
    check(big->size > 1000, "resize: table grew past 1000 slots");

    int all_found = 1;
    for (int i = 0; i < 1000; i++) {
        sprintf(rk, "k%d", i);
        if (ht_search(big, rk) == NULL) all_found = 0;
    }
    check(all_found, "resize: every key still found after growing");

    int grown = big->size;
    for (int i = 0; i < 990; i++) { sprintf(rk, "k%d", i); ht_delete(big, rk); }
    check(big->count == 10, "resize: count is 10 after 990 deletes");
    check(big->size < grown, "resize: table shrank");
    check(big->size >= 53, "resize: never below 53");
    check(ht_search(big, "k995") != NULL, "resize: remaining keys still found");
    ht_del_hash_table(big);


  /* ---- Tombstone build-up ---- */
    ht_hash_table *ch = ht_new();
    char ck[16];
    for (int i = 0; i < 2000; i++) {
        sprintf(ck, "c%d", i);
        ht_insert(ch, ck, "v");
        ht_delete(ch, ck);
    }
    check(ht_search(ch, "nope") == NULL, "churn: missing key search ends");
    ht_del_hash_table(ch);



	printf("\n%d failure(s)\n", failures);




    return failures != 0;
}
