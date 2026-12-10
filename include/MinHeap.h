// #include<HuffmanNode.h>
// #include <queue>
// #include <vector>

// struct Compare {
//     bool operator()(const Node* a, const Node* b) {
        
//         return a->freq > b->freq; 
//     }
// };

// priority_queue<Node*,vector<Node*>,Compare>p;

#ifndef MINHEAP_H
#define MINHEAP_H

#include <queue>
#include <vector>
#include "HuffmanNode.h"

struct Compare {
    bool operator()(const Node* a, const Node* b) const {
        if(a->freq == b->freq)
            return a->ch > b->ch;

        return a->freq > b->freq;
    }
};

#endif