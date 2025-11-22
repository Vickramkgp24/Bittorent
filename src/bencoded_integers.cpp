#include<iostream>
#include<string>
#include<vector>
#include<cctype>
#include<cstdlib>

#include "lib/nlohmann/json.hpp"

using json = nlohmann::json;

json decode_bencoded_integer(const std::string& encoded_value) {
    if(encoded_value[0] == 'i' && encoded_value.back() == 'e') {
        std::string number_string = encoded_value.substr(1, encoded_value.size()-2);
        int64_t number = std::atoll(number_string.c_str());
        return json(number);
    } else {
        throw std::runtime_error("Unhandled encoded value: " + encoded_value);
    }
}

int main(int argc, char* argv[]) {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    if(argc < 3) {
        std::cerr << "Usage: " << argv[0] << " decode <encoded_value>" << std::endl;
        return 1;
    }

    std::string command = argv[1];

    if(command == "decode") {
        std::string encoded_value = argv[2];
        json decoded_value = decode_bencoded_integer(encoded_value);
        std::cout << decoded_value.dump() << std::endl;
    } else {
        std::cerr << "Unknown command." << std::endl;
        return 1;
    }
    return 0;
}