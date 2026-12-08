#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int hash(const char *key, int table_size) {
    unsigned int h = 0;
    // A function that takes a key and adds the ASCII values together and returns the sum modulo the table size
    while (*key) {
        h += *key;
        key++;
    }
    return h % table_size;
}

typedef struct Node {
    // Default key size is 50 chars
    char key[50];
    int value;
    struct Node *next;
} Node;

typedef struct {
    Node **table;
    int table_size;
} Hashtable;


void init_ht(Hashtable *ht, int table_size) {
    // Initialize the hashtable's "table_size" based on given hashtable argument 
    ht->table_size = table_size;

    // Allocate memory for the hashtable based on table_size multiplied by sizeof(Node *)
    ht->table = malloc(sizeof(Node *) * table_size);
    if (ht->table == NULL) {printf("malloc failed lol"); return;} 

    for (int i = 0; i<table_size; i++) {
        ht->table[i] = NULL;
    }
}

void insert(Hashtable *ht, const char *key, int value) {
    // Calculate the index for the key using the hash function
    unsigned int index = hash(key, ht->table_size);
    Node *current = ht->table[index];

    // Allocate memory for a new node and check for successful allocation
    Node *new = malloc(sizeof(Node));
    if (new == NULL) {printf("malloc failed lol"); return;} 

    // Copy the string value and value into the new node.
    strcpy(new->key, key);
    new->value = value;

    while (current != NULL) {
        // If the key of the current node matches the key to be inserted, update the value of the current node and free the new node.
        if (strcmp(current->key, key) == 0) {
            current->value = value;
            free(new);
            return;
        }
        current = current->next;
    }
    // Have the new node point to itself and then have the index point to the new node.
    new->next = ht->table[index];
    ht->table[index] = new;
}

void delete(Hashtable *ht, const char *key) {
    unsigned int index = hash(key, ht->table_size);
    Node *current = ht->table[index];
    Node *prev = NULL;
    // Walk the hashtable and remove all nodes with a matching key.
    while (current != NULL) {
        // If the key of the current node matches the key to be deleted, re-map the previous node to the next node and free the current node
        if (strcmp(current->key, key) == 0) {
            if (prev == NULL) {
                ht->table[index] = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }
}

int *lookup(Hashtable *ht, const char *key) { 
    // Calculate the index for the key using the hash function
    unsigned int index = hash(key, ht->table_size);
    Node *current = ht->table[index];

    while (current != NULL) {
        // If the key of the current node matches the key to be looked up, return the value of the current node.
        if (strcmp(current->key, key) == 0) {
            return &current->value;
        }
        current = current->next;
    }
    return NULL;
}

void update(Hashtable *ht, const char *key, int new_value) { 
    // Calculate the index for the key using the hash function
    unsigned int index = hash(key, ht->table_size);
    Node *current = ht->table[index];

    while (current != NULL) {
        // If the key of the current node matches the key to be looked up, update the value of the current node.
        if (strcmp(current->key, key) == 0) {
            current->value = new_value;
            return;
        }
        current = current->next;
    }
    printf("Key not found in hashtable.\n");
}

void free_ht(Hashtable *ht) {
    for (int index = 0; index < ht->table_size; index++) {
        Node *current = ht->table[index];
        while (current != NULL) {
            Node *temp = current;
            current = current->next;
            free(temp);
        }
    }
    free(ht->table);
    ht->table = NULL;
}