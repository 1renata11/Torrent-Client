#pragma once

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
#include <cpr/cpr.h>

std::string s;
int i=0;
int d;

std::string searchkey()
{
    std::string str1;
    int j=0;
    while (s[i+j]!=':') {j++;}
    str1 = s.substr(i, j);
    i+=j+1;
    std::string str2 = s.substr(i, stoi(str1));
    i+=stoi(str1);
    return str2;
}

std::string searchint()
{
    std::string str1;
    int j=0;
    while (s[i+j]!='e') {j++;}
    str1 = s.substr(i, j);
    i+=j+1;
    return str1;
}

std::vector<std::string> lis();

std::map<std::string, std::string> dict()
{
    i++;
    std::map<std::string, std::string> m;
    while (s[i]!='e')
    {
        std::string str = searchkey();
        if (s[i] == 'i')
        {
            i++;
            std::string j = searchint();
            m[str] = j;
        }
        else {
            if (s[i] == 'd')
            {
                int i1 = i;
                d = i;
                std::map<std::string, std::string> mm;
                mm = dict();
                std::string st = s.substr(i1, i - i1);
                m[str] = st;
            }
            else
            {
                if (s[i] == 'l')
                {
                    int i1 =i;
                    std::vector<std::string> mm;
                    mm = lis();
                    std::string st = s.substr(i1, i-i1);
                    m[str]=st;
                }
                else
                {
                    std::string strr = searchkey();
                    m[str] = strr;
                }
            }
        }
    }
    i+=1;
    return m;
}

std::vector<std::string> lis()
{
    std::vector<std::string> l;
    i++;
    while(s[i]!='e')
    {
        if (s[i] == 'i')
        {
            i++;
            std::string j = searchint();
            l.push_back(j);
        }
        else
        {
            if (s[i] == 'd')
            {
                int i1 =i;
                std::map<std::string, std::string> mm;
                mm = dict();
                std::string st = s.substr(i1, i-i1);
                l.push_back(st);
            }
            else
            {
                if (s[i] == 'l')
                {
                    int i1 =i;
                    std::vector<std::string> mm;
                    mm = lis();
                    std::string st = s.substr(i1, i-i1);
                    l.push_back(st);
                }
                else
                {
                    std::string strr = searchkey();
                    l.push_back(strr);
                }

            }
        }
    }
    i+=1;
    return l;
}


class TorrentTracker {
public:
    /*
     * url - адрес трекера, берется из поля announce в .torrent-файле
     */
    TorrentTracker(const std::string& url):url_(url)
    {
    };

    /*
     * Получить список пиров у трекера и сохранить его для дальнейшей работы.
     * Запрос пиров происходит посредством HTTP GET запроса, данные передаются в формате bencode.
     * Такой же формат использовался в .torrent файле.
     * Подсказка: посмотрите, что было написано в main.cpp в домашнем задании torrent-file
     *
     * tf: структура с разобранными данными из .torrent файла из предыдущего домашнего задания.
     * peerId: id, под которым представляется наш клиент.
     * port: порт, на котором наш клиент будет слушать входящие соединения (пока что мы не слушаем и на этот порт никто
     *  не сможет подключиться).
     */
    void UpdatePeers(const TorrentFile& tf, std::string peerId, int port)
    {
        cpr::Response res = cpr::Get(
                cpr::Url{tf.announce},
                cpr::Parameters {
                        {"info_hash", tf.infoHash},
                        {"peer_id", peerId},
                        {"port", std::to_string(port)},
                        {"uploaded", std::to_string(0)},
                        {"downloaded", std::to_string(0)},
                        {"left", std::to_string(tf.length)},
                        {"compact", std::to_string(1)}
                },
                cpr::Timeout{20000}
        );

        std::string r = res.text;
        std::map<std::string, std::string> m;
        i=0;
        s=r;
        m=dict();
        if (m["peers"][0]=='l')
        {
            std::vector<std::string> v;
            i=0;
            s=m["peers"];
            v=lis();
            for (int j=0; j<v.size(); j++)
            {
                i=0;
                std::map<std::string, std::string> a;
                s=v[j];
                a=dict();
                Peer p;
                p.ip=a["ip"];
                p.port=stoi(a["port"]);
                peers_.push_back(p);
            }
        }
        else
        {
            std::string k=m["peers"];
            int j=0;
            while (j<k.size())
            {
                Peer p;
                p.ip=std::to_string((unsigned int) (unsigned char)k[j])+'.'+std::to_string((unsigned int) (unsigned char)k[j+1])+'.'+std::to_string((unsigned int) (unsigned char)k[j+2])+'.'+std::to_string((unsigned int) (unsigned char)k[j+3]);
                p.port=(unsigned int) (unsigned char)k[j+4];
                p.port <<= 8;
                p.port += (unsigned int) (unsigned char)k[j+5];
                peers_.push_back(p);
                j+=6;
            }
        }
    }

    /*
     * Отдает полученный ранее список пиров
     */
    const std::vector<Peer>& GetPeers() const
    {
        return peers_;
    }

private:
    std::string url_;
    std::vector<Peer> peers_;
};

TorrentFile LoadTorrentFile(const std::string& filename) {
    i = 0;
    std::ifstream f(filename, std::ios_base::binary);
    f.seekg(0, f.end);
    size_t size = f.tellg();
    unsigned char sss[size];
    f.seekg(0);
    f.read(reinterpret_cast<char*>(sss), size);
    s = std::string(reinterpret_cast<char*>(sss), size);
    TorrentFile t;
    if (s[0]=='d')
    {
        std::map<std::string, std::string> a;
        a=dict();
        t.announce=a["announce"];
        t.comment=a["comment"];
        i=d;
        std::map<std::string, std::string> aa;
        aa=dict();
        t.pieceLength=stoi(aa["piece length"]);
        t.length=stoi(aa["length"]);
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
}
