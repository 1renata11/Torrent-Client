#pragma once

#include <string>
#include <vector>
#include <openssl/sha.h>
#include <fstream>
#include <variant>
#include <list>
#include <map>
#include <sstream>
#include <iostream>

struct TorrentFile {
    std::string announce;
    std::string comment;
    std::vector<std::string> pieceHashes;
    size_t pieceLength;
    size_t length;
    std::string name;
    std::string infoHash;
};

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


/*
 * Функция парсит .torrent файл и загружает информацию из него в структуру `TorrentFile`. Как устроен .torrent файл, можно
 * почитать в открытых источниках (например http://www.bittorrent.org/beps/bep_0003.html).
 * После парсинга файла нужно также заполнить поле `infoHash`, которое не хранится в файле в явном виде и должно быть
 * вычислено. Алгоритм вычисления этого поля можно найти в открытых источника, как правило, там же,
 * где описание формата .torrent файлов.
 * Данные из файла и infoHash будут использованы для запроса пиров у торрент-трекера. Если структура `TorrentFile`
 * была заполнена правильно, то трекер найдет нужную раздачу в своей базе и ответит списком пиров. Если данные неверны,
 * то сервер ответит ошибкой.
 */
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
