#include "byte_tools.h"
#include "peer_connect.h"
#include "message.h"
#include <iostream>
#include <sstream>
#include <utility>
#include <cassert>

using namespace std::chrono_literals;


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

PeerConnect::PeerConnect(const Peer& peer, const TorrentFile &tf, std::string selfPeerId):tf_(tf), selfPeerId_(selfPeerId),
socket_(peer.ip, peer.port, 300ms, 300ms), choked_(true), terminated_(false) {

}

void PeerConnect::Run() {
    while (!terminated_) {
        if (EstablishConnection()) {
            std::cout << "Connection established to peer" << std::endl;
            MainLoop();
        } else {
            std::cerr << "Cannot establish connection to peer" << std::endl;
            Terminate();
        }
    }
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
        std::cerr << "Failed to establish connection with peer " << socket_.GetIp() << ":" <<
            socket_.GetPort() << " -- " << e.what() << std::endl;
        return false;
    }
}

void PeerConnect::ReceiveBitfield() {
    std::string s = socket_.ReceiveData();
    if (s[0]==1) {choked_=false;}
    if (s[0]==5) {piecesAvailability_=PeerPiecesAvailability(s.substr(1));}
    if (s[0]!=1 and s[0]!=5) {
        throw std::runtime_error("Wrong message");
    }
}

void PeerConnect::SendInterested() {
    Message m;
    m.id=MessageId::Interested;
    m.messageLength=1;
    m.payload=std::string();
    std::string s =m.ToString();
    socket_.SendData(s);
}

void PeerConnect::Terminate() {
    std::cerr << "Terminate" << std::endl;
    terminated_ = true;
}

void PeerConnect::MainLoop() {
    /*
     * При проверке вашего решения на сервере этот метод будет переопределен.
     * Если вы провели handshake верно, то в этой функции будет работать обмен данными с пиром
     */
    std::cout << "Dummy main loop" << std::endl;
    Terminate();
}



