#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_N 1000000
#define MAX_P 1000

int n;

int valid_dna(const char *s)
{
    for (int i = 0; s[i] != '\0'; i++)
    {
        if (s[i] != 'A' && s[i] != 'C' &&
            s[i] != 'G' && s[i] != 'T')
            return 0;
    }

    return 1;
}

// ----------------------------------------------------
// 2. COUNTING SORT
// ----------------------------------------------------

void counting_sort(
    int *input,
    int *output,
    int *rank,
    int k,
    int classes,
    int second,
    int *count
)
{
    memset(count, 0, (classes + 1) * sizeof(int));

    for (int i = 0; i < n; i++)
    {
        int pos = input[i];
        int key;

        if (second)
            key = (pos + k < n) ? rank[pos + k] + 1 : 0;
        else
            key = rank[pos] + 1;

        count[key]++;
    }

    for (int i = 1; i <= classes; i++)
        count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; i--)
    {
        int pos = input[i];
        int key;

        if (second)
            key = (pos + k < n) ? rank[pos + k] + 1 : 0;
        else
            key = rank[pos] + 1;

        output[--count[key]] = pos;
    }
}

// ----------------------------------------------------
// 3. SUFFIX ARRAY CONSTRUCTION
// PREFIX DOUBLING ALGORITHM
// ----------------------------------------------------

