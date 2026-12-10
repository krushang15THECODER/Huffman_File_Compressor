#ifndef HUFFMAN_NODE_H
#define HUFFMAN_NODE_H

#include <bits/stdc++.h>
using namespace std;

struct Node {
    char ch;
    int freq;
    Node* left;
    Node* right;

    Node(char x, int h) {
        ch = x;
        freq = h;
        left = nullptr;
        right = nullptr;
    }
};

#endif