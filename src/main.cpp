#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <format>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include "httplib.h"
#include "bendecode.hpp"
#include "lib/nlohmann/json.hpp"
#include "lib/sha1.hpp"

using json = nlohmann::json;

std::string hex_to_bytes(const std::string& hex) {
    std::string bytes;
    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byteString = hex.substr(i, 2);
        char byte = (char)strtol(byteString.c_str(), NULL, 16);
        bytes.push_back(byte);
    }
    return bytes;
}

std::string bin_to_hex(const std::string& binary) {
    std::stringstream buff;
    for (int i = 0; i < binary.size(); ++i)
        buff << std::hex << std::setw(2) << std::setfill('0')
             << (int)static_cast<unsigned char>(binary[i]);
    return buff.str();
}

std::string findpeers(std::string& torrent_file_path) {
    std::ifstream in(torrent_file_path, std::ios::binary);
    auto encoded_value = std::string(std::istreambuf_iterator<char>(in),
                         std::istreambuf_iterator<char>());
    size_t index = 0;
    json decoded_value = decode_bencoded_value(encoded_value, index);

    std::string const &tracker_url = decoded_value.at("announce").get_ref<std::string const &>();
    std::string url = tracker_url;
    auto scheme_pos = url.find("://");
    auto rest = (scheme_pos == std::string::npos) ? url : url.substr(scheme_pos+3);
    auto slash_pos = rest.find('/');
    auto hostport = rest.substr(0, slash_pos);
    std::string path = (slash_pos == std::string::npos) ? "/" : rest.substr(slash_pos);

    std::string host = hostport;
    int port = 80;

    if (auto colon = hostport.find(':'); colon != std::string::npos) {
            host = hostport.substr(0, colon);
            port = std::stoi(hostport.substr(colon + 1));
        }

        httplib::Client cli(host, port);

        SHA1 sha1;
        json bencoded_info = json_to_bencode(decoded_value["info"]);
        sha1.update(bencoded_info);
        std::string info_hash = hex_to_bytes(sha1.final());

        httplib::Params params{
            {"info_hash", std::move(info_hash)},
            {"peer_id", "jfkeb1o2pubfjeb 1u49"},
            {"port", "6881"},
            {"uploaded", "0"},
            {"downloaded", "0"},
            {"left", std::to_string(decoded_value.at("info").at("length").get<int64_t>())},
            {"compact", "1"}
        };
        
        httplib::Headers headers{};
        httplib::Result res = cli.Get(path.c_str(), params, headers);
        if(!res) {
            auto err = res.error();
            std::cerr << "request failed: " << httplib::to_string(err) << std::endl;
            return "";
        }
        std::string const &response_body = res->body;
        index = 0;
        json decode_response_body = decode_bencoded_value(response_body, index);
        std::string const &peers = decode_response_body.at("peers");
        return peers;
}

std::string makePeerHandshake(const std::string& hashBin, const std::string& peerIp, size_t peerPort) {
    const std::string protocol = "BitTorrent protocol";
    uint8_t protocol_len = protocol.size();
    std::string message;
    message.push_back(protocol_len);
    message += protocol;
    message.append(8, static_cast<char>(0));
    message.append(hashBin);
    message += "01234567890123456789";

    auto sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "Socket was not set up";
    }
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(peerPort);
    inet_pton(AF_INET, peerIp.c_str(), &addr.sin_addr);
    connect(sock, (sockaddr*)&addr, sizeof(addr));
    send(sock, message.data(), message.size(), 0);
    char buffer[68];
    size_t n = recv(sock, buffer, sizeof(buffer), 0);
    std::string their_peer_id(buffer + 48, buffer + 68);
    return their_peer_id;
}

std::string handshake_and_get_peerid(std::string& torrent_file_path, std::string peerInfo) {
        std::ifstream fin(torrent_file_path, std::ios::binary);
        std::ostringstream buffer;
        buffer << fin.rdbuf();

        size_t index = 0;
        json decoded_value = decode_bencoded_value(buffer.str(), index);

        SHA1 sha1;
        json bencoded_info = json_to_bencode(decoded_value["info"]);
        sha1.update(bencoded_info);
        std::string info_hash = hex_to_bytes(sha1.final());

        
        size_t peerIpos = peerInfo.find(':');
        std::string peerIp = peerInfo.substr(0, peerIpos);
        size_t peerPort = std::stoul(peerInfo.substr(peerIpos + 1));
        auto theirId = makePeerHandshake(info_hash, peerIp, peerPort);

        return theirId;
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
        std::cout << "Info Hash: " << info_hash << std::endl;

        //std::cout << std::endl;
        std::cout << "Piece Length: " << torrent_info["info"]["piece length"] << std::endl;
        std::string pieces = torrent_info["info"]["pieces"].get<std::string>();
        std::cout << "Piece Hashes: " << std::endl;
        for(int i=0;i<pieces.size();i++) {
            std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(static_cast<unsigned char>(pieces[i]));
            if((i+1) % 20 == 0)
                std::cout<< std::endl;
        }
    } else if(command == "peers") {

        if(argc < 3) {
            std::cerr << "Usage: " << argv[0] << "peers <toorent_file>" << std::endl;
        }

        std::string torrent_file_path = argv[2];
        std::string peers = findpeers(torrent_file_path);
        if(peers == "") return 1;
        for (size_t idx = 0; idx < peers.size(); idx += 6)
        {
            const unsigned char *p = reinterpret_cast<const unsigned char *>(peers.data() + idx);
            if (!p) continue;
            uint16_t port = (static_cast<uint16_t>(p[4]) << 8) | p[5]; // network byte order
            std::cout << static_cast<int>(p[0]) << '.'
                      << static_cast<int>(p[1]) << '.'
                      << static_cast<int>(p[2]) << '.'
                      << static_cast<int>(p[3]) << ':'
                      << port << std::endl;
        }

    } else if (command == "handshake") {
        std::string filename = argv[2];
        std::string peerInfo = argv[3];

        auto theirId = handshake_and_get_peerid(filename, peerInfo);
        std::cout << "Peer ID: " << bin_to_hex(theirId) << std::endl;

    } else if (command == "download piece") {



    } else {
        std::cerr << "unknown command: " << command << std::endl;
        return 1;
    }

    return 0;
}