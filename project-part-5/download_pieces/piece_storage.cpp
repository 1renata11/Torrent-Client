#include "piece_storage.h"
#include <iostream>

PieceStorage::PieceStorage(const TorrentFile& tf)
{
    for (int i=0; i<tf.pieceHashes.size(); i++)
    {
        remainPieces_.emplace(std::make_shared<Piece>(i, tf.pieceLength, tf.pieceHashes[i]));
    }
    num_=tf.pieceHashes.size();
}

PiecePtr PieceStorage::GetNextPieceToDownload() {
    PiecePtr p = remainPieces_.front();
    return p;
}

void PieceStorage::PieceProcessed(const PiecePtr& piece)
{
    while (!remainPieces_.empty())
    {
        remainPieces_.pop();
    }
    SavePieceToDisk(piece);
}

bool PieceStorage::QueueIsEmpty() const {
    return remainPieces_.empty();
}

size_t PieceStorage::TotalPiecesCount() const {
    return num_;
}

void PieceStorage::SavePieceToDisk(PiecePtr piece) {
    // Эта функция будет переопределена при запуске вашего решения в проверяющей системе
    // Вместо сохранения на диск там пока что будет проверка, что часть файла скачалась правильно
    std::cout << "Downloaded piece " << piece->GetIndex() << std::endl;
    std::cerr << "Clear pieces list, don't want to download all of them" << std::endl;
    while (!remainPieces_.empty()) {
        remainPieces_.pop();
    }
}
