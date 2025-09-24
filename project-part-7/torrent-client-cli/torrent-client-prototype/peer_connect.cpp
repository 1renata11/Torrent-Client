#include "byte_tools.h"
#include "peer_connect.h"
#include "message.h"
#include "tcp_connect.h"
#include <iostream>
#include <sstream>
#include <utility>
#include <cassert>

using namespace std::chrono_literals;

std::string IntToBytes(int n)
{
    int n4=n&(256-1);
    int n3=n&(256*256-256);
    n3>>=8;
    int n2=n&(256*256*256-256*256);
    n2>>=16;
    int n1=n&(256*256*256*256-256*256*256);
    n1>>=24;
    std::string s;
    s+=char(n1);
    s+=char(n2);
    s+=char(n3);
    s+=char(n4);
    return s;
}

PeerPiecesAvailability::PeerPiecesAvailability()
{
    bitfield_=std::string();
}

PeerPiecesAvailability::PeerPiecesAvailability(std::string bitfield)
{
    bitfield_=bitfield;
}

bool PeerPiecesAvailability::IsPieceAvailable(size_t pieceIndex) const
{
    if (bitfield_[pieceIndex/8]&1<<(7-pieceIndex%8)) return true;
    return false;
}

void PeerPiecesAvailability::SetPieceAvailability(size_t pieceIndex)
{
    bitfield_[pieceIndex/8]|=1<<(7-pieceIndex%8);
}

size_t PeerPiecesAvailability::Size() const
{
    return bitfield_.size()*8;
}

PeerConnect::PeerConnect(const Peer& peer, const TorrentFile &tf, std::string selfPeerId, PieceStorage& pieceStorage):tf_(tf), selfPeerId_(selfPeerId),
                                                                                                                      socket_(peer.ip, peer.port, 1s, 1s), choked_(true), terminated_(false), pieceStorage_(pieceStorage), pieceInProgress_(nullptr), pendingBlock_(false), failed_(true) {
}

void PeerConnect::Run() {
    terminated_ = false;
    while (!terminated_) {
        if (EstablishConnection()) {
            std::cout << "Connection established to peer" << std::endl;
            try
            {
                MainLoop();
            }
            catch (std::runtime_error& e)
            {
                if (pieceInProgress_) {pieceInProgress_->Reset(); pieceStorage_.remainPieces_.push(pieceInProgress_);}
                throw e;
            }
            catch (std::exception& e)
            {
                if (pieceInProgress_) {pieceInProgress_->Reset(); pieceStorage_.remainPieces_.push(pieceInProgress_);}
                throw e;
            }
        } else {
            std::cerr << "Cannot establish connection to peer" << std::endl;
            Terminate();
        }
    }
}

void PeerConnect::Terminate() {
    std::cerr << "Terminate" << std::endl;
    terminated_ = true;
}

bool PeerConnect::Failed() const {
    return failed_;
}

void PeerConnect::PerformHandshake() {
    char t = 19;
    std::string hn = "00000000";
    for (int i=0; i<8; i++)
    {
        hn[i]=0;
    }
    std::string s;
    s+=t;
    s+="BitTorrent protocol"+hn+tf_.infoHash+selfPeerId_;
    socket_.EstablishConnection();
    socket_.SendData(s);
    std::string h =socket_.ReceiveData(68);
    peerId_=h.substr(48);
    if (tf_.infoHash!=h.substr(28, 20)) throw std::runtime_error("Wrong infoHash");
}

bool PeerConnect::EstablishConnection() {
    try {
        PerformHandshake();
        ReceiveBitfield();
        SendInterested();
        return true;
    } catch (const std::exception& e) {
        failed_=true;
        std::cerr << "Failed to establish connection with peer " << socket_.GetIp() << ":" <<
                  socket_.GetPort() << " -- " << e.what() << std::endl;
        return false;
    }
}

void PeerConnect::ReceiveBitfield() {
    std::cout<<"Receiving bitfield" << std::endl;
    std::string s = socket_.ReceiveData();
    if (s[0]==1) {std::cout<<"Received bitfield" << std::endl; choked_=false;}
    if (s[0]==5) {std::cout<<"Received bitfield" << std::endl; piecesAvailability_=PeerPiecesAvailability(s.substr(1));}
    if (s[0]!=1 and s[0]!=5) {
        throw std::runtime_error("Wrong message");
    }
}

void PeerConnect::SendInterested() {
    std::cout << "Sending interested" << std::endl;
    Message m;
    m.id=MessageId::Interested;
    m.messageLength=1;
    m.payload=std::string();
    std::string s =m.ToString();
    socket_.SendData(s);
    std::cout << "Sent interested" << std::endl;
}

void PeerConnect::RequestPiece() {
    std::cout << "Requesting piece" << std::endl;
    if (pieceInProgress_==nullptr) {pieceInProgress_=pieceStorage_.GetNextPieceToDownload();}
    if (pieceInProgress_==nullptr) throw std::runtime_error("piece storage returned nullptr");
    auto block = (*pieceInProgress_).FirstMissingBlock();
    if (block == nullptr) throw std::runtime_error("block==nullptr");
    pendingBlock_ = true;
    block->status = Block::Status::Pending;
    std::string s = IntToBytes(block->piece) + IntToBytes(block->offset) + IntToBytes(block->length);
    Message m = Message::Init(MessageId::Request, s);
    std::string ss = m.ToString();
    socket_.SendData(ss);
    std::cout << "Requested piece " << std::endl;
}

void PeerConnect::MainLoop() {
    while (!terminated_) {
        std::cout << "aaaaaaa" << std::endl;
        std::string s = socket_.ReceiveData();
        Message m = Message::Parse(s);
        std::cout << (int) m.id << std::endl;
        if (m.id==MessageId::Have)
        {
            std::cout << "Message have " << std::endl;
            piecesAvailability_.SetPieceAvailability(BytesToInt(m.payload));
        }

        if (m.id==MessageId::Piece)
        {
            std::cout << "Message piece " << std::endl;

            (*pieceInProgress_).SaveBlock(BytesToInt(m.payload.substr(4, 4)), m.payload.substr(8));
            pendingBlock_ = false;
        }

        if (m.id==MessageId::Choke)
        {
            std::cout << "Message choke " << std::endl;
            choked_=true;
        }
        if (m.id==MessageId::Unchoke)
        {
            std::cout << "Message unchoke " << std::endl;
            choked_=false;
        }

        if (!choked_ && !pendingBlock_) {
            if (pieceInProgress_ == nullptr) pieceInProgress_=pieceStorage_.GetNextPieceToDownload();
            if (pieceInProgress_==nullptr) throw std::runtime_error("piece == nullptr");
            if ((*pieceInProgress_).AllBlocksRetrieved())
            {
                std::cout << "All blocks retrieved" << std::endl;
                pieceStorage_.PieceProcessed(pieceInProgress_);
                pieceInProgress_ = pieceStorage_.GetNextPieceToDownload();
                if (pieceInProgress_==nullptr) throw std::runtime_error("piece == nullptr");
            }
            RequestPiece();
        }
    }
}
