#include "byte_tools.h"
#include "piece.h"
#include "torrent_file.h"
#include <iostream>
#include <algorithm>

namespace {
constexpr size_t BLOCK_SIZE = 1 << 14;
}

Piece::Piece(size_t index, size_t length, std::string hash):index_(index), length_(length), hash_(hash)
{
    for (int i=0; i<length; i+=BLOCK_SIZE) {
        Block block;
        block.offset = i;
        block.piece = index;
        block.status = Block::Status::Missing;
        block.length = BLOCK_SIZE;
        blocks_.push_back(block);
    }
}

bool Piece::HashMatches() const
{
    std::string s;
    for (int i=0; i<blocks_.size(); i++)
    {
        s+=blocks_[i].data;
    }
    if (CalculateSHA1(s)==hash_) return true;
    return false;
}

Block* Piece::FirstMissingBlock()
{
    for (int i=0; i<blocks_.size(); i++)
    {
        if (blocks_[i].status==Block::Status::Missing)
        {return &blocks_[i];}
    }
    return nullptr;
}

size_t Piece::GetIndex() const
{
    return index_;
}

void Piece::SaveBlock(size_t blockOffset, std::string data)
{
    blocks_[blockOffset/BLOCK_SIZE].piece=index_;
    blocks_[blockOffset/BLOCK_SIZE].offset=blockOffset;
    blocks_[blockOffset/BLOCK_SIZE].length=BLOCK_SIZE;
    blocks_[blockOffset/BLOCK_SIZE].status=Block::Status::Retrieved;
    blocks_[blockOffset/BLOCK_SIZE].data=data;

}

bool Piece::AllBlocksRetrieved() const
{
    bool flag = true;
    int r=0, p=0, m=0;
    for (int i=0; i<blocks_.size(); i++)
    {
        if (blocks_[i].status==Block::Status::Retrieved) {r++;}
        if (blocks_[i].status!=Block::Status::Retrieved) {flag=false;}
        if (blocks_[i].status==Block::Status::Pending) {p++;}
        if (blocks_[i].status==Block::Status::Missing) {m++;}
    }
    std::cout << "Retrieved blocks " << r <<  " Pending blocks " << p << " Missing blocks " << m << std::endl;
    return flag;
}

std::string Piece::GetData() const
{
    std::string s;
    for (int i=0; i<blocks_.size(); i++)
    {
        s+=blocks_[i].data;
    }
    return s;
}

std::string Piece::GetDataHash() const
{
    std::string s = Piece::GetData();
    std::string hs = CalculateSHA1(s);
    return hs;
}

const std::string& Piece::GetHash() const
{
    return hash_;
}

size_t Piece::GetLength()
{
    return length_;
}

void Piece::Reset()
{
    for (int i=0; i<blocks_.size(); i++)
    {
        blocks_[i].status=Block::Status::Missing;
        blocks_[i].data.clear();
    }
}