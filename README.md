# Hash Table in C

A string-to-string hash table written from scratch in C, using open addressing with double hashing, tombstone deletion and automatic resizing.

## Features
- Insert, search and delete by string key
- Inserting an existing key updates its value
- Collisions resolved with double hashing
- Grows and shrinks automatically, always to a prime number of slots
- Test suite runs under Valgrind with no leaks and no memory errors

## Build and run
Requires `gcc` and `make`. `make check` also needs `valgrind`.

```bash
make run      # build and run the tests
make check    # run the tests under valgrind
make clean    # remove compiled files
```

## Usage
```c
ht_hash_table *ht = ht_new();

ht_insert(ht, "cat", "meow");
ht_insert(ht, "cat", "purr");       // updates the value

char *sound = ht_search(ht, "cat"); // "purr", or NULL if not found

ht_delete(ht, "cat");
ht_del_hash_table(ht);              // frees everything
```

The table stores its own copies of keys and values. `ht_search` returns a pointer to the table's copy, so the caller must not free it.

## How it works
**Hashing.** Each string is treated as a number in a prime base, with every character as one digit, so `"cat"` and `"act"` hash differently. The remainder is taken after every step to keep the numbers small.

**Collisions.** The first hash (base 151) picks the starting slot and the second (base 163) picks the step size. The step is always between 1 and `size - 1`. Because the size is prime, a probe sequence can reach every slot.

**Deletion.** A deleted slot is marked with a tombstone instead of being emptied. Emptying it would make searches stop too early and miss keys that had collided past that slot.

**Resizing.** Above 70% full, the table roughly doubles. Below 10% full, it roughly halves, but never goes under 53 slots. Every item is re-inserted, because its slot depends on the table size.

## Tests
`main.c` has 31 checks covering copied keys, empty strings, collisions, updates, deletion in the middle of probe chains, and growing to 1,000 keys and shrinking back down.

## Known limitations
- Tombstones do not count toward the load factor, so many inserts and deletes of different keys can use up the empty slots and make a search for a missing key loop forever.
- Keys must be plain ASCII.
- Reusing the first tombstone found can leave a duplicate if the same key is stored further along the chain.

## What I learned
- Assigning one pointer to another shares the same string, so the table has to copy the characters to own its data
- Every `malloc` needs one matching `free`, and the order matters: free what a struct points to before the struct
- Why deleting from an open-addressing table needs tombstones
- Why resizing means re-inserting every item instead of just making the array bigger

## Credits
Based on James Routley's [Write a hash table in C](https://github.com/jamesroutley/write-a-hash-table). I added my own string copying and a step size that can never equal the table size. The test suite and the first draft of this README were written with help from Claude.
