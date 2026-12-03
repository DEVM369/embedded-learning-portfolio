#include <stdbool.h>
#include <stdio.h>

enum { NODES = 6 };
typedef unsigned char Graph[NODES][NODES];

/* Mark before recursing so the cycle A-B-D-C-A terminates. */
static void dfs(Graph graph, int current, bool seen[NODES])
{
    seen[current] = true;
    printf(" %c", 'A' + current);
    for (int next = 0; next < NODES; ++next)
        if (graph[current][next] && !seen[next]) dfs(graph, next, seen);
}

static void shortest_hops(Graph graph, int start, int distance[NODES])
{
    int queue[NODES];
    size_t read = 0, write = 0;
    for (int i = 0; i < NODES; ++i) distance[i] = -1;
    queue[write++] = start;
    distance[start] = 0;
    while (read < write) {
        int current = queue[read++];
        for (int next = 0; next < NODES; ++next) {
            if (graph[current][next] && distance[next] < 0) {
                distance[next] = distance[current] + 1;
                queue[write++] = next;
            }
        }
    }
}

int main(void)
{
    Graph graph = {
        {0, 1, 1, 0, 0, 0}, /* A */
        {1, 0, 0, 1, 0, 0}, /* B */
        {1, 0, 0, 1, 0, 0}, /* C */
        {0, 1, 1, 0, 1, 0}, /* D */
        {0, 0, 0, 1, 0, 0}, /* E */
        {0, 0, 0, 0, 0, 0}  /* F */
    };
    bool seen[NODES] = {false};
    int distance[NODES];
    printf("DFS:");
    dfs(graph, 0, seen);
    putchar('\n');
    shortest_hops(graph, 0, distance);
    printf("hops:");
    for (int i = 0; i < NODES; ++i) printf(" %c=%d", 'A' + i, distance[i]);
    putchar('\n');
    return seen[5] || distance[4] != 3 || distance[5] != -1;
}
