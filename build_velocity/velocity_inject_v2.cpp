// velocity_inject_v2.cpp - Tool to inject avatar asset into clean profile
// Uses XboxInternals library from Velocity project
// This version can INJECT a new avatar (not just replace existing)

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
    std::cout << std::endl;
    std::cout << "This tool injects an avatar CON file into the AvatarAssets folder of a profile." << std::endl;
    std::cout << "It works even if the profile doesn't have any existing avatars." << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " clean_profile.bin modified_avatar.bin output_profile" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Velocity STFS Avatar Injector v2 ===" << std::endl;
    std::cout << "    (Supports injecting new avatars)" << std::endl;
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

    // Step 2: Open the output profile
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
            for (auto& entry : folder.fileEntries) {
                std::cout << "        - " << entry.name << " (" << entry.fileSize << " bytes)" << std::endl;
            }
        }

        // Step 3: Check if AvatarAssets folder exists, look for existing avatar
        std::cout << std::endl << "[3] Checking AvatarAssets folder..." << std::endl;

        bool avatarAssetsExists = false;
        std::string existingAvatarName = "";

        for (auto& folder : listing.folderEntries) {
            if (folder.folder.name == "AvatarAssets") {
                avatarAssetsExists = true;
                std::cout << "    AvatarAssets folder exists" << std::endl;

                if (!folder.fileEntries.empty()) {
                    existingAvatarName = folder.fileEntries[0].name;
                    std::cout << "    Found existing avatar: " << existingAvatarName << std::endl;
                } else {
                    std::cout << "    Folder is empty - will inject new avatar" << std::endl;
                }
                break;
            }
        }

        if (!avatarAssetsExists) {
            std::cout << "    AvatarAssets folder doesn't exist - will create it" << std::endl;
            std::cout << std::endl << "[4] Creating AvatarAssets folder..." << std::endl;
            profilePackage.CreateFolder("AvatarAssets");
            std::cout << "    Folder created!" << std::endl;
        }

        // Step 4: Determine avatar filename
        // Use the filename from the source avatar CON, or generate one
        std::string avatarFileName = fs::path(avatarConPath).filename().string();

        // If filename doesn't look like an avatar ID, use a standard format
        // Avatar asset names are typically 32 hex characters
        if (avatarFileName.length() < 20 || avatarFileName.find('.') != std::string::npos) {
            // Generate a name based on the WORKING hacked avatar format
            // Note: The working hacked avatar uses 31 chars, NOT 32!
            // Format: 000005445D7062A3C1BBDD0 + TitleID (584111F7 = Minecraft)
            // The 'C' before 584111F7 is NOT present in the working version
            avatarFileName = "000005445D7062A3C1BBDD0584111F7";
            std::cout << "    Using default avatar filename: " << avatarFileName << std::endl;
        }

        std::string avatarPathInProfile = "AvatarAssets\\" + avatarFileName;
        std::cout << "    Avatar path in profile: " << avatarPathInProfile << std::endl;

        // Step 5: Inject or replace the avatar
        if (!existingAvatarName.empty()) {
            // Replace existing avatar
            std::cout << std::endl << "[5] Replacing existing avatar..." << std::endl;
            std::string existingPath = "AvatarAssets\\" + existingAvatarName;
            profilePackage.ReplaceFile(avatarConPath, existingPath, printProgress, NULL);
            std::cout << std::endl << "    Replaced successfully!" << std::endl;
        } else {
            // Inject new avatar
            std::cout << std::endl << "[5] Injecting new avatar into AvatarAssets..." << std::endl;
            std::cout << "    Source file size: " << fs::file_size(avatarConPath) << " bytes" << std::endl;

            StfsFileEntry newEntry = profilePackage.InjectFile(avatarConPath, avatarPathInProfile, printProgress, NULL);
            std::cout << std::endl << "    Injected successfully!" << std::endl;
            std::cout << "    New entry: " << newEntry.name << " (" << newEntry.fileSize << " bytes)" << std::endl;
        }

        // Step 6: Rehash the profile
        std::cout << std::endl << "[6] Rehashing profile..." << std::endl;
        profilePackage.Rehash();
        std::cout << "    Rehash complete!" << std::endl;

        profilePackage.Close();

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
    std::cout << "NEXT STEPS:" << std::endl;
    std::cout << "  1. Open output profile in Horizon" << std::endl;
    std::cout << "  2. Change Profile ID to match your console" << std::endl;
    std::cout << "  3. Rehash and Resign" << std::endl;
    std::cout << "  4. Copy to USB drive" << std::endl;
    std::cout << "  5. Also copy BadUpdatePayload folder to USB root" << std::endl;
    std::cout << std::endl;
    std::cout << "NOTE: The profile needs to be resigned with your console's" << std::endl;
    std::cout << "      keys in Horizon before it will work on your Xbox 360." << std::endl;

    return 0;
}
