#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <variant>
#include <list>
#include <map>
#include <sstream>
#include <algorithm>

namespace Bencode {

        extern std::string sq;
        extern int iq;
        extern int dq;
        std::string searchkey();
        std::string searchint();
        std::vector<std::string> lis();
        std::map<std::string, std::string> dict();

}
