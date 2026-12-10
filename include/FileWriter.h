#pragma once
#include <fstream>
#include <vector>

using namespace std;

void writeBinaryFile(const string& filename,
                     const vector<unsigned char>& bytes)
{
    // Open file in binary mode
    ofstream fout(filename,ios::binary);
    // Check whether file opened successfully
    if(!fout)
    {
        cout<<"THere is a problem in opening file";
        return;
    }
    // Write bytes into file
    fout.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    // Close file
    fout.close();
}