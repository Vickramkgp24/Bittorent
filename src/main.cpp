#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>

#include "lib/nlohmann/json.hpp"

using json = nlohmann::json;

std::string decode_bencoded_string(const std::string& encoded_value, size_t& index) {
    
    std::string result = "";
    while(std::isdigit(encoded_value[index])) {
        result += encoded_value[index];
        index++;
    }

    size_t length = std::stoll(result.c_str());
    result = "";
    index++;

    while(length--) {
        result += encoded_value[index];
        index++;
    }
    return result;
}

json decode_bencoded_integer(const std::string& encoded_value, size_t& index) {
    std::string num = "";
    if(encoded_value[index] == 'i') {
        index++;
        while(encoded_value[index] != 'e') {
            num += encoded_value[index];
            index++;
        }
        index++;
    } 
    return json(std::atoll(num.c_str()));

}

json decode_bencoded_list(const std::string& encoded_value, size_t& index) {
    
    json result = json::array();
    if(encoded_value[index] == 'l') {
        index++;
        while(encoded_value[index] != 'e') {
            if(std::isdigit(encoded_value[index])) {
                std::string str = decode_bencoded_string(encoded_value, index);
                result.push_back(str);
            } else if(encoded_value[index] == 'i') {
                json integer = decode_bencoded_integer(encoded_value, index);
                result.push_back(integer);
            } else if(encoded_value[index] == 'l') {
                json res = decode_bencoded_list(encoded_value, index);
                result.push_back(res);
            } else {
                throw std::runtime_error("Invalid list encoding at index: " + std::to_string(index));
            }
        }
        index++;
    }
    return result;
}

json decode_bencoded_value(const std::string& encoded_value) {
    if (std::isdigit(encoded_value[0])) {
        // Example: "5:hello" -> "hello"
        size_t colon_index = encoded_value.find(':');
        if (colon_index != std::string::npos) {
            std::string number_string = encoded_value.substr(0, colon_index);
            int64_t number = std::atoll(number_string.c_str());
            std::string str = encoded_value.substr(colon_index + 1, number);
            return json(str);
        } else {
            throw std::runtime_error("Invalid encoded value: " + encoded_value);
        }
    } else if(encoded_value[0] == 'i' && encoded_value.back() == 'e') {
            return json(std::stoll((encoded_value.substr(1, encoded_value.size()-2))));
    } else if(encoded_value[0] == 'l') {
        size_t index = 0;
        return decode_bencoded_list(encoded_value, index);
    } else {
        throw std::runtime_error("Unhandled encoded value: " + encoded_value);
    }
}

int main(int argc, char* argv[]) {
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " decode <encoded_value>" << std::endl;
        return 1;
    }

    std::string command = argv[1];

    if (command == "decode") {
        if (argc < 3) {
            std::cerr << "Usage: " << argv[0] << " decode <encoded_value>" << std::endl;
            return 1;
        }
        // You can use print statements as follows for debugging, they'll be visible when running tests.
        std::cerr << "Logs from your program will appear here!" << std::endl;

        // TODO: Uncomment the code below to pass the first stage
        std::string encoded_value = argv[2];
        json decoded_value = decode_bencoded_value(encoded_value);
        std::cout << decoded_value.dump() << std::endl;
    } else {
        std::cerr << "unknown command: " << command << std::endl;
        return 1;
    }

    return 0;
}
