// #include<MinHeap.h>

// Node* buildHuffmanTree(unordered_map<char,int>f){
//     if(f.empty())
//     return nullptr;
//     for(auto i:f)
//     {
//         Node* temp=new Node(i.first,i.second);
//         p.push(temp);
//     }
//     while(p.size()>1)
//     {
//         Node* x=p.top();
//         p.pop();
//         Node* y=p.top();
//         p.pop();
//         Node* z=new Node('\0',(*x).freq+(*y).freq);
//          z->left=x;
//         z->right=y;
//         p.push(z);
       
//     }

//     return p.top();
// }



#ifndef HUFFMANTREE_H
#define HUFFMANTREE_H

#include <unordered_map>
#include <queue>
#include <vector>

#include "HuffmanNode.h"
#include "MinHeap.h"
using namespace std;
inline Node* buildHuffmanTree(const unordered_map<char, int>& f)
{
    if(f.empty())
        return nullptr;

    priority_queue<Node*, vector<Node*>, Compare> p;

    for(auto i : f)
    {
        Node* temp = new Node(i.first, i.second);
        p.push(temp);
    }

    while(p.size() > 1)
    {
        Node* x = p.top();
        p.pop();

        Node* y = p.top();
        p.pop();

        Node* z = new Node('\0', x->freq + y->freq);

        z->left = x;
        z->right = y;

        p.push(z);
    }

    return p.top();
}

#endif