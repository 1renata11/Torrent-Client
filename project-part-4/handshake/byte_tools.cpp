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
