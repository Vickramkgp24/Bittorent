#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <format>

#include "lib/nlohmann/json.hpp"
#include "lib/sha1.hpp"

using json = nlohmann::json;

json decode_bencoded_value(const std::string& encoded_value, size_t& index);
json decode_bencoded_dictionary(const std::string& encoded_value, size_t& index);
json decode_bencoded_integer(const std::string& encoded_value, size_t& index);
json decode_bencoded_list(const std::string& encoded_value, size_t& index);
std::string decode_bencoded_string(const std::string& encoded_value, size_t& index);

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

json decode_bencoded_dictionary(const std::string& encoded_value, size_t& index) {
    json result = json::object();
    if(encoded_value[index] == 'd') {
        index++;
        while(encoded_value[index] != 'e') {
            std::string key = decode_bencoded_string(encoded_value, index);
            json value = decode_bencoded_value(encoded_value, index);
            //std::cout<<key<<" : "<<value.dump()<<std::endl;
            result[key] = value;
        } 
        index++; 
    }
    return result;
}

json decode_bencoded_value(const std::string& encoded_value, size_t& index) {
    if(std::isdigit(encoded_value[index])) {
        return json(decode_bencoded_string(encoded_value, index));
    } else if(encoded_value[index] == 'i') {
        return decode_bencoded_integer(encoded_value, index);
    } else if(encoded_value[index] == 'l') {
        return decode_bencoded_list(encoded_value, index);
    } else if(encoded_value[index] == 'd') {
        return decode_bencoded_dictionary(encoded_value, index);
    } else {
        throw std::runtime_error("Invalid command.");
    }
}

std::string json_to_bencode(const json& j) {
    std::ostringstream os;
    if (j.is_object()) {
        os << 'd';
        for(auto& el:j.items()) {
            os << el.key().size() << ':' << el.key() << json_to_bencode(el.value());
        }
        os << 'e';
    } else if (j.is_array()) {
        os << 'l';
        for(const json& item : j) {
            os << json_to_bencode(item);
        }
        os << 'e';
    } else if (j.is_number_integer()) {
        os << 'i' << j.get<int>() << 'e';
    } else if (j.is_string()) {
        const std::string& value = j.get<std::string>();
        os << value.size() << ':' << value;
    }
    return os.str();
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
        size_t index = 0;
        json decoded_value = decode_bencoded_value(encoded_value, index);
        std::cout << decoded_value.dump() << std::endl;
    } else if(command == "info") {
        std::string filename = argv[2];
        std::ifstream file(filename, std::ios::binary);
        std::filesystem::path p{argv[2]};

        std::string info(std::filesystem::file_size(p), '_');
        file.read(info.data(), std::filesystem::file_size(p));
        size_t index = 0;
        json torrent_info = decode_bencoded_value(info, index);
        
        std::cout<<"Tracker URL: "<<torrent_info["announce"].dump().substr(1, torrent_info["announce"].size()-2)<<std::endl;
        std::cout<<"Length: "<<torrent_info["info"]["length"]<<std::endl;

        std::string bencoded_info = json_to_bencode(torrent_info["info"]);

        SHA1 sha1;
        sha1.update(bencoded_info);
        std::string info_hash = sha1.final();
        std::cout << "Info Hash: " ;
        for(int i=0;i<info_hash.size();i++) {
            std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(info_hash[i]);
        }

        std::cout << std::endl;
        std::cout << "Piece Length: " << torrent_info["info"]["piece length"] << std::endl;
        std::string pieces = torrent_info["info"]["pieces"].get<std::string>();
        std::cout << "Piece Hashes: " << std::endl;
        for(int i=0;i<pieces.size();i++) {
            std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(static_cast<unsigned char>(pieces[i]));
            if((i+1) % 20 == 0)
                std::cout << std::endl;
        }
    } else {
        std::cerr << "unknown command: " << command << std::endl;
        return 1;
    }

    return 0;
}
