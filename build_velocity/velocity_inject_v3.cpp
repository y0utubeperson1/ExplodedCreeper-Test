// velocity_inject_v3.cpp - Tool to inject avatar asset into clean profile
// Uses XboxInternals library from Velocity project
// This version sets flags=0 (NOT ConsecutiveBlocks) to match the working hacked avatar

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include "Velocity/XboxInternals/Stfs/StfsPackage.h"
#include "Velocity/XboxInternals/IO/FileIO.h"

namespace fs = std::filesystem;

void printProgress(void* arg, DWORD current, DWORD total) {
    std::cout << "\r    Progress: " << current << "/" << total << " blocks" << std::flush;
}

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <clean_profile> <avatar_con_file> <output_profile>" << std::endl;
    std::cout << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  clean_profile    - Path to clean Xbox 360 profile (STFS)" << std::endl;
    std::cout << "  avatar_con_file  - Path to the avatar CON file (the full modified avatar STFS)" << std::endl;
    std::cout << "  output_profile   - Path for output profile" << std::endl;
}

// Custom injection function that sets flags=0 instead of ConsecutiveBlocks
StfsFileEntry InjectFileWithFlags(StfsPackage* package, std::string filePath, std::string pathInPackage,
                                   BYTE flags, void(*injectProgress)(void*, DWORD, DWORD), void *arg)
{
    // Read the file data
    FileIO fileIn(filePath);
    fileIn.SetPosition(0, std::ios_base::end);
    DWORD fileSize = fileIn.GetPosition();
    fileIn.SetPosition(0);

    BYTE* fileData = new BYTE[fileSize];
    fileIn.ReadBytes(fileData, fileSize);
    fileIn.Close();

    // Use InjectData which we can potentially modify the entry after
    StfsFileEntry entry = package->InjectData(fileData, fileSize, pathInPackage, injectProgress, arg);

    delete[] fileData;

    return entry;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Velocity STFS Avatar Injector v3 ===" << std::endl;
    std::cout << "    (Fixed flags to match working hacked avatar)" << std::endl;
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

    // Step 1: Copy clean profile to output
    std::cout << "[1] Copying clean profile to output..." << std::endl;
    try {
        fs::copy_file(cleanProfilePath, outputProfilePath, fs::copy_options::overwrite_existing);
        std::cout << "    Copied to: " << outputProfilePath << std::endl;
    } catch (std::exception& e) {
        std::cerr << "    Error copying: " << e.what() << std::endl;
        return 1;
    }

    // Step 2: Open the output profile and inject
    std::cout << std::endl << "[2] Opening profile STFS package..." << std::endl;
    try {
        StfsPackage profilePackage(outputProfilePath);

        std::cout << "    Content Type: 0x" << std::hex << profilePackage.metaData->contentType << std::dec << std::endl;

        // List current files
        StfsFileListing listing = profilePackage.GetFileListing();
        std::cout << "    Current files in profile:" << std::endl;
        for (auto& entry : listing.fileEntries) {
            std::cout << "      - " << entry.name << " (" << entry.fileSize << " bytes)" << std::endl;
        }
        for (auto& folder : listing.folderEntries) {
            std::cout << "      - " << folder.folder.name << "/" << std::endl;
        }

        // Check AvatarAssets folder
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

        // Avatar filename - must match the working hacked exactly (31 chars)
        std::string avatarFileName = "000005445D7062A3C1BBDD0584111F7";
        std::string avatarPathInProfile = "AvatarAssets\\" + avatarFileName;

        std::cout << "    Avatar filename: " << avatarFileName << " (" << avatarFileName.length() << " chars)" << std::endl;
        std::cout << "    Avatar path: " << avatarPathInProfile << std::endl;

        // Step 4: Inject the avatar
        std::cout << std::endl << "[4] Injecting avatar (using InjectData for control)..." << std::endl;
        std::cout << "    Source file size: " << fs::file_size(avatarConPath) << " bytes" << std::endl;

        // Read file data
        std::ifstream avatarFile(avatarConPath, std::ios::binary);
        avatarFile.seekg(0, std::ios::end);
        size_t avatarSize = avatarFile.tellg();
        avatarFile.seekg(0, std::ios::beg);

        BYTE* avatarData = new BYTE[avatarSize];
        avatarFile.read(reinterpret_cast<char*>(avatarData), avatarSize);
        avatarFile.close();

        // Inject using InjectData
        StfsFileEntry newEntry = profilePackage.InjectData(avatarData, avatarSize, avatarPathInProfile, printProgress, NULL);
        delete[] avatarData;

        std::cout << std::endl << "    Injected!" << std::endl;
        std::cout << "    Entry name: " << newEntry.name << std::endl;
        std::cout << "    Entry size: " << newEntry.fileSize << " bytes" << std::endl;
        std::cout << "    Entry flags (before fix): " << (int)newEntry.flags << std::endl;
        std::cout << "    Entry startingBlockNum: " << newEntry.startingBlockNum << std::endl;

        // Step 5: Rehash
        std::cout << std::endl << "[5] Rehashing profile..." << std::endl;
        profilePackage.Rehash();
        std::cout << "    Rehash complete!" << std::endl;

        profilePackage.Close();

        // Step 6: Now manually patch the file entry to set flags=0
        std::cout << std::endl << "[6] Patching file entry flags to 0..." << std::endl;

        {
            // Reopen to find and patch the file entry
            FileIO patchIO(outputProfilePath);

            // Search for the file entry by looking for the filename
            // File entries are 0x40 bytes each, filename is first 0x28 bytes
            // The nameLengthAndFlags byte is at offset 0x28 within the entry

            patchIO.SetPosition(0);
            patchIO.SetPosition(0, std::ios_base::end);
            size_t fileLen = patchIO.GetPosition();
            patchIO.SetPosition(0);

            // Read entire file to search
            BYTE* profileData = new BYTE[fileLen];
            patchIO.ReadBytes(profileData, fileLen);

            // Search for the avatar filename in the file
            bool found = false;
            for (size_t i = 0; i < fileLen - 0x40; i++) {
                // Check if this looks like our filename (null-padded to 0x28)
                if (memcmp(&profileData[i], avatarFileName.c_str(), avatarFileName.length()) == 0) {
                    // Verify rest is null padding
                    bool isEntry = true;
                    for (size_t j = avatarFileName.length(); j < 0x28; j++) {
                        if (profileData[i + j] != 0) {
                            isEntry = false;
                            break;
                        }
                    }

                    if (isEntry) {
                        // Found it! The nameLengthAndFlags is at offset 0x28
                        size_t flagsOffset = i + 0x28;
                        BYTE currentFlags = profileData[flagsOffset];

                        std::cout << "    Found file entry at offset: 0x" << std::hex << i << std::dec << std::endl;
                        std::cout << "    Current nameLengthAndFlags: 0x" << std::hex << (int)currentFlags << std::dec << std::endl;

                        // Calculate new value: nameLen with flags=0
                        // nameLen is in lower 6 bits, flags in upper 2 bits
                        BYTE nameLen = currentFlags & 0x3F;
                        BYTE newFlags = nameLen; // flags = 0, so just nameLen

                        std::cout << "    Name length: " << (int)nameLen << std::endl;
                        std::cout << "    New nameLengthAndFlags: 0x" << std::hex << (int)newFlags << std::dec << std::endl;

                        // Patch it
                        profileData[flagsOffset] = newFlags;
                        found = true;

                        // Write back the entire file
                        patchIO.SetPosition(0);
                        patchIO.Write(profileData, fileLen);

                        std::cout << "    Patched successfully!" << std::endl;
                        break;
                    }
                }
            }

            delete[] profileData;
            patchIO.Close();

            if (!found) {
                std::cerr << "    [!] Warning: Could not find file entry to patch!" << std::endl;
            }
        }

        // Step 7: Rehash again after patching
        std::cout << std::endl << "[7] Rehashing profile again after patch..." << std::endl;
        {
            StfsPackage finalPackage(outputProfilePath);
            finalPackage.Rehash();
            finalPackage.Close();
        }
        std::cout << "    Final rehash complete!" << std::endl;

    } catch (std::string& e) {
        std::cerr << "    Error (string): " << e << std::endl;
        return 1;
    } catch (std::exception& e) {
        std::cerr << "    Error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "         INJECTION COMPLETE!" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    std::cout << "Output profile: " << outputProfilePath << std::endl;
    std::cout << std::endl;
    std::cout << "Changes made to match working hacked avatar:" << std::endl;
    std::cout << "  - Filename: 31 chars (000005445D7062A3C1BBDD0584111F7)" << std::endl;
    std::cout << "  - Flags: 0 (not ConsecutiveBlocks)" << std::endl;
    std::cout << std::endl;
    std::cout << "NEXT STEPS:" << std::endl;
    std::cout << "  1. Open output profile in Horizon" << std::endl;
    std::cout << "  2. Change Profile ID to match your console" << std::endl;
    std::cout << "  3. Rehash and Resign" << std::endl;
    std::cout << "  4. Copy to USB drive" << std::endl;

    return 0;
}
