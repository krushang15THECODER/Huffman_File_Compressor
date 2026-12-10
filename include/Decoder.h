#pragma once
#include "HuffmanNode.h"
#include <string>

using namespace std;

string decode(const string& encoded, Node* root)
{
    string decoded;

    Node* current = root;

    for(char bit : encoded)
    {
        // Move left or right based on the bit
        if(bit=='0') current=current->left;
        else current=current->right;
        // Check whether current is a leaf
        if(current->left==NULL && current->right==NULL){
            decoded+=current->ch;
            current= root;
        }
        // If leaf, append character and return to root
    }

    return decoded;
}