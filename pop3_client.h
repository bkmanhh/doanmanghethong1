#ifndef POP3_CLIENT_H
#define POP3_CLIENT_H

#include <string>
#include <vector>

#include "pop3_types.h"
#include "tcpclient.h"

class POP3Client : public TcpClient {
private:
    POP3State state;
    int failedLoginCount;
    int maxLoginAttempts;
    std::vector<EmailInfo> emails;

    bool sendCommand(const std::string& cmd);
    bool recvSingleLine(std::string& resp);
    bool recvMultiLine(std::vector<std::string>& lines);
    bool parseStatResponse(const std::string& resp, int& msgCount, long& totalBytes);
    bool parseListLine(const std::string& line, int& msgNum, long& sizeOctets);
    bool parseUidlLine(const std::string& line, int& msgNum, std::string& uid);
    static std::string unstuffAndJoin(const std::vector<std::string>& lines);

public:
    explicit POP3Client(int maxLogin = 3);
    ~POP3Client();

    POP3State getState() const { return state; }
    int getFailedLoginCount() const { return failedLoginCount; }
    const std::vector<EmailInfo>& getEmailList() const { return emails; }

    bool open(const std::string& host, unsigned short port = 110);
    bool login(const std::string& user, const std::string& pass, std::string& statusMsg);
    bool listEmails(std::string& statusMsg);
    bool retrieveEmail(int n, std::string& content, std::string& statusMsg);
    bool deleteEmail(int n, std::string& statusMsg);
    bool quit(std::string& statusMsg);
    void close();
};

#endif 