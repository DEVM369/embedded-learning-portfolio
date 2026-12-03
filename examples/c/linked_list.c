#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    unsigned id;
    struct Node *next;
} Node;

/* The caller owns the list. Each new node has exactly one incoming link. */
static bool insert_sorted(Node **head, unsigned id)
{
    Node **link = head;
    while (*link && (*link)->id < id) link = &(*link)->next;
    if (*link && (*link)->id == id) return false;
    Node *node = malloc(sizeof *node);
    if (!node) return false;
    node->id = id;
    node->next = *link;
    *link = node;
    return true;
}

static bool remove_id(Node **head, unsigned id)
{
    Node **link = head;
    while (*link && (*link)->id != id) link = &(*link)->next;
    if (!*link) return false;
    Node *victim = *link;
    *link = victim->next;
    free(victim);
    return true;
}

static void show(const Node *head)
{
    for (const Node *p = head; p; p = p->next) printf("%u -> ", p->id);
    puts("end");
}

int main(void)
{
    Node *head = NULL;
    const unsigned input[] = {7, 2, 9, 5};
    bool ok = true;
    for (size_t i = 0; i < sizeof input / sizeof input[0]; ++i) {
        if (!insert_sorted(&head, input[i])) {
            fputs("insert failed\n", stderr);
            ok = false;
            break;
        }
    }
    show(head);
    if (ok) {
        ok = remove_id(&head, 2) && remove_id(&head, 7) && !remove_id(&head, 42);
        show(head);
    }
    while (head) remove_id(&head, head->id);
    return ok ? 0 : 1;
}
