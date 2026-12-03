#include <stdbool.h>
#include <stdio.h>

typedef struct Node {
    int id;
    struct Node *left, *right;
} Node;

static bool insert(Node **root, Node *node)
{
    while (*root) {
        if (node->id == (*root)->id) return false;
        root = node->id < (*root)->id ? &(*root)->left : &(*root)->right;
    }
    *root = node;
    return true;
}

static void inorder(const Node *root)
{
    if (!root) return;
    inorder(root->left);
    printf(" %d", root->id);
    inorder(root->right);
}

static bool trace(const Node *root, int id)
{
    printf("search %d:", id);
    while (root) {
        printf(" %d", root->id);
        if (id == root->id) { puts(" found"); return true; }
        root = id < root->id ? root->left : root->right;
    }
    puts(" missing");
    return false;
}

int main(void)
{
    int ids[] = {8, 3, 10, 1, 6, 14, 4};
    Node nodes[sizeof ids / sizeof ids[0]] = {0};
    Node *root = NULL;
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
        nodes[i].id = ids[i];
        if (!insert(&root, &nodes[i])) return 1;
    }
    printf("inorder:");
    inorder(root);
    putchar('\n');
    return trace(root, 4) && !trace(root, 7) ? 0 : 1;
}