void build_suffix_array(char *S, int *SA)
{
    int *rank = malloc(n * sizeof(int));
    int *newrank = malloc(n * sizeof(int));
    int *temp = malloc(n * sizeof(int));
    int *count = malloc((n + 2) * sizeof(int));

    if (!rank || !newrank || !temp || !count)
    {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    // Initial character ranks:
    // A = 0, C = 1, G = 2, T = 3

    for (int i = 0; i < n; i++)
    {
        SA[i] = i;

        if (S[i] == 'A')
            rank[i] = 0;
        else if (S[i] == 'C')
            rank[i] = 1;
        else if (S[i] == 'G')
            rank[i] = 2;
        else
            rank[i] = 3;
    }

    int classes = 4;

    for (int k = 1; k < n; )
    {
        // Sort by second half
        counting_sort(
            SA, temp, rank, k,
            classes, 1, count
        );

        // Sort by first half
        counting_sort(
            temp, SA, rank, k,
            classes, 0, count
        );

        int new_classes = 1;

        newrank[SA[0]] = 0;

        for (int i = 1; i < n; i++)
        {
            int a = SA[i - 1];
            int b = SA[i];

            int a2 = (a + k < n) ? rank[a + k] : -1;
            int b2 = (b + k < n) ? rank[b + k] : -1;

            if (rank[a] != rank[b] || a2 != b2)
                new_classes++;

            newrank[b] = new_classes - 1;
        }

        for (int i = 0; i < n; i++)
            rank[i] = newrank[i];

        classes = new_classes;

        if (classes == n)
            break;

        if (k > n / 2)
            break;

        k *= 2;
    }

    free(rank);
    free(newrank);
    free(temp);
    free(count);
}

// ----------------------------------------------------
// 4. INTEGER COMPARATOR
// ----------------------------------------------------

int compare_ints(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    return (x > y) - (x < y);
}

// ----------------------------------------------------
// 5. COMPARE SUFFIX WITH PATTERN
// ----------------------------------------------------

int compare_suffix(
    char *S,
    int start,
    char *P,
    int m
)
{
    for (int i = 0; i < m; i++)
    {
        if (start + i >= n)
            return -1;

        if (S[start + i] < P[i])
            return -1;

        if (S[start + i] > P[i])
            return 1;
    }

    return 0;
}

// ----------------------------------------------------
// 6. FIND MATCHING SUFFIX RANGE
// USING TWO BINARY SEARCHES
// ----------------------------------------------------

void find_range(
    char *S,
    int *SA,
    char *P,
    int m,
    int *left,
    int *right
)
{
    int low = 0;
    int high = n;

    // Lower bound
    while (low < high)
    {
        int mid = low + (high - low) / 2;

        if (compare_suffix(S, SA[mid], P, m) < 0)
            low = mid + 1;
        else
            high = mid;
    }

    *left = low;

    // Upper bound
    high = n;

    while (low < high)
    {
        int mid = low + (high - low) / 2;

        if (compare_suffix(S, SA[mid], P, m) <= 0)
            low = mid + 1;
        else
            high = mid;
    }

    *right = low;
}

// ----------------------------------------------------
// 7. EXACT PATTERN MATCHING
// ----------------------------------------------------

int exact_matching(
    char *S,
    int *SA,
    char *P,
    int m,
    int *results
)
{
    if (m > n)
        return 0;

    int left, right;

    find_range(S, SA, P, m, &left, &right);

    int total = 0;

    for (int i = left; i < right; i++)
        results[total++] = SA[i];

    qsort(
        results,
        total,
        sizeof(int),
        compare_ints
    );

    return total;
}

// ----------------------------------------------------
// 8. VERIFY APPROXIMATE MATCH
// ----------------------------------------------------

int verify_match(
    char *S,
    int start,
    char *P,
    int m,
    int allowed
)
{
    int mismatches = 0;

    for (int i = 0; i < m; i++)
    {
        if (S[start + i] != P[i])
            mismatches++;

        if (mismatches > allowed)
            return 0;
    }

    return 1;
}

// ----------------------------------------------------
// 9. APPROXIMATE MATCHING
// PIGEONHOLE PRINCIPLE
// ----------------------------------------------------

int approximate_matching(
    char *S,
    int *SA,
    char *P,
    int m,
    int allowed,
    int *marks,
    int query_id,
    int *candidates,
    int *results
)
{
    if (m > n)
        return 0;

    int valid_positions = n - m + 1;

    // If all characters are allowed to mismatch,
    // every valid window is a match.

    if (allowed >= m)
    {
        for (int i = 0; i < valid_positions; i++)
            results[i] = i;

        return valid_positions;
    }

    int blocks = allowed + 1;
    int offset = 0;
    int candidate_count = 0;

    // Divide pattern into allowed + 1 blocks

    for (int b = 0; b < blocks; b++)
    {
        int block_length = m / blocks;

        if (b < m % blocks)
            block_length++;

        char block[MAX_P + 1];

        memcpy(block, P + offset, block_length);
        block[block_length] = '\0';

        int left, right;

        // Search each block exactly
        find_range(
            S, SA, block, block_length,
            &left, &right
        );

        // Generate possible full-pattern positions

        for (int i = left; i < right; i++)
        {
            int start = SA[i] - offset;

            if (start < 0 || start >= valid_positions)
                continue;

            // Remove duplicate candidates

            if (marks[start] != query_id)
            {
                marks[start] = query_id;

                candidates[candidate_count++] = start;
            }
        }

        offset += block_length;
    }

    int total = 0;

    // Verify every candidate

    for (int i = 0; i < candidate_count; i++)
    {
        int start = candidates[i];

        if (verify_match(S, start, P, m, allowed))
            results[total++] = start;
    }

    qsort(
        results,
        total,
        sizeof(int),
        compare_ints
    );

    return total;
}

// ----------------------------------------------------
// 10. NAIVE MATCHING FOR BENCHMARKING
// ----------------------------------------------------

int naive_matching(
    char *S,
    char *P,
    int allowed,
    int *results
)
{
    int m = strlen(P);
    int total = 0;

    if (m > n)
        return 0;

    for (int i = 0; i <= n - m; i++)
    {
        if (verify_match(S, i, P, m, allowed))
            results[total++] = i;
    }

    return total;
}

void display_results(int *results, int total)
{
    printf("[");

    for (int i = 0; i < total; i++)
    {
        printf("%d", results[i]);

        if (i < total - 1)
            printf(", ");
    }

    printf("]\n");
}

int main(void)
{
    char *S = malloc((MAX_N + 1) * sizeof(char));

    if (S == NULL)
    {
        printf("Memory allocation failed.\n");
        return 1;
    }

    printf("Enter reference DNA: ");

    if (scanf("%1000000s", S) != 1)
    {
        free(S);
        return 1;
    }

    n = strlen(S);

    if (n < 1 || !valid_dna(S))
    {
        printf("Invalid reference DNA sequence.\n");
        free(S);
        return 1;
    }

    int q;

    printf("Enter number of queries: ");

    if (scanf("%d", &q) != 1 || q < 1 || q > 10000)
    {
        printf("Invalid query count.\n");
        free(S);
        return 1;
    }

    int *SA = malloc(n * sizeof(int));
    int *results = malloc(n * sizeof(int));
    int *candidates = malloc(n * sizeof(int));
    int *marks = calloc(n, sizeof(int));

    if (!SA || !results || !candidates || !marks)
    {
        printf("Memory allocation failed.\n");

        free(S);
        free(SA);
        free(results);
        free(candidates);
        free(marks);

        return 1;
    }

    clock_t start_time = clock();

    build_suffix_array(S, SA);

    clock_t end_time = clock();

    double preprocessing_time =
        1000.0 * (end_time - start_time) / CLOCKS_PER_SEC;

    printf("\nSuffix Array constructed successfully.\n");
    printf("Preprocessing time: %.3f ms\n",
           preprocessing_time);

    long long grand_total = 0;

    char first_pattern[MAX_P + 1] = "";
    char first_mode = 'E';
    int first_allowed = 0;
    int have_first_query = 0;

    for (int query = 1; query <= q; query++)
    {
        char mode;
        char P[MAX_P + 1];
        int allowed = 0;

        printf("\nQuery %d\n", query);

        printf("Enter query (E pattern / A pattern k): ");

        if (scanf(" %c %1000s", &mode, P) != 2)
        {
            printf("Invalid query input.\n");
            break;
        }

        int m = strlen(P);

        if (mode == 'A' || mode == 'a')
        {
            if (scanf("%d", &allowed) != 1 ||
                allowed < 0 || allowed > 3)
            {
                printf("Invalid mismatch limit.\n");
                continue;
            }
        }
        else if (mode != 'E' && mode != 'e')
        {
            printf("Invalid matching mode.\n");
            continue;
        }

        if (!valid_dna(P))
        {
            printf("Invalid query DNA pattern.\n");
            continue;
        }

        if (!have_first_query)
        {
            strcpy(first_pattern, P);
            first_mode = mode;
            first_allowed = allowed;
            have_first_query = 1;
        }

        int total;

        if (mode == 'E' || mode == 'e')
        {
            total = exact_matching(
                S, SA, P, m, results
            );
        }
        else
        {
            total = approximate_matching(
                S, SA, P, m, allowed,
                marks, query, candidates, results
            );
        }

        printf("Pattern: %s\n", P);

        printf("Matching positions: ");
        display_results(results, total);

        printf("Occurrences: %d\n", total);

        grand_total += total;
    }

    printf("\n================================\n");
    printf("TOTAL OCCURRENCES: %lld\n", grand_total);
    printf("================================\n");

    if (have_first_query)
    {
        int m = strlen(first_pattern);
        int optimized_total;
        int naive_total;

        printf("\n===== PERFORMANCE BENCHMARK =====\n");

        start_time = clock();

        if (first_mode == 'E' || first_mode == 'e')
        {
            optimized_total = exact_matching(
                S, SA, first_pattern, m, results
            );
        }
        else
        {
            optimized_total = approximate_matching(
                S, SA, first_pattern, m,
                first_allowed, marks, q + 1,
                candidates, results
            );
        }

        end_time = clock();

        double optimized_time =
            1000.0 * (end_time - start_time) / CLOCKS_PER_SEC;

        start_time = clock();

        naive_total = naive_matching(
            S, first_pattern, first_allowed, results
        );

        end_time = clock();

        double naive_time =
            1000.0 * (end_time - start_time) / CLOCKS_PER_SEC;

        printf("Reference length: %d\n", n);
        printf("Benchmark pattern: %s\n", first_pattern);

        printf("Optimized time: %.3f ms\n", optimized_time);
        printf("Naive time: %.3f ms\n", naive_time);

        printf("Optimized occurrences: %d\n", optimized_total);
        printf("Naive occurrences: %d\n", naive_total);

        if (optimized_total == naive_total)
            printf("Benchmark result: MATCHED\n");
        else
            printf("Benchmark result: MISMATCH - CHECK IMPLEMENTATION\n");
    }

    free(S);
    free(SA);
    free(results);
    free(candidates);
    free(marks);

    return 0;
}