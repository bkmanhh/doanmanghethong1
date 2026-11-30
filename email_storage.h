#ifndef EMAIL_STORAGE_H
#define EMAIL_STORAGE_H

#include <string>

class EmailStorage {
private:
    std::string inboxDir;

public:
    explicit EmailStorage(const std::string& dir = "Inbox");

    bool ensureInboxDir() const;
    std::string sanitizeName(const std::string& uid) const;
    bool saveEmail(const std::string& uid, const std::string& data) const;
    bool removeFile(const std::string& path) const;
    std::string getEmailFilePath(const std::string& uid) const;
};

#endif