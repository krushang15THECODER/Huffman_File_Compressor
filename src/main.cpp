// #include<bits/stdc++.h>
// using namespace std;
// int main(){
//     string text;
//     cout<<"Enter text:  ";
//     getline(cin, text);

//     unordered_map<char,int>f;
//    for(char ch : text)
//     {
//         f[ch]++;
//     }


//     cout<<setw(15)<<"Character"<<setw(15)<<"Frequency"<<endl;
//     for(auto w : f)
//     {
//         cout<<setw(15)<<w.first<<setw(15)<<w.second<<endl;
//     }




// }
#include <iostream>
#include <string>
#include "HuffmanCompressor.h"

using namespace std;

int main(int argc, char* argv[])
{
    if(argc != 4)
    {
        cout << "Huffman File Compressor\n\n";

        cout << "Usage:\n\n";

        cout << "Compress:\n";
        cout << "main.exe compress input.txt output.huf\n\n";

        cout << "Decompress:\n";
        cout << "main.exe decompress input.huf output.txt\n";

        return 1;
    }

    string operation = argv[1];
    string inputFile = argv[2];
    string outputFile = argv[3];

    if(operation == "compress")
    {
        huffman::compressFile(inputFile, outputFile);
    }
    else if(operation == "decompress")
    {
        huffman::decompressFile(inputFile, outputFile);
    }
    else
    {
        cout << "Invalid operation.\n";
        return 1;
    }

    return 0;
}