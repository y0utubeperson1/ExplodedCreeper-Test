// velocity_inject.cpp - Tool to inject avatar asset into clean profile
// Uses XboxInternals library from Velocity project
// Accepts command-line parameters

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include "Velocity/XboxInternals/Stfs/StfsPackage.h"
#include "Velocity/XboxInternals/IO/FileIO.h"

namespace fs = std::filesystem;

void printProgress(void* arg, DWORD current, DWORD total) {
    std::cout << "\r  Progress: " << current << "/" << total << " blocks" << std::flush;
}

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <clean_profile> <modified_avatar_bin> <output_profile>" << std::endl;
    std::cout << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  clean_profile       - Path to clean Xbox 360 profile" << std::endl;
    std::cout << "  modified_avatar_bin - Path to modified avatar .bin file (STRB data)" << std::endl;
    std::cout << "  output_profile      - Path for output profile" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << programName << " clean_profiles\\E000040D8DF5E9F6 res_output\\modified_avatar.bin res_output\\output_profile" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Velocity STFS Avatar Injector ===" << std::endl;
    std::cout << std::endl;

    if (argc < 4) {
        printUsage(argv[0]);
        return 1;
    }

    std::string cleanProfilePath = argv[1];
    std::string modifiedAvatarPath = argv[2];
    std::string outputProfilePath = argv[3];

    std::cout << "Input files:" << std::endl;
    std::cout << "  Clean profile: " << cleanProfilePath << std::endl;
    std::cout << "  Modified avatar: " << modifiedAvatarPath << std::endl;
    std::cout << "  Output profile: " << outputProfilePath << std::endl;
    std::cout << std::endl;

    // Verify input files exist
    if (!fs::exists(cleanProfilePath)) {
        std::cerr << "[!] Error: Clean profile not found: " << cleanProfilePath << std::endl;
        return 1;
    }

    if (!fs::exists(modifiedAvatarPath)) {
        std::cerr << "[!] Error: Modified avatar not found: " << modifiedAvatarPath << std::endl;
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

        // Step 3: Find and extract the avatar asset
        std::cout << std::endl << "[3] Looking for avatar asset in profile..." << std::endl;

        std::string avatarAssetName = "";
        for (auto& folder : listing.folderEntries) {
            if (folder.folder.name == "AvatarAssets") {
                for (auto& entry : folder.fileEntries) {
                    avatarAssetName = entry.name;
                    std::cout << "    Found avatar asset: " << avatarAssetName << std::endl;
                    break;
                }
            }
        }

        if (avatarAssetName.empty()) {
            std::cerr << "    [!] No avatar asset found in profile!" << std::endl;
            std::cerr << "    [!] Profile may not have any avatar items." << std::endl;
            return 1;
        }

        // Step 4: Extract the avatar CON to temp file
        std::cout << std::endl << "[4] Extracting avatar CON..." << std::endl;
        std::string tempAvatarCon = outputProfilePath + "_avatar.con";
        std::string avatarPath = "AvatarAssets\\" + avatarAssetName;

        profilePackage.ExtractFile(avatarPath, tempAvatarCon, printProgress, NULL);
        std::cout << std::endl << "    Extracted to: " << tempAvatarCon << std::endl;

        profilePackage.Close();

        // Step 5: Open the avatar CON and replace the STRB data
        std::cout << std::endl << "[5] Opening avatar CON package..." << std::endl;
        {
            StfsPackage avatarPackage(tempAvatarCon);

            std::cout << "    Content Type: 0x" << std::hex << avatarPackage.metaData->contentType << std::dec << std::endl;

            // List files in avatar CON
            StfsFileListing avatarListing = avatarPackage.GetFileListing();
            std::cout << "    Files in avatar package:" << std::endl;
            for (auto& entry : avatarListing.fileEntries) {
                std::cout << "      - " << entry.name << " (" << entry.fileSize << " bytes)" << std::endl;
            }

            // Replace asset_v2.bin with our modified data
            std::cout << std::endl << "[6] Replacing asset_v2.bin with modified data..." << std::endl;
            std::cout << "    Modified avatar size: " << fs::file_size(modifiedAvatarPath) << " bytes" << std::endl;

            avatarPackage.ReplaceFile(modifiedAvatarPath, "asset_v2.bin", printProgress, NULL);
            std::cout << std::endl << "    Replaced successfully!" << std::endl;

            // Rehash the avatar package
            std::cout << std::endl << "[7] Rehashing avatar package..." << std::endl;
            avatarPackage.Rehash();
            std::cout << "    Rehash complete!" << std::endl;

            avatarPackage.Close();
        }

        // Step 6: Re-inject the modified avatar CON back into the profile
        std::cout << std::endl << "[8] Re-opening profile to inject modified avatar..." << std::endl;
        {
            StfsPackage profilePackage2(outputProfilePath);

            std::cout << std::endl << "[9] Injecting modified avatar CON..." << std::endl;
            profilePackage2.ReplaceFile(tempAvatarCon, avatarPath, printProgress, NULL);
            std::cout << std::endl << "    Injected successfully!" << std::endl;

            // Rehash the profile
            std::cout << std::endl << "[10] Rehashing profile..." << std::endl;
            profilePackage2.Rehash();
            std::cout << "     Rehash complete!" << std::endl;

            profilePackage2.Close();
        }

        // Clean up temp file
        std::cout << std::endl << "[11] Cleaning up temp files..." << std::endl;
        fs::remove(tempAvatarCon);
        std::cout << "     Done!" << std::endl;

    } catch (std::exception& e) {
        std::cerr << "    Error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << std::endl << "=== INJECTION COMPLETE ===" << std::endl;
    std::cout << std::endl;
    std::cout << "Output profile: " << outputProfilePath << std::endl;
    std::cout << std::endl;
    std::cout << "NEXT STEPS:" << std::endl;
    std::cout << "  1. Open in Horizon" << std::endl;
    std::cout << "  2. Change Profile ID to match your console" << std::endl;
    std::cout << "  3. Rehash and Resign" << std::endl;
    std::cout << "  4. Copy to USB" << std::endl;

    return 0;
}
