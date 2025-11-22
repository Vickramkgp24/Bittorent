#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>

#include "lib/nlohmann/json.hpp"

using json = nlohmann::json;

json decode_bencoded_value(const std::string& encoded_value) {
    if (encoded_value[0] == 'i') {
        // Handle bencoded integers: i<number>e
        if (encoded_value.size() < 3 || encoded_value.back() != 'e') {
            throw std::runtime_error("Invalid encoded integer: " + encoded_value);
        }
        
        std::string num_str = encoded_value.substr(1, encoded_value.size() - 2);
        
        if (num_str.empty()) {
            throw std::runtime_error("Invalid encoded integer: " + encoded_value);
        }
        
        // Validate the number string
        if (num_str[0] == '0' && num_str.size() > 1) {
            throw std::runtime_error("Invalid encoded integer: " + encoded_value);
        }
        
        if (num_str[0] == '-') {
            if (num_str.size() < 2 || num_str[1] == '0') {
                throw std::runtime_error("Invalid encoded integer: " + encoded_value);
            }
        }
        
        // Check if all characters are valid digits (except for optional leading '-')
        for (size_t i = 0; i < num_str.size(); ++i) {
            if (i == 0 && num_str[i] == '-') {
                continue;
            }
            if (!std::isdigit(num_str[i])) {
                throw std::runtime_error("Invalid encoded integer: " + encoded_value);
            }
        }
        
        return json(std::stoll(num_str));
    } else if (std::isdigit(encoded_value[0])) {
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
