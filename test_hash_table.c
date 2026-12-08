/*
 * Tests for hash_table.c
 *
 * hash_table.c has no main() and no header, so it is included directly.
 *
 * Build & run:
 *
 *   gcc -Wall -Wextra test_hash_table.c -o test_hash_table
 *   ./test_hash_table
 */
#include "hash_table.c"

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(cond) do {                                                   \
    checks_run++;                                                          \
    if (!(cond)) {                                                         \
        checks_failed++;                                                   \
        printf("  FAIL %s:%d: %s\n", __func__, __LINE__, #cond);           \
    }                                                                      \
} while (0)

#define RUN(test) do { printf("%s\n", #test); test(); } while (0)

/* ---------- helpers ---------- */

/* Return the value for key, or -1 if missing, so a failed lookup shows up
 * as a FAIL instead of a NULL dereference. */
static int lookup_int(Hashtable *ht, const char *key) {
    int *v = lookup(ht, key);
    return v ? *v : -1;
}

/* Number of nodes in the bucket that key hashes to. */
static int bucket_len(Hashtable *ht, const char *key) {
    int len = 0;
    for (Node *n = ht->table[hash(key, ht->table_size)]; n; n = n->next) len++;
    return len;
}

/* Total number of nodes in the whole table. */
static int total_nodes(Hashtable *ht) {
    int count = 0;
    for (int i = 0; i < ht->table_size; i++)
        for (Node *n = ht->table[i]; n; n = n->next) count++;
    return count;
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

static void test_hash_is_deterministic(void) {
    CHECK(hash("hello", 31) == hash("hello", 31));
}

static void test_hash_anagrams_collide(void) {
    CHECK(hash("ab", 10) == hash("ba", 10));
    CHECK(hash("listen", 97) == hash("silent", 97));
}

static void test_hash_always_in_range(void) {
    const char *keys[] = {"", "a", "hello", "zzzzzzzzzz", "The quick brown fox"};
    for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) {
        CHECK(hash(keys[i], 13) < 13);
        CHECK(hash(keys[i], 1) == 0);
    }
}

/* ---------- init ---------- */

static void test_init_sets_size_and_empty_buckets(void) {
    Hashtable ht;
    init_ht(&ht, 16);
    CHECK(ht.table_size == 16);
    CHECK(ht.table != NULL);
    CHECK(total_nodes(&ht) == 0);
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

static void test_lookup_on_empty_table_returns_null(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    CHECK(lookup(&ht, "nope") == NULL);
    free_ht(&ht);
}

static void test_lookup_missing_returns_null(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "yes", 1);
    CHECK(lookup(&ht, "nope") == NULL);
    free_ht(&ht);
}

static void test_lookup_missing_in_same_bucket_returns_null(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    CHECK(lookup(&ht, "ba") == NULL);   /* same bucket, not present */
    CHECK(bucket_len(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_lookup_pointer_writes_through(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "counter", 1);
    int *v = lookup(&ht, "counter");
    CHECK(v != NULL);
    if (v) *v = 7;
    CHECK(lookup_int(&ht, "counter") == 7);
    free_ht(&ht);
}

static void test_insert_zero_and_negative_values(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "zero", 0);
    insert(&ht, "neg", -5);
    CHECK(lookup(&ht, "zero") != NULL && *lookup(&ht, "zero") == 0);
    CHECK(lookup(&ht, "neg") != NULL && *lookup(&ht, "neg") == -5);
    free_ht(&ht);
}

static void test_insert_many_distinct_keys(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "apple", 1);
    insert(&ht, "banana", 2);
    insert(&ht, "cherry", 3);
    CHECK(total_nodes(&ht) == 3);
    CHECK(lookup_int(&ht, "apple") == 1);
    CHECK(lookup_int(&ht, "banana") == 2);
    CHECK(lookup_int(&ht, "cherry") == 3);
    free_ht(&ht);
}

static void test_collision_both_keys_retrievable(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);   /* same bucket as "ab" */
    CHECK(bucket_len(&ht, "ab") == 2);
    CHECK(lookup_int(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ba") == 2);
    free_ht(&ht);
}

static void test_single_bucket_table_holds_everything(void) {
    Hashtable ht;
    init_ht(&ht, 1);   /* every key collides */
    char key[8];
    for (int i = 0; i < 100; i++) {
        snprintf(key, sizeof key, "k%d", i);
        insert(&ht, key, i);
    }
    CHECK(total_nodes(&ht) == 100);
    int all_found = 1;
    for (int i = 0; i < 100; i++) {
        snprintf(key, sizeof key, "k%d", i);
        if (lookup_int(&ht, key) != i) all_found = 0;
    }
    CHECK(all_found);
    free_ht(&ht);
}

static void test_duplicate_insert_overwrites_without_new_node(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "k", 1);
    insert(&ht, "k", 2);
    CHECK(lookup_int(&ht, "k") == 2);
    CHECK(bucket_len(&ht, "k") == 1);
    free_ht(&ht);
}

static void test_duplicate_insert_deeper_in_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);   /* "ab" is now second in the chain */
    insert(&ht, "ab", 3);
    CHECK(bucket_len(&ht, "ab") == 2);
    CHECK(lookup_int(&ht, "ab") == 3);
    CHECK(lookup_int(&ht, "ba") == 2);
    free_ht(&ht);
}

static void test_longest_key_that_fits(void) {
    /* key[50] holds 49 chars plus the terminator. */
    char key[50];
    memset(key, 'x', 49);
    key[49] = '\0';
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, key, 123);
    CHECK(lookup_int(&ht, key) == 123);
    free_ht(&ht);
}

/* ---------- update ---------- */

