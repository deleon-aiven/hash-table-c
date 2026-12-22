#include <stdlib.h>
#include <string.h>

#include "hash_table.h"

#define HT_PRIME_1 151

#define HT_PRIME_2 163

#define HT_INITIAL_SIZE 53

static ht_item HT_DELETED_ITEM = {
	NULL,
	NULL
};

/* ---------- Step 1: create and destroy ---------- */

/* Return a malloc'd copy of s.
 * TODO: malloc enough bytes (remember the +1 for '\0'), copy, return.
 * Return NULL if malloc fails. (Don't use strdup: writing it is the point.) */
static char *copy_string(const char *s) {
	char *c = malloc((strlen(s) + 1) * sizeof(char));
	if (c == NULL) {return NULL;}
	strcpy(c, s);
	return c;
}
static int is_prime(int x){

        if(x < 2){
                return 0;
        }

        if(x == 2){
                return 1;
        }
        if(x % 2 == 0){
                return 0;
        }
        for(int i = 3; (i * i) <= x; i += 2){
                if(x % i == 0){
                        return 0;
                }
        }
        return 1;

}

static int next_prime(int x){
        while(is_prime(x) == 0){
                x += 1;
        }
        return x;
}


/* Make a new item holding COPIES of k and v.
 * TODO: malloc one ht_item, fill key/value with copy_string, return it. */
static ht_item *ht_new_item(const char *k, const char *v) {
	ht_item *i = malloc(sizeof(ht_item));
	if(i == NULL){ return NULL;}

	i->key = copy_string(k);
	i->value = copy_string(v);

	return i;
}

/* Make an empty table with HT_INITIAL_SIZE slots.
 * TODO: malloc the struct, set size and count, and calloc the items array
 * (calloc so every slot starts as NULL = EMPTY). */
static ht_hash_table *ht_new_sized(int size){

        ht_hash_table *ht = malloc(sizeof(ht_hash_table));
        if(ht == NULL){ return NULL;}

        ht->count = 0;
	ht->used = 0;
        ht->size = next_prime(size);

        ht->items = calloc(ht->size, sizeof(ht_item *));
        if(ht->items == NULL){ free(ht); return NULL;}

        return ht;

}

ht_hash_table *ht_new(void) {
	ht_hash_table *ht = ht_new_sized(HT_INITIAL_SIZE);

	return ht;
}

/* Free one item: both strings, then the item itself. */
static void ht_del_item(ht_item *i) {
	free(i->key);
	free(i->value);
	free(i);
}

/* Free everything: every non-NULL item, then the items array, then the table.
 * TODO: loop over all `size` slots, not just `count` of them. Why? */
void ht_del_hash_table(ht_hash_table *ht) {

	for(int i = 0; i < ht->size; i++){
		if(ht->items[i] != NULL && ht->items[i] != &HT_DELETED_ITEM){
			ht_del_item(ht->items[i]);
		}
	}

	free(ht->items);

	free(ht);
}

/* ---------- Steps 2-4 come later (hashing, insert/search/delete, resize) ---------- */

static int ht_hash(int slotcount, const char *key, int base){
	long slot = 0;
	long basepower = 1;
	for(int i = strlen(key) - 1; i >= 0; i --){
		slot += (unsigned char)key[i] * basepower;
                slot = slot % slotcount;
                basepower = (basepower * base) % slotcount;
	}
	return slot;
}


static int ht_get_hash(int slotcount, const char *key, int i){

	int initial = ht_hash(slotcount, key , HT_PRIME_1);
	int stepcount = ht_hash(slotcount - 1, key , HT_PRIME_2) + 1;

	return (initial + (i * stepcount)) % slotcount ;
}


static void ht_resize(ht_hash_table *ht, int size){
        if(size < HT_INITIAL_SIZE){
                return;
        }

        ht_hash_table *ht2 = ht_new_sized(size);
        if(ht2 == NULL){ return; }

        for(int i = 0; i < ht->size; i ++){
                if(ht->items[i] != NULL && ht->items[i] != &HT_DELETED_ITEM){
                        ht_insert(ht2, ht->items[i]->key, ht->items[i]->value);
                }
        }

        int tempsize = ht2->size;

        int tempcount = ht2->count;

        ht_item **temparray = ht2->items;

        ht2->size = ht->size;
        ht2->count = ht->count;
        ht2->items = ht->items;


        ht->size = tempsize;
	ht->count = tempcount;
        ht->used = tempcount;
        ht->items = temparray;

        ht_del_hash_table(ht2);

}

void ht_insert(ht_hash_table *ht, const char *key, const char *value){

	if ((ht->used * 100) / ht->size > 70) {
                if ((ht->count * 100) / ht->size > 35)
                        ht_resize(ht, ht->size * 2);
                else
                        ht_resize(ht, ht->size);   /* same size, clears tombstones */
        }

        ht_item *item = ht_new_item(key, value);
        if(NULL == item){ return;}
        int i = 0;
        int slot = ht_get_hash(ht->size, key, i);
        while(ht->items[slot] != NULL && ht->items[slot] != &HT_DELETED_ITEM && strcmp(ht->items[slot]->key, key) != 0){
                i++;
                slot = ht_get_hash(ht->size, key, i);
        }

        if(ht->items[slot] == NULL || ht->items[slot] == &HT_DELETED_ITEM){
                if (ht->items[slot] == NULL) ht->used += 1;   /* new slot, not a reused tombstone */
                ht->items[slot] = item;
                ht->count += 1;
        } else{
                ht_del_item(ht->items[slot]);
                ht->items[slot] = item;
        }

}



char *ht_search(ht_hash_table *ht, const char *key) {

	int i = 0;
	int slot = ht_get_hash(ht->size, key, i);

	while(ht->items[slot] != NULL && ( (ht->items[slot] == &HT_DELETED_ITEM) || strcmp(ht->items[slot]->key, key) != 0)){
		i++;
		slot = ht_get_hash(ht->size, key , i);
	}

	if(ht->items[slot] == NULL){
		return NULL;
	}

	return ht->items[slot]->value;
}

void ht_delete(ht_hash_table *ht, const char *key) {
	if( ( (ht->count * 100) / ht->size) < 10){
		ht_resize(ht, ht->size / 2);
	}


	int i = 0;
        int slot = ht_get_hash(ht->size, key, i);

	while(ht->items[slot] != NULL && ( (ht->items[slot] == &HT_DELETED_ITEM) || strcmp(ht->items[slot]->key, key) != 0 )){
                i++;
                slot = ht_get_hash(ht->size, key , i);
        }

	if(ht->items[slot] != NULL){
		ht_del_item(ht->items[slot]);
		ht->items[slot] = &HT_DELETED_ITEM;
		ht->count -= 1;
	}

	return;
}

/* Temporary hook so main.c can test step 1 before insert exists.
 * Puts a new item directly into slot `index`. Remove this in step 3. */
void ht_debug_put(ht_hash_table *ht, int index, const char *k, const char *v) {
    ht->items[index] = ht_new_item(k, v);
    ht->count++;
}
