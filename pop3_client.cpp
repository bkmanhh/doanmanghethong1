#include "pop3_client.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {
constexpr size_t LINE_BUF_SIZE = 4096;

bool startsWith(const std::string& str, const std::string& prefix) {
    return str.compare(0, prefix.size(), prefix) == 0;
}

std::string trimCr(std::string s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    return s;
}

std::string sanitizeUidFileName(const std::string& uid) {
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
    return safe.empty() ? "email" : safe;
}

bool isEmailSavedLocally(const std::string& uid) {
    if (uid.empty()) {
        return false;
    }
    std::string clean = sanitizeUidFileName(uid);
    std::ifstream f1("Inbox/" + clean + ".eml", std::ios::binary);
    if (f1.good()) {
        return true;
    }
    std::ifstream f2("Inbox\\" + clean + ".eml", std::ios::binary);
    return f2.good();
}
} // namespace

POP3Client::POP3Client(int maxLogin)
    : state(POP3State::CLOSED),
      failedLoginCount(0),
      maxLoginAttempts(maxLogin > 0 ? maxLogin : 3) {}

POP3Client::~POP3Client() {
    if (isConnected() || state != POP3State::CLOSED) {
        close();
    }
}

bool POP3Client::sendCommand(const std::string& cmd) {
    if (!isConnected()) {
        return false;
    }
    std::string wire = cmd + "\r\n";
    int sent = sendStringRequest(wire);
    return sent > 0 && static_cast<size_t>(sent) == wire.size();
}

bool POP3Client::recvSingleLine(std::string& resp) {
    char buf[LINE_BUF_SIZE];
    int bytes = recvGetLine(buf, LINE_BUF_SIZE);
    if (bytes <= 0) {
        return false;
    }
    resp = trimCr(std::string(buf));
    return true;
}

bool POP3Client::recvMultiLine(std::vector<std::string>& lines) {
    lines.clear();
    while (true) {
        char buf[LINE_BUF_SIZE];
        int bytes = recvGetLine(buf, LINE_BUF_SIZE);
        if (bytes <= 0) {
            return false;
        }
        std::string line = trimCr(std::string(buf));
        if (line == ".") {
            break;
        }
        lines.push_back(line);
    }
    return true;
}

bool POP3Client::parseStatResponse(const std::string& resp, int& msgCount, long& totalBytes) {
    if (!startsWith(resp, "+OK")) {
        return false;
    }
    std::istringstream iss(resp.substr(3));
    if (!(iss >> msgCount >> totalBytes)) {
        msgCount = 0;
        totalBytes = 0;
    }
    return true;
}

bool POP3Client::parseListLine(const std::string& line, int& msgNum, long& sizeOctets) {
    std::istringstream iss(line);
    return static_cast<bool>(iss >> msgNum >> sizeOctets);
}

bool POP3Client::parseUidlLine(const std::string& line, int& msgNum, std::string& uid) {
    std::istringstream iss(line);
    if (!(iss >> msgNum >> uid)) {
        return false;
    }
    return !uid.empty();
}

std::string POP3Client::unstuffAndJoin(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& rawLine : lines) {
        std::string line = rawLine;
        if (line.size() >= 2 && line[0] == '.' && line[1] == '.') {
            line.erase(0, 1);
        }
        out += line;
        out += "\r\n";
    }
    return out;
}

bool POP3Client::open(const std::string& host, unsigned short port) {
    if (state != POP3State::CLOSED) {
        return false;
    }
    emails.clear();
    failedLoginCount = 0;

    if (!TcpClient::open(host, port)) {
        state = POP3State::CLOSED;
        return false;
    }

    localsocket.setTimeOut(30);

    std::string greeting;
    if (!recvSingleLine(greeting)) {
        close();
        return false;
    }

    if (!startsWith(greeting, "+OK")) {
        close();
        return false;
    }

    state = POP3State::AUTHORIZATION;
    return true;
}

bool POP3Client::login(const std::string& user, const std::string& pass, std::string& statusMsg) {
    if (state != POP3State::AUTHORIZATION) {
        statusMsg = "Phien khong o trang thai AUTHORIZATION.";
        return false;
    }

    std::string resp;
    if (!sendCommand("USER " + user) || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh USER.";
        return false;
    }

    if (!startsWith(resp, "+OK")) {
        failedLoginCount++;
        statusMsg = "Lenh USER that bai: " + resp;
        if (failedLoginCount >= maxLoginAttempts) {
            std::string quitMsg;
            quit(quitMsg);
            statusMsg += " (Vuot qua so lan dang nhap sai cho phep, da dong ket noi).";
        }
        return false;
    }

    if (!sendCommand("PASS " + pass) || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh PASS.";
        return false;
    }

    if (!startsWith(resp, "+OK")) {
        failedLoginCount++;
        statusMsg = "Dang nhap that bai: " + resp;
        if (failedLoginCount >= maxLoginAttempts) {
            std::string quitMsg;
            quit(quitMsg);
            statusMsg += " (Nhap sai qua " + std::to_string(maxLoginAttempts) + " lan, da dong ket noi).";
        }
        return false;
    }

    failedLoginCount = 0;
    state = POP3State::TRANSACTION;

    int msgCount = 0;
    long totalBytes = 0;
    std::string statResp;
    if (sendCommand("STAT") && recvSingleLine(statResp)) {
        parseStatResponse(statResp, msgCount, totalBytes);
    }

    statusMsg = "Dang nhap thanh cong. Tong so thu: " + std::to_string(msgCount) +
                ", Dung luong: " + std::to_string(totalBytes) + " bytes.";
    return true;
}

