/*
 * Tests for hash_table.c
 *
 * hash_table.c has no main() and no header, so it is included directly.
 *
 * Build & run:
 *
 *   gcc -Wall test_hash_table.c -o test_hash_table
 *   ./test_hash_table
 */
#include "hash_table.c"

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(cond) do {                                                   \
    tests_run++;                                                           \
    if (!(cond)) {                                                         \
        tests_failed++;                                                    \
        printf("  FAIL %s:%d: %s\n", __func__, __LINE__, #cond);           \
    }                                                                      \
} while (0)

#define RUN(test) do { printf("%s\n", #test); test(); } while (0)

/* lookup() returns a pointer to the value, or NULL if the key is missing.
 * Return -1 for missing so a failed lookup is a test FAIL, not a crash. */
static int lookup_int(Hashtable *ht, const char *key) {
    int *v = lookup(ht, key);
    return v ? *v : -1;
}

/* hash_table.c has no free function yet, so the tests clean up themselves. */
static void free_ht(Hashtable *ht) {
    for (int i = 0; i < ht->table_size; i++) {
        Node *n = ht->table[i];
        while (n) {
            Node *next = n->next;
            free(n);
            n = next;
        }
    }
    free(ht->table);
    ht->table = NULL;
}

static int bucket_len(Hashtable *ht, const char *key) {
    int len = 0;
    for (Node *n = ht->table[hash(key, ht->table_size)]; n; n = n->next) len++;
    return len;
}

/* ---------- hash ---------- */

static void test_hash_sums_ascii_mod_size(void) {
    /* 'a' + 'b' + 'c' = 97 + 98 + 99 = 294 */
    CHECK(hash("abc", 10) == 294 % 10);
    CHECK(hash("abc", 7) == 294 % 7);
}

static void test_hash_empty_string_is_zero(void) {
    CHECK(hash("", 10) == 0);
}

static void test_hash_anagrams_collide(void) {
    CHECK(hash("ab", 10) == hash("ba", 10));
}

static void test_hash_always_in_range(void) {
    const char *keys[] = {"", "a", "hello", "zzzzzzzzzz", "The quick brown fox"};
    for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) {
        CHECK(hash(keys[i], 13) < 13);
    }
}

/* ---------- init ---------- */

static void test_init_sets_size_and_empty_buckets(void) {
    Hashtable ht;
    init_ht(&ht, 16);
    CHECK(ht.table_size == 16);
    CHECK(ht.table != NULL);
    int all_null = 1;
    for (int i = 0; i < 16; i++) if (ht.table[i] != NULL) all_null = 0;
    CHECK(all_null);
    free_ht(&ht);
}

/* ---------- insert / lookup ---------- */

static void test_insert_then_lookup(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "name", 42);
    CHECK(lookup(&ht, "name") != NULL);
    CHECK(lookup_int(&ht, "name") == 42);
    free_ht(&ht);
}

static void test_lookup_missing_returns_null(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    CHECK(lookup(&ht, "nope") == NULL);
    insert(&ht, "yes", 1);
    CHECK(lookup(&ht, "nope") == NULL);
    free_ht(&ht);
}

static void test_insert_many_distinct_keys(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "apple", 1);
    insert(&ht, "banana", 2);
    insert(&ht, "cherry", 3);
    CHECK(lookup_int(&ht, "apple") == 1);
    CHECK(lookup_int(&ht, "banana") == 2);
    CHECK(lookup_int(&ht, "cherry") == 3);
    free_ht(&ht);
}

static void test_collision_both_keys_retrievable(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);   /* same bucket as "ba" */
    insert(&ht, "ba", 2);
    CHECK(bucket_len(&ht, "ab") == 2);
    CHECK(lookup_int(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ba") == 2);
    free_ht(&ht);
}

static void test_lookup_does_not_modify_table(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);   /* "ba" is now head of the bucket */
    unsigned int idx = hash("ab", 10);
    Node *head_before = ht.table[idx];
    lookup(&ht, "ab");      /* "ab" is the second node in the chain */
    CHECK(ht.table[idx] == head_before);
    CHECK(bucket_len(&ht, "ab") == 2);
    free_ht(&ht);
}

