#pragma once
#include <fstream>
#include <vector>
#include <string>
#include <iostream>

using namespace std;

vector<unsigned char> readBinaryFile(const string& filename)
{
    vector<unsigned char> bytes;

    // Open file in binary mode
        ifstream fin(filename,ios::binary);
    // Check whether file opened successfully
    if(!fin){
        cout<<"FIle opening problem";
        return bytes;
    }
    // Find file size
    fin.seekg(0, ios::end);
    int size = fin.tellg();
    // Return to beginning
    fin.seekg(0, ios::beg);
    // Resize vector according to file size
bytes.resize(size);
    // Read bytes into vector
    fin.read(reinterpret_cast<char*>(bytes.data()), size);

    return bytes;
}