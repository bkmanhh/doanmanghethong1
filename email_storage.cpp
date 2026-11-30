#include "email_storage.h"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iostream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

EmailStorage::EmailStorage(const std::string& dir) : inboxDir(dir) {}

bool EmailStorage::ensureInboxDir() const {
    if (inboxDir.empty()) {
        return false;
    }
#ifdef _WIN32
    int ret = _mkdir(inboxDir.c_str());
#else
    int ret = mkdir(inboxDir.c_str(), 0755);
#endif
    if (ret == 0) {
        return true;
    }
    if (errno == EEXIST) {
        return true;
    }
    return false;
}

std::string EmailStorage::sanitizeName(const std::string& uid) const {
    std::string safe;
    safe.reserve(uid.size());
    for (unsigned char ch : uid) {
        if ((ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') ||
            ch == '-' || ch == '_' || ch == '.') {
            safe.push_back(static_cast<char>(ch));
        } else {
            safe.push_back('_');
        }
    }
    if (safe.empty()) {
        safe = "email";
    }
    return safe;
}

std::string EmailStorage::getEmailFilePath(const std::string& uid) const {
    std::string cleanUid = sanitizeName(uid);
    char sep = '/';
#ifdef _WIN32
    sep = '\\';
#endif
    if (!inboxDir.empty() && (inboxDir.back() == '/' || inboxDir.back() == '\\')) {
        return inboxDir + cleanUid + ".eml";
    }
    return inboxDir + sep + cleanUid + ".eml";
}

bool EmailStorage::saveEmail(const std::string& uid, const std::string& data) const {
    if (!ensureInboxDir()) {
        std::cerr << "Khong the tao hoac truy cap thu muc " << inboxDir << std::endl;
        return false;
    }

    std::string filePath = getEmailFilePath(uid);
    std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        std::cerr << "Khong the mo file de ghi: " << filePath << std::endl;
        return false;
    }

    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    return out.good();
}

bool EmailStorage::removeFile(const std::string& path) const {
    if (path.empty()) {
        return false;
    }
    return std::remove(path.c_str()) == 0;
}