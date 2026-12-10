#include <iostream>
#include <unordered_map>
#include "HuffmanTree.h"

using namespace std;

void deleteTree(Node* root)
{
    if(root == nullptr)
        return;

    deleteTree(root->left);
    deleteTree(root->right);

    delete root;
}

int main()
{
    unordered_map<char, int> f1 = {
        {'A', 5},
        {'B', 3},
        {'C', 2}
    };

    unordered_map<char, int> f2 = {
        {'X', 4},
        {'Y', 6}
    };

    // First tree
    Node* root1 = buildHuffmanTree(f1);

    cout << "First tree root frequency: "
         << root1->freq << endl;

    // Second tree
    Node* root2 = buildHuffmanTree(f2);

    cout << "Second tree root frequency: "
         << root2->freq << endl;

    // Empty input
    unordered_map<char, int> empty;

    Node* root3 = buildHuffmanTree(empty);

    cout << "Empty tree: "
         << (root3 == nullptr ? "Passed" : "Failed")
         << endl;

    deleteTree(root1);
    deleteTree(root2);
    deleteTree(root3);

    return 0;
}