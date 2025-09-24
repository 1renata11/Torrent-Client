
#include "bencode.h"
#include "peer.h"
#include "torrent_file.h"
#include <string>
#include <vector>
#include <openssl/sha.h>
#include <fstream>
#include <variant>
#include <list>
#include <map>
#include <sstream>
#include <iostream>
#include <cpr/cpr.h>


TorrentFile LoadTorrentFile(const std::string& filename)
{
    Bencode::iq = 0;
    std::ifstream f(filename, std::ios_base::binary);
    f.seekg(0, f.end);
    size_t size = f.tellg();
    unsigned char sss[size];
    f.seekg(0);
    f.read(reinterpret_cast<char*>(sss), size);
    Bencode::sq = std::string(reinterpret_cast<char*>(sss), size);
    TorrentFile t;
    if (Bencode::sq[0]=='d')
    {
        std::map<std::string, std::string> a;
        a=Bencode::dict();
        t.announce=a["announce"];
        t.comment=a["comment"];
        Bencode::iq=Bencode::dq;
        std::map<std::string, std::string> aa;
        aa=Bencode::dict();
        t.pieceLength=stoll(aa["piece length"]);
        t.length=stoll(aa["length"]);
        t.name=aa["name"];
        std::vector<std::string> v;
        int cc=0;
        while(cc<aa["pieces"].size())
        {
            std::string str;
            str = aa["pieces"].substr(cc, 20);
            v.push_back(str);
            cc+=20;
        }
        t.pieceHashes=v;
        unsigned char hash[20];
        SHA1((unsigned char*) a["info"].c_str(), a["info"].size(), hash);
        std::string g(reinterpret_cast<char*>(hash), 20);
        t.infoHash=g;
        return t;
    }
    throw std::exception();
}
