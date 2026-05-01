#include "uuid/uuid.h"
#include "uuid/uuid_generate.h"
#include "uuid/uuid_v3.h"

#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void printUsage(const char* prog)
{
    std::cout
        << "Usage:\n"
        << "  " << prog << " nil                              Output the nil UUID\n"
        << "  " << prog << " parse <uuid>                     Parse and display UUID fields\n"
        << "  " << prog << " generate --version V [--ns NS] [--name NAME]\n"
        << "                                     Generate a UUID\n"
        << "\nOptions for generate:\n"
        << "  --version V   Version: 1 (time), 3 (MD5), 4 (random), 5 (SHA-1)\n"
        << "  --ns NS       Namespace UUID or alias (dns, url, oid, x500) — V3/V5 only\n"
        << "  --name NAME   Name string to hash — V3/V5 only\n"
        << std::endl;
}

void cmdNil()
{
    uuid::UUID u;
    std::cout << u.toString() << std::endl;
}

void cmdParse(const char* str)
{
    uuid::UUID u = uuid::UUID::fromString(str);
    std::cout << "UUID:  " << u.toString() << "\n\n";
    std::cout << "Fields:\n";
    std::cout << "  time_low                   = 0x" << std::hex << u.time_low << std::dec << '\n';
    std::cout << "  time_mid                   = 0x" << std::hex << u.time_mid << std::dec << '\n';
    std::cout << "  time_hi_and_version        = 0x" << std::hex << u.time_hi_and_version << std::dec << '\n';
    std::cout << "  clock_seq_hi_and_reserved  = 0x" << std::hex
              << static_cast<unsigned>(u.clock_seq_hi_and_reserved) << std::dec << '\n';
    std::cout << "  clock_seq_low              = 0x" << std::hex
              << static_cast<unsigned>(u.clock_seq_low) << std::dec << '\n';
    std::cout << "  node                       = ";
    for (int i = 0; i < 6; ++i)
        std::cout << std::hex << static_cast<unsigned>(u.node[i])
                  << (i < 5 ? ":" : "") << std::dec;
    std::cout << '\n';

    uint8_t raw[16];
    u.toBytes(raw);
    std::cout << "\nVersion:  " << static_cast<unsigned>(u.getVersion()) << '\n';
    std::cout << "Variant:  "
              << (((raw[8] & 0xC0) == 0x80) ? "RFC 4122 (10x)" : "other") << '\n';
    std::cout << "Nil:      " << (u.isNil() ? "yes" : "no") << std::endl;
}

uuid::UUID resolveNamespace(const std::string& ns)
{
    if (ns == "dns")  return uuid::NameSpace_DNS;
    if (ns == "url")  return uuid::NameSpace_URL;
    if (ns == "oid")  return uuid::NameSpace_OID;
    if (ns == "x500") return uuid::NameSpace_X500;
    return uuid::UUID::fromString(ns); // raw UUID string
}

void cmdGenerate(const std::vector<std::string>& args)
{
    int version = 0;
    std::string nsArg, nameArg;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--version" && i + 1 < args.size()) {
            version = std::stoi(args[++i]);
        } else if (args[i] == "--ns" && i + 1 < args.size()) {
            nsArg = args[++i];
        } else if (args[i] == "--name" && i + 1 < args.size()) {
            nameArg = args[++i];
        } else {
            throw std::invalid_argument("Unknown option: " + args[i]);
        }
    }

    if (version < 1 || version > 5) {
        throw std::invalid_argument("Version must be 1, 3, 4, or 5");
    }

    uuid::UUID result;
    switch (version) {
    case 1:
        if (!nsArg.empty() || !nameArg.empty())
            throw std::invalid_argument("--ns/--name not valid for V1");
        result = uuid::generate(uuid::Version::V1);
        break;
    case 4:
        if (!nsArg.empty() || !nameArg.empty())
            throw std::invalid_argument("--ns/--name not valid for V4");
        result = uuid::generate(uuid::Version::V4);
        break;
    case 3:
    case 5:
        if (nsArg.empty() || nameArg.empty())
            throw std::invalid_argument("V3/V5 require both --ns and --name");
        result = uuid::generate(version == 3 ? uuid::Version::V3 : uuid::Version::V5,
                                resolveNamespace(nsArg), nameArg);
        break;
    }

    std::cout << result.toString() << std::endl;
}

} // anonymous namespace

int main(int argc, char** argv)
{
    // Disable syncing with stdio for performance
    std::ios::sync_with_stdio(false);

    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    try {
        std::string cmd = argv[1];

        if (cmd == "nil") {
            cmdNil();
        } else if (cmd == "parse") {
            if (argc < 3) {
                std::cerr << "Error: 'parse' requires a UUID string argument\n";
                return 1;
            }
            cmdParse(argv[2]);
        } else if (cmd == "generate") {
            std::vector<std::string> args;
            for (int i = 2; i < argc; ++i)
                args.emplace_back(argv[i]);
            cmdGenerate(args);
        } else if (cmd == "--help" || cmd == "-h") {
            printUsage(argv[0]);
        } else {
            std::cerr << "Error: unknown command '" << cmd << "'\n";
            printUsage(argv[0]);
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
