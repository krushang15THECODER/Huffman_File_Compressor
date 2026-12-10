#pragma once
#include <string>
#include <vector>

using namespace std;

vector<unsigned char> packBits(const string& encoded)
{
    vector<unsigned char> bytes;

    unsigned char byte = 0;
    int bitCount = 0;

    for(char bit : encoded)
    {
        // Shift byte and insert the current bit
        byte=(byte<<1)|(bit-'0');
        bitCount++;

        // Check whether we have collected 8 bits
        // If yes, push byte into vector
        if(bitCount==8){bytes.push_back(byte);
        byte=0;
        bitCount=0;
        }
        // Reset byte and bitCount

    }

    // Handle remaining bits if the last byte is incomplete
    if(bitCount > 0)
        {
            byte = byte << (8 - bitCount);
            bytes.push_back(byte);
        }
    return bytes;
}