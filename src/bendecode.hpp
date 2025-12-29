#include "lib/nlohmann/json.hpp"
#include<sstream>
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
