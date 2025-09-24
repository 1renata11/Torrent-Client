
#include "torrent_tracker.h"
#include "bencode.h"
#include "byte_tools.h"
#include <cpr/cpr.h>

const std::vector<Peer> &TorrentTracker::GetPeers() const {
    return peers_;
}

TorrentTracker::TorrentTracker(const std::string& url):url_(url)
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
void TorrentTracker::UpdatePeers(const TorrentFile& tf, std::string peerId, int port)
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
    Bencode::iq=0;
    Bencode::sq=r;
    m=Bencode::dict();
    if (m["peers"][0]=='l')
    {
        std::vector<std::string> v;
        Bencode::iq=0;
        Bencode::sq=m["peers"];
        v=Bencode::lis();
        for (int j=0; j<v.size(); j++)
        {
            Bencode::iq=0;
            std::map<std::string, std::string> a;
            Bencode::sq=v[j];
            a=Bencode::dict();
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
