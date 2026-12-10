#include <HuffmanNode.h>
#include <unordered_map>
#include <string>

using namespace std;

void generateCodes(Node* root, string code, unordered_map<char, string>& codes)
{
    // Base case: Check if root is nullptr
    if(root==NULL)return;

    // Check if current node is a leaf node
    if(root->left==NULL && root->right==NULL){
    // Store its character and corresponding code
    codes[root->ch]=code;
    return;
    }


    // Recursively traverse left with '0'
    generateCodes(root->left,code+"0",codes);
    // Recursively traverse right with '1'
    generateCodes(root->right,code+"1",codes);
}