#include<iostream>
#include<string>
#include<vector>
#include<cctype>
#include<cstdlib>

#include "lib/nlohmann/json.hpp"

using json = nlohmann::json;

long long decode_bencoded_integer(const std::string& encoded_value) {
    if(encoded_value.size() < 3 || encoded_value[0] != 'i' || encoded_value.back() != 'e') {
        throw std::runtime_error("invalid Integer Format");
    }

    std::string num = encoded_value.substr(1, encoded_value.size()-2);

    if(num.empty()) {
        throw std::runtime_error("Empty number");
    }

    if(num[0] == '0' && num.size() < 2) {
        throw std::runtime_error("Leading zeros");
    }

    if(num[0] == '-') {
        if(num.size() < 2) {
            throw std::runtime_error("Invalid negtive number");
        }
        if(num[1] == '0') {
            throw std::runtime_error("Leading zero in negative number");
        }
    }

    return std::stoll(num);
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
        long long decoded_value = decode_bencoded_integer(encoded_value);
        std::cout << decoded_value << std::endl;
    } else {
        std::cerr << "Unknown command." << std::endl;
        return 1;
    }
    return 0;
}