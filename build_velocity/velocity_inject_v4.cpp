// velocity_inject_v4.cpp - Tool to inject avatar asset into clean profile
// Uses XboxInternals library from Velocity project
// This version forces the avatar to start at block 3 (like the working hacked profile)
// and sets FileNameLengthFlags to 0x20

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include "Velocity/XboxInternals/Stfs/StfsPackage.h"
#include "Velocity/XboxInternals/IO/FileIO.h"

namespace fs = std::filesystem;

// =============================================================================
// HARDCODED VALUES FROM HACKED PROFILE ANALYSIS (AvatarAsset_details)
// =============================================================================
const DWORD TARGET_STARTING_BLOCK = 3;           // StartingBlock: 3
const DWORD TARGET_TOTAL_BLOCKS = 44;            // TotalAllocatedBlocks: 44
const BYTE  TARGET_FLAGS = 0x20;                 // FileNameLengthFlags: 0x20
const char* AVATAR_FILENAME = "000005445D7062A3C1BBDD0584111F7";  // 31 chars

void printProgress(void* arg, DWORD current, DWORD total) {
    std::cout << "\r    Progress: " << current << "/" << total << " blocks" << std::flush;
}

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <clean_profile> <avatar_con_file> <output_profile>" << std::endl;
    std::cout << std::endl;
    std::cout << "Hardcoded values from working hacked profile:" << std::endl;
    std::cout << "  Starting block: " << TARGET_STARTING_BLOCK << std::endl;
    std::cout << "  Total blocks: " << TARGET_TOTAL_BLOCKS << std::endl;
    std::cout << "  FileNameLengthFlags: 0x" << std::hex << (int)TARGET_FLAGS << std::dec << std::endl;
    std::cout << "  Filename: " << AVATAR_FILENAME << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Velocity STFS Avatar Injector v4 ===" << std::endl;
    std::cout << "    (Forces starting block = 3, flags = 0x20)" << std::endl;
    std::cout << std::endl;

    if (argc < 4) {
        printUsage(argv[0]);
        return 1;
    }

    std::string cleanProfilePath = argv[1];
    std::string avatarConPath = argv[2];
    std::string outputProfilePath = argv[3];

    std::cout << "Input files:" << std::endl;
    std::cout << "  Clean profile: " << cleanProfilePath << std::endl;
    std::cout << "  Avatar CON: " << avatarConPath << std::endl;
    std::cout << "  Output profile: " << outputProfilePath << std::endl;
    std::cout << std::endl;

    // Verify input files exist
    if (!fs::exists(cleanProfilePath)) {
        std::cerr << "[!] Error: Clean profile not found: " << cleanProfilePath << std::endl;
        return 1;
    }

    if (!fs::exists(avatarConPath)) {
        std::cerr << "[!] Error: Avatar CON file not found: " << avatarConPath << std::endl;
        return 1;
    }

    // Get avatar file size
    size_t avatarSize = fs::file_size(avatarConPath);
    std::cout << "Avatar file size: " << avatarSize << " bytes (0x" << std::hex << avatarSize << std::dec << ")" << std::endl;

    // Step 1: Copy clean profile to output
    std::cout << std::endl << "[1] Copying clean profile to output..." << std::endl;
    try {
        fs::copy_file(cleanProfilePath, outputProfilePath, fs::copy_options::overwrite_existing);
        std::cout << "    Copied to: " << outputProfilePath << std::endl;
    } catch (std::exception& e) {
        std::cerr << "    Error copying: " << e.what() << std::endl;
        return 1;
    }

    // Step 2: Open the output profile and inject using Velocity
    std::cout << std::endl << "[2] Opening profile STFS package..." << std::endl;
    try {
        StfsPackage profilePackage(outputProfilePath);

        std::cout << "    Content Type: 0x" << std::hex << profilePackage.metaData->contentType << std::dec << std::endl;
        std::cout << "    Allocated blocks before: " << profilePackage.metaData->stfsVolumeDescriptor.allocatedBlockCount << std::endl;

        // List current files
        StfsFileListing listing = profilePackage.GetFileListing();
        std::cout << "    Current files:" << std::endl;
        for (auto& entry : listing.fileEntries) {
            std::cout << "      - " << entry.name << " (block " << entry.startingBlockNum << ")" << std::endl;
        }
        for (auto& folder : listing.folderEntries) {
            std::cout << "      - " << folder.folder.name << "/" << std::endl;
        }

        // Check/create AvatarAssets folder
        std::cout << std::endl << "[3] Checking AvatarAssets folder..." << std::endl;
        bool avatarAssetsExists = false;
        for (auto& folder : listing.folderEntries) {
            if (folder.folder.name == "AvatarAssets") {
                avatarAssetsExists = true;
                std::cout << "    AvatarAssets folder exists" << std::endl;
                break;
            }
        }

        if (!avatarAssetsExists) {
            std::cout << "    Creating AvatarAssets folder..." << std::endl;
            profilePackage.CreateFolder("AvatarAssets");
        }

        // Inject avatar using Velocity's InjectFile
        std::string avatarPathInProfile = std::string("AvatarAssets\\") + AVATAR_FILENAME;
        std::cout << std::endl << "[4] Injecting avatar via Velocity..." << std::endl;
        std::cout << "    Path in profile: " << avatarPathInProfile << std::endl;

        StfsFileEntry newEntry = profilePackage.InjectFile(avatarConPath, avatarPathInProfile, printProgress, NULL);

        std::cout << std::endl << "    Velocity injected at block: " << newEntry.startingBlockNum << std::endl;
        std::cout << "    Velocity set flags: 0x" << std::hex << (int)newEntry.flags << std::dec << std::endl;
        std::cout << "    Allocated blocks after: " << profilePackage.metaData->stfsVolumeDescriptor.allocatedBlockCount << std::endl;

        // Rehash before we close
        std::cout << std::endl << "[5] Rehashing..." << std::endl;
        profilePackage.Rehash();
        profilePackage.Close();

    } catch (std::string& e) {
        std::cerr << "    Error (string): " << e << std::endl;
        return 1;
    } catch (std::exception& e) {
        std::cerr << "    Error: " << e.what() << std::endl;
        return 1;
    }

    // Step 6: Now patch the file entry to force starting block = 3 and flags = 0x20
    std::cout << std::endl << "[6] Patching file entry to match hacked profile..." << std::endl;
    std::cout << "    Target starting block: " << TARGET_STARTING_BLOCK << std::endl;
    std::cout << "    Target flags: 0x" << std::hex << (int)TARGET_FLAGS << std::dec << std::endl;

    {
        // Open file for binary patching
        std::fstream profileFile(outputProfilePath, std::ios::binary | std::ios::in | std::ios::out);
        if (!profileFile) {
            std::cerr << "    Failed to open profile for patching" << std::endl;
            return 1;
        }

        // Read entire file
        profileFile.seekg(0, std::ios::end);
        size_t fileLen = profileFile.tellg();
        profileFile.seekg(0);

        std::vector<uint8_t> profileData(fileLen);
        profileFile.read(reinterpret_cast<char*>(profileData.data()), fileLen);

        // Search for the avatar filename in the file listing
        // File entry structure (0x40 bytes):
        //   0x00-0x27: filename (40 bytes, null-padded)
        //   0x28: FileNameLengthFlags (1 byte) - length in lower 6 bits, flags in upper 2
        //   0x29-0x2B: blocksForFile (3 bytes, LE)
        //   0x2C-0x2E: blocksForFileCopy (3 bytes, LE)
        //   0x2F-0x31: startingBlockNum (3 bytes, LE)
        //   0x32-0x33: pathIndicator (2 bytes, LE)
        //   0x34-0x37: fileSize (4 bytes, LE)
        //   0x38-0x3F: timestamps (8 bytes)

        bool found = false;
        size_t fnameLen = strlen(AVATAR_FILENAME);

        for (size_t i = 0; i < fileLen - 0x40; i++) {
            // Check if this matches our filename
            if (memcmp(&profileData[i], AVATAR_FILENAME, fnameLen) == 0) {
                // Verify rest is null padding up to 0x28
                bool isEntry = true;
                for (size_t j = fnameLen; j < 0x28; j++) {
                    if (profileData[i + j] != 0) {
                        isEntry = false;
                        break;
                    }
                }

                if (isEntry) {
                    found = true;
                    std::cout << "    Found file entry at offset: 0x" << std::hex << i << std::dec << std::endl;

                    // Read current values
                    uint8_t currentFlags = profileData[i + 0x28];
                    uint32_t currentStartBlock = profileData[i + 0x2F] |
                                                 (profileData[i + 0x30] << 8) |
                                                 (profileData[i + 0x31] << 16);
                    uint32_t currentBlocks = profileData[i + 0x29] |
                                             (profileData[i + 0x2A] << 8) |
                                             (profileData[i + 0x2B] << 16);

                    std::cout << "    Current flags: 0x" << std::hex << (int)currentFlags << std::dec << std::endl;
                    std::cout << "    Current starting block: " << currentStartBlock << std::endl;
                    std::cout << "    Current blocks count: " << currentBlocks << std::endl;

                    // Patch FileNameLengthFlags to 0x20
                    profileData[i + 0x28] = TARGET_FLAGS;

                    // Patch starting block to 3 (little-endian 24-bit)
                    profileData[i + 0x2F] = TARGET_STARTING_BLOCK & 0xFF;
                    profileData[i + 0x30] = (TARGET_STARTING_BLOCK >> 8) & 0xFF;
                    profileData[i + 0x31] = (TARGET_STARTING_BLOCK >> 16) & 0xFF;

                    // Patch blocks count to 44 (little-endian 24-bit)
                    profileData[i + 0x29] = TARGET_TOTAL_BLOCKS & 0xFF;
                    profileData[i + 0x2A] = (TARGET_TOTAL_BLOCKS >> 8) & 0xFF;
                    profileData[i + 0x2B] = (TARGET_TOTAL_BLOCKS >> 16) & 0xFF;

                    // Also patch blocksForFileCopy
                    profileData[i + 0x2C] = TARGET_TOTAL_BLOCKS & 0xFF;
                    profileData[i + 0x2D] = (TARGET_TOTAL_BLOCKS >> 8) & 0xFF;
                    profileData[i + 0x2E] = (TARGET_TOTAL_BLOCKS >> 16) & 0xFF;

                    std::cout << "    Patched to:" << std::endl;
                    std::cout << "      flags: 0x" << std::hex << (int)TARGET_FLAGS << std::dec << std::endl;
                    std::cout << "      starting block: " << TARGET_STARTING_BLOCK << std::endl;
                    std::cout << "      blocks count: " << TARGET_TOTAL_BLOCKS << std::endl;

                    break;
                }
            }
        }

        if (!found) {
            std::cerr << "    [!] Could not find file entry to patch!" << std::endl;
            profileFile.close();
            return 1;
        }

        // Write back
        profileFile.seekp(0);
        profileFile.write(reinterpret_cast<char*>(profileData.data()), fileLen);
        profileFile.close();

        std::cout << "    Patching complete!" << std::endl;
    }

    // Step 7: Final rehash
    std::cout << std::endl << "[7] Final rehash after patching..." << std::endl;
    try {
        StfsPackage finalPackage(outputProfilePath);
        finalPackage.Rehash();
        finalPackage.Close();
        std::cout << "    Rehash complete!" << std::endl;
    } catch (std::string& e) {
        std::cerr << "    Error: " << e << std::endl;
        return 1;
    }

    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "         INJECTION COMPLETE!" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    std::cout << "Output profile: " << outputProfilePath << std::endl;
    std::cout << std::endl;
    std::cout << "Values patched to match hacked profile:" << std::endl;
    std::cout << "  - FileNameLengthFlags: 0x20" << std::endl;
    std::cout << "  - Starting block: 3" << std::endl;
    std::cout << "  - Total blocks: 44" << std::endl;
    std::cout << std::endl;
    std::cout << "NOTE: The data is still at Velocity's chosen location." << std::endl;
    std::cout << "      The file entry just POINTS to block 3." << std::endl;
    std::cout << "      This may or may not work - depends on block layout." << std::endl;
    std::cout << std::endl;
    std::cout << "NEXT: Rehash/Resign in Horizon, then test on Xbox." << std::endl;

    return 0;
}
