#pragma once

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <queue>
#include <cstdint>
#include <limits>
#include <algorithm>

using namespace std;

namespace huffman
{

struct Node
{
    uint64_t freq;
    unsigned char ch;
    unsigned char minSymbol;
    Node* left;
    Node* right;
};

bool isLeaf(Node* node)
{
    return node->left == nullptr && node->right == nullptr;
}

void destroyTree(Node* root)
{
    if(root == nullptr) return;

    destroyTree(root->left);
    destroyTree(root->right);

    delete root;
}

struct Compare
{
    bool operator()(const Node* a, const Node* b) const
    {
        if(a->freq != b->freq)
            return a->freq > b->freq;

        return a->minSymbol > b->minSymbol;
    }
};

Node* buildTree(const array<uint64_t, 256>& frequency)
{
    priority_queue<Node*, vector<Node*>, Compare> pq;

    for(int i = 0; i < 256; i++)
    {
        if(frequency[i] > 0)
        {
            Node* node = new Node{
                frequency[i],
                static_cast<unsigned char>(i),
                static_cast<unsigned char>(i),
                nullptr,
                nullptr
            };

            pq.push(node);
        }
    }

    while(pq.size() > 1)
    {
        Node* left = pq.top();
        pq.pop();

        Node* right = pq.top();
        pq.pop();

        Node* parent = new Node{
            left->freq + right->freq,
            0,
            min(left->minSymbol, right->minSymbol),
            left,
            right
        };

        pq.push(parent);
    }

    if(pq.empty())
        return nullptr;

    return pq.top();
}

void generateCodes(
    Node* root,
    string code,
    array<string, 256>& codes
)
{
    if(root == nullptr) return;

    if(isLeaf(root))
    {
        codes[root->ch] = code.empty() ? "0" : code;
        return;
    }

    generateCodes(root->left, code + "0", codes);
    generateCodes(root->right, code + "1", codes);
}

void serializeTree(
    Node* root,
    vector<unsigned char>& data
)
{
    if(isLeaf(root))
    {
        data.push_back(1);
        data.push_back(root->ch);
        return;
    }

    data.push_back(0);

    serializeTree(root->left, data);
    serializeTree(root->right, data);
}

Node* deserializeTree(
    const vector<unsigned char>& data,
    size_t& position,
    bool& valid
)
{
    if(position >= data.size())
    {
        valid = false;
        return nullptr;
    }

    unsigned char marker = data[position++];

    if(marker == 1)
    {
        if(position >= data.size())
        {
            valid = false;
            return nullptr;
        }

        unsigned char ch = data[position++];

        return new Node{
            0, ch, ch, nullptr, nullptr
        };
    }

    if(marker != 0)
    {
        valid = false;
        return nullptr;
    }

    Node* root = new Node{
        0, 0, 0, nullptr, nullptr
    };

    root->left = deserializeTree(data, position, valid);

    if(!valid)
    {
        destroyTree(root);
        return nullptr;
    }

    root->right = deserializeTree(data, position, valid);

    if(!valid)
    {
        destroyTree(root);
        return nullptr;
    }

    root->minSymbol = min(
        root->left->minSymbol,
        root->right->minSymbol
    );

    return root;
}

void packBits(
    const string& encoded,
    vector<unsigned char>& bytes
)
{
    unsigned char byte = 0;
    int bitCount = 0;

    for(char bit : encoded)
    {
        byte = (byte << 1) | (bit - '0');

        bitCount++;

        if(bitCount == 8)
        {
            bytes.push_back(byte);
            byte = 0;
            bitCount = 0;
        }
    }

    if(bitCount > 0)
    {
        byte = byte << (8 - bitCount);
        bytes.push_back(byte);
    }
}

bool writeU32(ofstream& fout, uint32_t value)
{
    for(int i = 0; i < 4; i++)
    {
        fout.put(static_cast<char>(value & 0xFF));
        value >>= 8;
    }

    return static_cast<bool>(fout);
}

bool writeU64(ofstream& fout, uint64_t value)
{
    for(int i = 0; i < 8; i++)
    {
        fout.put(static_cast<char>(value & 0xFF));
        value >>= 8;
    }

    return static_cast<bool>(fout);
}

bool readU32(ifstream& fin, uint32_t& value)
{
    value = 0;

    for(int i = 0; i < 4; i++)
    {
        int byte = fin.get();

        if(byte == EOF)
            return false;

        value |= static_cast<uint32_t>(
            static_cast<unsigned char>(byte)
        ) << (8 * i);
    }

    return true;
}

bool readU64(ifstream& fin, uint64_t& value)
{
    value = 0;

    for(int i = 0; i < 8; i++)
    {
        int byte = fin.get();

        if(byte == EOF)
            return false;

        value |= static_cast<uint64_t>(
            static_cast<unsigned char>(byte)
        ) << (8 * i);
    }

    return true;
}

bool compressFile(
    const string& inputFile,
    const string& outputFile
)
{
    ifstream fin(inputFile, ios::binary);

    if(!fin)
    {
        cout << "Cannot open input file.\n";
        return false;
    }

    vector<unsigned char> input;

    char ch;

    while(fin.get(ch))
    {
        input.push_back(static_cast<unsigned char>(ch));
    }

    if(fin.bad())
    {
        cout << "Error reading input file.\n";
        return false;
    }

    fin.close();

    array<uint64_t, 256> frequency{};

    for(unsigned char c : input)
    {
        frequency[c]++;
    }

    Node* root = buildTree(frequency);

    array<string, 256> codes;

    if(root != nullptr)
    {
        generateCodes(root, "", codes);
    }

    string encoded;

    for(unsigned char c : input)
    {
        encoded += codes[c];
    }

    vector<unsigned char> packed;

    packBits(encoded, packed);

    vector<unsigned char> treeData;

    if(root != nullptr)
    {
        serializeTree(root, treeData);
    }

    ofstream fout(outputFile, ios::binary);

    if(!fout)
    {
        cout << "Cannot create output file.\n";
        destroyTree(root);
        return false;
    }

    const char magic[] = {'H', 'U', 'F', '1'};

    fout.write(magic, 4);

    bool success = writeU64(
        fout,
        static_cast<uint64_t>(input.size())
    );

    success = success && writeU32(
        fout,
        static_cast<uint32_t>(treeData.size())
    );

    if(success && !treeData.empty())
    {
        fout.write(
            reinterpret_cast<const char*>(treeData.data()),
            static_cast<streamsize>(treeData.size())
        );
    }

    if(success && !packed.empty())
    {
        fout.write(
            reinterpret_cast<const char*>(packed.data()),
            static_cast<streamsize>(packed.size())
        );
    }

    success = success && static_cast<bool>(fout);

    fout.close();

    success = success && static_cast<bool>(fout);

    destroyTree(root);

    if(!success)
    {
        cout << "Error writing compressed file.\n";
        return false;
    }

    cout << "Compression successful!\n";
    cout << "Original size: " << input.size() << " bytes\n";
    cout << "Compressed file size: ";

    ifstream check(outputFile, ios::binary | ios::ate);

    if(check)
        cout << check.tellg() << " bytes\n";

    return true;
}

bool decompressFile(
    const string& inputFile,
    const string& outputFile
)
{
    ifstream fin(inputFile, ios::binary);

    if(!fin)
    {
        cout << "Cannot open compressed file.\n";
        return false;
    }

    char magic[4];

    fin.read(magic, 4);

    if(!fin || string(magic, 4) != "HUF1")
    {
        cout << "Invalid Huffman file.\n";
        return false;
    }

    uint64_t originalSize;
    uint32_t treeSize;

    if(!readU64(fin, originalSize) ||
       !readU32(fin, treeSize))
    {
        cout << "Invalid file header.\n";
        return false;
    }

    if(treeSize > 1024)
    {
        cout << "Invalid Huffman tree size.\n";
        return false;
    }

    if(originalSize > numeric_limits<size_t>::max())
    {
        cout << "File is too large for this system.\n";
        return false;
    }

    vector<unsigned char> treeData(treeSize);

    if(treeSize > 0)
    {
        fin.read(
            reinterpret_cast<char*>(treeData.data()),
            static_cast<streamsize>(treeSize)
        );

        if(!fin)
        {
            cout << "Incomplete Huffman tree data.\n";
            return false;
        }
    }

    vector<unsigned char> packed;

    char byte;

    while(fin.get(byte))
    {
        packed.push_back(static_cast<unsigned char>(byte));
    }

    if(fin.bad())
    {
        cout << "Error reading compressed data.\n";
        return false;
    }

    fin.close();

    if(originalSize == 0)
    {
        if(treeSize != 0 || !packed.empty())
        {
            cout << "Invalid empty-file representation.\n";
            return false;
        }
    }
    else if(treeSize == 0)
    {
        cout << "Missing Huffman tree.\n";
        return false;
    }

    Node* root = nullptr;

    if(treeSize > 0)
    {
        size_t position = 0;
        bool valid = true;

        root = deserializeTree(
            treeData,
            position,
            valid
        );

        if(!valid || root == nullptr ||
           position != treeData.size())
        {
            destroyTree(root);
            cout << "Invalid serialized Huffman tree.\n";
            return false;
        }
    }

    vector<unsigned char> decoded;

    decoded.reserve(static_cast<size_t>(originalSize));

    if(root != nullptr)
    {
        if(isLeaf(root))
        {
            decoded.assign(
                static_cast<size_t>(originalSize),
                root->ch
            );
        }
        else
        {
            Node* current = root;

            for(unsigned char b : packed)
            {
                for(int i = 7;
                    i >= 0 && decoded.size() < originalSize;
                    i--)
                {
                    int bit = (b >> i) & 1;

                    current = bit == 0
                        ? current->left
                        : current->right;

                    if(current == nullptr)
                    {
                        destroyTree(root);
                        cout << "Corrupted compressed data.\n";
                        return false;
                    }

                    if(isLeaf(current))
                    {
                        decoded.push_back(current->ch);
                        current = root;
                    }
                }

                if(decoded.size() == originalSize)
                    break;
            }
        }
    }

    if(decoded.size() != originalSize)
    {
        destroyTree(root);
        cout << "Decompression failed: incomplete data.\n";
        return false;
    }

    destroyTree(root);

    ofstream fout(outputFile, ios::binary);

    if(!fout)
    {
        cout << "Cannot create decompressed file.\n";
        return false;
    }

    if(!decoded.empty())
    {
        fout.write(
            reinterpret_cast<const char*>(decoded.data()),
            static_cast<streamsize>(decoded.size())
        );
    }

    fout.close();

    if(!fout)
    {
        cout << "Error writing decompressed file.\n";
        return false;
    }

    cout << "Decompression successful!\n";
    cout << "Restored size: " << decoded.size() << " bytes\n";

    return true;
}

}