static void test_update_existing_key(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "score", 10);
    update(&ht, "score", 99);
    CHECK(lookup_int(&ht, "score") == 99);
    CHECK(total_nodes(&ht) == 1);
    free_ht(&ht);
}

static void test_update_key_deeper_in_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    insert(&ht, "ba", 2);
    update(&ht, "ab", 100);   /* "ab" is the second node */
    CHECK(bucket_len(&ht, "ab") == 2);
    CHECK(lookup_int(&ht, "ba") == 2);
    CHECK(lookup_int(&ht, "ab") == 100);
    free_ht(&ht);
}

static void test_update_missing_key_does_not_insert(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);
    printf("  (expect a \"Key not found\" message next)\n  ");
    update(&ht, "ba", 5);
    CHECK(lookup(&ht, "ba") == NULL);
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ab") == 1);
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
    insert(&ht, "ba", 2);   /* head */
    delete(&ht, "ba");
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup(&ht, "ba") == NULL);
    CHECK(lookup_int(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_delete_tail_of_chain(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "ab", 1);   /* tail */
    insert(&ht, "ba", 2);
    delete(&ht, "ab");
    CHECK(bucket_len(&ht, "ba") == 1);
    CHECK(lookup(&ht, "ab") == NULL);
    CHECK(lookup_int(&ht, "ba") == 2);
    free_ht(&ht);
}

static void test_delete_middle_of_chain(void) {
    Hashtable ht;
    init_ht(&ht, 1);        /* one bucket: chain is c -> b -> a */
    insert(&ht, "a", 1);
    insert(&ht, "b", 2);
    insert(&ht, "c", 3);
    delete(&ht, "b");
    CHECK(total_nodes(&ht) == 2);
    CHECK(lookup(&ht, "b") == NULL);
    CHECK(lookup_int(&ht, "a") == 1);
    CHECK(lookup_int(&ht, "c") == 3);
    free_ht(&ht);
}

static void test_delete_missing_key_is_noop(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    delete(&ht, "ghost");   /* empty bucket */
    insert(&ht, "ab", 1);
    delete(&ht, "ba");      /* same bucket, not present */
    CHECK(bucket_len(&ht, "ab") == 1);
    CHECK(lookup_int(&ht, "ab") == 1);
    free_ht(&ht);
}

static void test_delete_twice_is_safe(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "k", 1);
    delete(&ht, "k");
    delete(&ht, "k");
    CHECK(lookup(&ht, "k") == NULL);
    CHECK(total_nodes(&ht) == 0);
    free_ht(&ht);
}

static void test_delete_does_not_touch_other_buckets(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "a", 1);    /* 97 % 10 = 7 */
    insert(&ht, "b", 2);    /* 98 % 10 = 8 */
    delete(&ht, "a");
    CHECK(lookup(&ht, "a") == NULL);
    CHECK(lookup_int(&ht, "b") == 2);
    free_ht(&ht);
}

static void test_reinsert_after_delete(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "k", 1);
    delete(&ht, "k");
    insert(&ht, "k", 2);
    CHECK(lookup_int(&ht, "k") == 2);
    CHECK(bucket_len(&ht, "k") == 1);
    free_ht(&ht);
}

/* ---------- free ---------- */

static void test_free_empty_table(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    free_ht(&ht);           /* must not crash */
    CHECK(ht.table == NULL);
}

static void test_free_populated_table_with_chains(void) {
    Hashtable ht;
    init_ht(&ht, 3);
    char key[8];
    for (int i = 0; i < 50; i++) {
        snprintf(key, sizeof key, "k%d", i);
        insert(&ht, key, i);
    }
    CHECK(total_nodes(&ht) == 50);
    free_ht(&ht);           /* must not crash; run under a leak checker to confirm */
    CHECK(ht.table == NULL);
}

/* ---------- README usage example ---------- */

static void test_readme_example(void) {
    Hashtable ht;
    init_ht(&ht, 10);
    insert(&ht, "name", 42);
    delete(&ht, "name");
    int *value = lookup(&ht, "name");
    CHECK(value == NULL);   /* README: "Returns NULL" */
    free_ht(&ht);
}

int main(void) {
    RUN(test_hash_sums_ascii_mod_size);
    RUN(test_hash_empty_string_is_zero);
    RUN(test_hash_is_deterministic);
    RUN(test_hash_anagrams_collide);
    RUN(test_hash_always_in_range);

    RUN(test_init_sets_size_and_empty_buckets);

    RUN(test_insert_then_lookup);
    RUN(test_lookup_on_empty_table_returns_null);
    RUN(test_lookup_missing_returns_null);
    RUN(test_lookup_missing_in_same_bucket_returns_null);
    RUN(test_lookup_pointer_writes_through);
    RUN(test_insert_zero_and_negative_values);
    RUN(test_insert_many_distinct_keys);
    RUN(test_collision_both_keys_retrievable);
    RUN(test_single_bucket_table_holds_everything);
    RUN(test_duplicate_insert_overwrites_without_new_node);
    RUN(test_duplicate_insert_deeper_in_chain);
    RUN(test_longest_key_that_fits);

    RUN(test_update_existing_key);
    RUN(test_update_key_deeper_in_chain);
    RUN(test_update_missing_key_does_not_insert);

    RUN(test_delete_only_key);
    RUN(test_delete_head_of_chain);
    RUN(test_delete_tail_of_chain);
    RUN(test_delete_middle_of_chain);
    RUN(test_delete_missing_key_is_noop);
    RUN(test_delete_twice_is_safe);
    RUN(test_delete_does_not_touch_other_buckets);
    RUN(test_reinsert_after_delete);

    RUN(test_free_empty_table);
    RUN(test_free_populated_table_with_chains);

    RUN(test_readme_example);

    printf("\n%d checks, %d failed\n", checks_run, checks_failed);
    return checks_failed ? 1 : 0;
}
