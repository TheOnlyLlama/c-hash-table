# C Hash Table

A hash table implementation in C built from scratch using malloc and my struggling brain cells. Note: the test file was written by Claude code.

## Features
- Hash function using character summation
- Collision handling via linked list chaining
- Table size configurable at initialization

## Status 
WIP
Currently implemented:
- [x] Hashing function
- [x] Table initialization
- [x] Insert (C)
- [x] Lookup (R)
- [x] Update (U)
- [x] Delete (D)
- [x] Free/Empty

## Usage

```c
Hashtable ht;
init_ht(&ht, 10);
insert(&ht, "name", 42);
delete(&ht, "name");
int *value = lookup(&ht, "name"); // Returns NULL
free_ht(&ht);
```

## Build
```bash
gcc hash_table.c -o hash_table
```
