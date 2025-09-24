
#include "bencode.h"

namespace Bencode {
    int iq=0;
    std::string sq;
    int dq;
    std::string searchkey()
    {
        std::string str1;
        int j=0;
        while (sq[iq+j]!=':') {j++;}
        str1 = sq.substr(iq, j);
        iq+=j+1;
        std::string str2 = sq.substr(iq, stoll(str1));
        iq+=stoll(str1);
        return str2;
    }

    std::string searchint()
    {
        std::string str1;
        int j=0;
        while (sq[iq+j]!='e') {j++;}
        str1 = sq.substr(iq, j);
        iq+=j+1;
        return str1;
    }

    std::vector<std::string> lis();

    std::map<std::string, std::string> dict()
    {
        iq++;
        std::map<std::string, std::string> m;
        while (sq[iq]!='e')
        {
            std::string str = searchkey();
            if (sq[iq] == 'i')
            {
                iq++;
                std::string j = searchint();
                m[str] = j;
            }
            else {
                if (sq[iq] == 'd')
                {
                    int i1 = iq;
                    dq = iq;
                    std::map<std::string, std::string> mm;
                    mm = dict();
                    std::string st = sq.substr(i1, iq - i1);
                    m[str] = st;
                }
                else
                {
                    if (sq[iq] == 'l')
                    {
                        int i1 =iq;
                        std::vector<std::string> mm;
                        mm = lis();
                        std::string st = sq.substr(i1, iq-i1);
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
        iq+=1;
        return m;
    }

    std::vector<std::string> lis()
    {
        std::vector<std::string> l;
        iq++;
        while(sq[iq]!='e')
        {
            if (sq[iq] == 'i')
            {
                iq++;
                std::string j = searchint();
                l.push_back(j);
            }
            else
            {
                if (sq[iq] == 'd')
                {
                    int i1 =iq;
                    std::map<std::string, std::string> mm;
                    mm = dict();
                    std::string st = sq.substr(i1, iq-i1);
                    l.push_back(st);
                }
                else
                {
                    if (sq[iq] == 'l')
                    {
                        int i1 =iq;
                        std::vector<std::string> mm;
                        mm = lis();
                        std::string st = sq.substr(i1, iq-i1);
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
        iq+=1;
        return l;
    }

}