static void test_lookup_missing_in_nonempty_bucket_keeps_bucket(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    lookup(&ht, "ba");      /* same bucket, but not present */
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_duplicate_insert_newest_wins(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "k", 1);
    insert(&ht, "k", 2);
    CHECK(lookup_int(&ht, "k") == 2);
    free_ht(&ht);
}

/* ---------- update ---------- */

static void test_update_existing_key(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "score", 10);
    update(&ht, "score", 99);
    CHECK(lookup_int(&ht, "score") == 99);
    free_ht(&ht);
}

static void test_update_key_deeper_in_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);
    update(&ht, "ab", 100);  /* "ab" is the second node */
    CHECK(bucket_len(&ht, "ab") == 2);
    CHECK(lookup_int(&ht, "ba") == 2);
    CHECK(lookup_int(&ht, "ab") == 100);
    free_ht(&ht);
}

static void test_update_missing_key_leaves_table_intact(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    update(&ht, "ba", 5);    /* prints "Key not found" */
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup(&ht, "ba") == NULL);
    free_ht(&ht);
}

/* ---------- delete ---------- */

static void test_delete_only_key(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "name", 42);
    delete(&ht, "name");
    CHECK(lookup(&ht, "name") == NULL);
    CHECK(ht.table[hash("name", 10)] == NULL);
    free_ht(&ht);
}

static void test_delete_head_of_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);    /* head */
    delete(&ht, "ba");
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup(&ht, "ba") == NULL);
    CHECK(lookup_int(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_delete_tail_of_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);    /* tail */
    insert(&ht, "ba", 2);
    delete(&ht, "ab");
    CHECK(bucket_len(&ht, "ba") == 1);
    CHECK(lookup(&ht, "ab") == NULL);
    CHECK(lookup_int(&ht, "ba") == 2);
    free_ht(&ht);
}

static void test_delete_missing_key_is_noop(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    delete(&ht, "ghost");    /* empty bucket */
    insert(&ht, "ab", 1);
    delete(&ht, "ba");       /* same bucket, not present */
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_delete_does_not_touch_other_buckets(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "a", 1);     /* 97 % 10 = 7 */
    insert(&ht, "b", 2);     /* 98 % 10 = 8 */
    delete(&ht, "a");
    CHECK(lookup(&ht, "a") == NULL);
    CHECK(lookup_int(&ht, "b") == 2);
    free_ht(&ht);
}

/* ---------- README usage example ---------- */

static void test_readme_example(void) {
    /* README says lookup after delete "Returns 42"; it should return NULL. */
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "name", 42);
    delete(&ht, "name");
    CHECK(lookup(&ht, "name") == NULL);
    free_ht(&ht);
}

int main(void) {
    RUN(test_hash_sums_ascii_mod_size);
    RUN(test_hash_empty_string_is_zero);
    RUN(test_hash_anagrams_collide);
    RUN(test_hash_always_in_range);

    RUN(test_init_sets_size_and_empty_buckets);

    RUN(test_insert_then_lookup);
    RUN(test_lookup_missing_returns_null);
    RUN(test_insert_many_distinct_keys);
    RUN(test_collision_both_keys_retrievable);
    RUN(test_lookup_does_not_modify_table);
    RUN(test_lookup_missing_in_nonempty_bucket_keeps_bucket);
    RUN(test_duplicate_insert_newest_wins);

    RUN(test_update_existing_key);
    RUN(test_update_key_deeper_in_chain);
    RUN(test_update_missing_key_leaves_table_intact);

    RUN(test_delete_only_key);
    RUN(test_delete_head_of_chain);
    RUN(test_delete_tail_of_chain);
    RUN(test_delete_missing_key_is_noop);
    RUN(test_delete_does_not_touch_other_buckets);

    RUN(test_readme_example);

    printf("\n%d checks, %d failed\n", tests_run, tests_failed);
    return tests_failed ? 1 : 0;
}