bool POP3Client::listEmails(std::string& statusMsg) {
    if (state != POP3State::TRANSACTION) {
        statusMsg = "Ban chua dang nhap hop thu hoac phien khong o trang thai TRANSACTION.";
        return false;
    }

    std::string resp;
    std::vector<std::string> listLines;
    if (!sendCommand("LIST") || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh LIST.";
        return false;
    }
    if (!startsWith(resp, "+OK")) {
        statusMsg = "Lenh LIST tra ve loi: " + resp;
        return false;
    }
    if (!recvMultiLine(listLines)) {
        statusMsg = "Loi khi nhan danh sach LIST tu server.";
        return false;
    }

    std::vector<std::string> uidlLines;
    if (!sendCommand("UIDL") || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh UIDL.";
        return false;
    }
    if (!startsWith(resp, "+OK")) {
        statusMsg = "Lenh UIDL tra ve loi: " + resp;
        return false;
    }
    if (!recvMultiLine(uidlLines)) {
        statusMsg = "Loi khi nhan danh sach UIDL tu server.";
        return false;
    }

    std::vector<EmailInfo> parsed;
    parsed.reserve(listLines.size());
    for (const auto& line : listLines) {
        int num = 0;
        long sz = 0;
        if (parseListLine(line, num, sz)) {
            EmailInfo info;
            info.msgNumber = num;
            info.sizeOctets = sz;
            info.deleted = false;
            info.downloaded = false;
            parsed.push_back(info);
        }
    }

    for (const auto& line : uidlLines) {
        int num = 0;
        std::string uid;
        if (parseUidlLine(line, num, uid)) {
            for (auto& item : parsed) {
                if (item.msgNumber == num) {
                    item.uid = uid;
                    for (const auto& oldItem : emails) {
                        if (!oldItem.uid.empty() && oldItem.uid == uid) {
                            item.downloaded = oldItem.downloaded;
                            item.deleted = oldItem.deleted;
                            break;
                        }
                    }
                    if (!item.downloaded && isEmailSavedLocally(uid)) {
                        item.downloaded = true;
                    }
                    break;
                }
            }
        }
    }

    emails = std::move(parsed);
    statusMsg = "Lay danh sach email thanh cong (" + std::to_string(emails.size()) + " thu).";
    return true;
}

bool POP3Client::retrieveEmail(int n, std::string& content, std::string& statusMsg) {
    if (state != POP3State::TRANSACTION) {
        statusMsg = "Phien khong o trang thai TRANSACTION.";
        return false;
    }
    if (n <= 0 || static_cast<size_t>(n) > emails.size()) {
        statusMsg = "So thu tu email khong hop le.";
        return false;
    }

    EmailInfo& target = emails[static_cast<size_t>(n - 1)];
    if (target.deleted) {
        statusMsg = "Email thu " + std::to_string(n) + " da bi danh dau xoa.";
        return false;
    }

    std::string resp;
    if (!sendCommand("RETR " + std::to_string(n)) || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh RETR.";
        return false;
    }
    if (!startsWith(resp, "+OK")) {
        statusMsg = "Server tu choi RETR: " + resp;
        return false;
    }

    std::vector<std::string> bodyLines;
    if (!recvMultiLine(bodyLines)) {
        statusMsg = "Loi khi doc noi dung email tu server.";
        return false;
    }

    content = unstuffAndJoin(bodyLines);
    target.downloaded = true;
    statusMsg = "Tai email thu " + std::to_string(n) + " thanh cong.";
    return true;
}

bool POP3Client::deleteEmail(int n, std::string& statusMsg) {
    if (state != POP3State::TRANSACTION) {
        statusMsg = "Phien khong o trang thai TRANSACTION.";
        return false;
    }
    if (n <= 0 || static_cast<size_t>(n) > emails.size()) {
        statusMsg = "So thu tu email khong hop le.";
        return false;
    }

    EmailInfo& target = emails[static_cast<size_t>(n - 1)];
    if (target.deleted) {
        statusMsg = "Email thu " + std::to_string(n) + " da duoc danh dau xoa truoc do.";
        return false;
    }

    std::string resp;
    if (!sendCommand("DELE " + std::to_string(n)) || !recvSingleLine(resp)) {
        statusMsg = "Loi giao tiep khi gui lenh DELE.";
        return false;
    }
    if (!startsWith(resp, "+OK")) {
        statusMsg = "Lenh DELE that bai: " + resp;
        return false;
    }

    target.deleted = true;
    statusMsg = "Da danh dau xoa email thu " + std::to_string(n) + " (" + resp + ").";
    return true;
}

bool POP3Client::quit(std::string& statusMsg) {
    if (state == POP3State::CLOSED) {
        statusMsg = "Phien dang o trang thai CLOSED.";
        return true;
    }

    std::string resp;
    bool ok = false;
    if (isConnected() && (state == POP3State::AUTHORIZATION || state == POP3State::TRANSACTION)) {
        if (state == POP3State::TRANSACTION) {
            state = POP3State::UPDATE;
        }
        if (sendCommand("QUIT") && recvSingleLine(resp)) {
            ok = startsWith(resp, "+OK");
        }
    }

    close();
    statusMsg = ok ? ("Dang xuat thanh cong: " + resp) : "Da dong ket noi phien POP3.";
    return true;
}

void POP3Client::close() {
    if (isConnected()) {
        TcpClient::close();
    }
    emails.clear();
    failedLoginCount = 0;
    state = POP3State::CLOSED;
}