#pragma once
#include "HuffmanNode.h"
#include <unordered_map>
#include <string>

using namespace std;

string encode(const string& text, const unordered_map<char,string>& codes)
{
    string encoded;

    for(char ch : text)
    {
        // Find the Huffman code corresponding to ch
        encoded+=codes.at(ch);
        // Append it to encoded
    }

    return encoded;
}