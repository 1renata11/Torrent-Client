#include "byte_tools.h"
#include <openssl/sha.h>
#include <vector>


int BytesToInt(std::string_view bytes) {
    int i=(unsigned int) (unsigned char)bytes[0];
    i <<= 8;
    i += (unsigned int) (unsigned char)bytes[1];
    i<<=8;
    i += (unsigned int) (unsigned char)bytes[2];
    i<<=8;
    i += (unsigned int) (unsigned char)bytes[3];
    return i;
}

std::string CalculateSHA1(const std::string& msg) {
    unsigned char hash[20];
    SHA1((unsigned char*) msg.c_str(), msg.size(), hash);
    std::string g(reinterpret_cast<char*>(hash), 20);
    return g;
}

std::string HexEncode(const std::string& input)
{
    std::string s;
    for (int i=0; i<input.size(); i++)
    {
        if (s[i]%16>9) s+=s[i]%16-10+'A';
        else s+=s[i]%16;
        if (s[i]/16>9) s+=s[i]/16-10+'A';
        else s+=s[i]/16;
        s+=" ";
    }
    return s;
}
