
#include "byte_tools.h"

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
