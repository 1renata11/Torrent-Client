#include "piece_storage.h"
#include <iostream>

PieceStorage::PieceStorage(const TorrentFile& tf, const std::filesystem::path& outputDirectory, int num): outputDirectory_(outputDirectory), tf_(tf), savedCount(0), mask("0000000000000000")
{
    outputDirectory_/=(tf.name);
    F.open(outputDirectory_, std::ios::binary|std::ios::out);
    F.seekp(tf.length-1);
    F.write("", 1);
    for (int i=0; i<num; i++)
    {
        remainPieces_.emplace(std::make_shared<Piece>(i, tf.pieceLength, tf.pieceHashes[i]));
    }
    num_=num;
}

PiecePtr PieceStorage::GetNextPieceToDownload() {
    std::unique_lock lock(mutex_);
    if (remainPieces_.size()!=0)
    {
        PiecePtr p = remainPieces_.front();
        remainPieces_.pop();
        return p;
    }
    return nullptr;
}

void PieceStorage::PieceProcessed(const PiecePtr& piece)
{
    std::unique_lock lock(mutex_);
    SavePieceToDisk(piece);
}

bool PieceStorage::QueueIsEmpty() const {
    std::unique_lock lock(mutex_);
    return remainPieces_.empty();
}

size_t PieceStorage::TotalPiecesCount() const {
    return num_;
}

size_t PieceStorage::PiecesSavedToDiscCount() const
{
    std::unique_lock lock(mutex_);
    return savedCount;
}

void PieceStorage::CloseOutputFile()
{
    std::unique_lock lock(mutex_);
    F.close();
}

const std::vector<size_t>& PieceStorage::GetPiecesSavedToDiscIndices() const
{
    std::unique_lock lock(mutex_);
    return GetPiecesSavedToDiscIndices_;
}

size_t PieceStorage::PiecesInProgressCount() const
{
    std::unique_lock lock(mutex_);
    return num_-remainPieces_.size()-savedCount;

}

std::string PieceStorage::GetMask()
{
    std::unique_lock lock(mutex_);
    return mask;
}

void PieceStorage::SavePieceToDisk(const PiecePtr& piece) {
    std::cout << "MESSAGE BEFORE LOCK" << std::endl;
    std::cout << "MESSAGE AFTER LOCK!!!!" << std::endl;
    // Эта функция будет переопределена при запуске вашего решения в проверяющей системе
    // Вместо сохранения на диск там пока что будет проверка, что часть файла скачалась правильно
    size_t position=piece->GetIndex()*tf_.pieceLength;
    std::cout << "FILE WRITER IS " << F.is_open() << std::endl;
    if (tf_.pieceHashes[piece->GetIndex()]!=piece->GetHash()) {std::cout << "Hash doesn't match" << std::endl; piece->Reset(); remainPieces_.push(piece); return;}
    F.seekp(position);
    F.write((const char*)(piece->GetData()).c_str(), (piece->GetData()).size());
    savedCount++;
    std::cout << "SavedCount is " << savedCount << std::endl;
    GetPiecesSavedToDiscIndices_.push_back(piece->GetIndex());
    std::cout << "Downloaded piece " << piece->GetIndex() << std::endl;
}


