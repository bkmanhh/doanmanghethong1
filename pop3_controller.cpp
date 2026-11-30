#include "pop3_controller.h"

#include <cctype>
#include <cstdlib>
#include <sstream>
#include <vector>

namespace {
std::string toLowerCopy(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

bool parsePositiveInt(const std::string& s, int& outVal) {
    if (s.empty()) {
        return false;
    }
    for (char ch : s) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    outVal = std::atoi(s.c_str());
    return outVal > 0;
}

bool parsePort(const std::string& s, unsigned short& outPort) {
    int val = 0;
    if (!parsePositiveInt(s, val) || val > 65535) {
        return false;
    }
    outPort = static_cast<unsigned short>(val);
    return true;
}
} // namespace

POP3ClientController::POP3ClientController(const std::string& inboxDir)
    : client(3), storage(inboxDir), running(true) {}

void POP3ClientController::run() {
    view.showWelcome();
    while (running) {
        std::string cmdLine = view.readCommandLine();
        if (cmdLine.empty()) {
            continue;
        }
        handleCommand(cmdLine);
    }
}

void POP3ClientController::handleCommand(const std::string& cmdLine) {
    std::istringstream iss(cmdLine);
    std::vector<std::string> tokens;
    std::string tok;
    while (iss >> tok) {
        tokens.push_back(tok);
    }
    if (tokens.empty()) {
        return;
    }

    std::string cmd = toLowerCopy(tokens[0]);

    if (cmd == "help" || cmd == "?") {
        view.showHelp();
        return;
    }

    if (cmd == "open") {
        std::string host;
        unsigned short port = 110;

        if (tokens.size() == 2) {
            host = tokens[1];
        } else if (tokens.size() == 3) {
            host = tokens[1];
            if (!parsePort(tokens[2], port)) {
                view.showMessage("Port khong hop le (1-65535).");
                return;
            }
        } else {
            view.showMessage("Cu phap: open <host> [port]");
            return;
        }

        if (client.getState() != POP3State::CLOSED) {
            std::string closeMsg;
            client.quit(closeMsg);
        }

        if (!client.open(host, port)) {
            view.showMessage("Khong ket noi duoc toi POP3 server " + host + ":" + std::to_string(port));
            return;
        }

        view.showMessage("Da ket noi toi " + host + ":" + std::to_string(port));
        return;
    }

    if (cmd == "login") {
        if (tokens.size() != 2) {
            view.showMessage("Cu phap: login <user>");
            return;
        }

        std::string user = tokens[1];
        std::string pass = view.readPassword();

        std::string statusMsg;
        if (!client.login(user, pass, statusMsg)) {
            view.showMessage(statusMsg);
            if (client.getState() == POP3State::CLOSED) {
                view.showMessage("Phien da dong.");
            }
            return;
        }

        view.showMessage(statusMsg);
        return;
    }

    if (cmd == "list") {
        std::string statusMsg;
        if (client.listEmails(statusMsg)) {
            view.showEmailList(client.getEmailList());
        } else {
            view.showMessage(statusMsg);
        }
        return;
    }

    if (cmd == "retr") {
        int msgNum = 0;
        if (tokens.size() != 2 || !parsePositiveInt(tokens[1], msgNum)) {
            view.showMessage("Cu phap: retr <stt>");
            return;
        }

        std::string content;
        std::string statusMsg;
        if (!client.retrieveEmail(msgNum, content, statusMsg)) {
            view.showMessage(statusMsg);
            return;
        }

        std::string uid;
        const auto& list = client.getEmailList();
        if (static_cast<size_t>(msgNum) <= list.size()) {
            uid = list[static_cast<size_t>(msgNum - 1)].uid;
        }
        if (uid.empty()) {
            uid = "msg_" + std::to_string(msgNum);
        }

        std::string savedPath;
        if (storage.saveEmail(uid, content)) {
            savedPath = storage.getEmailFilePath(uid);
        } else {
            view.showMessage("Canh bao: Khong luu duoc file .eml vao thu muc Inbox.");
        }

        view.showEmailContent(msgNum, content, savedPath);
        return;
    }

    if (cmd == "dele") {
        int msgNum = 0;
        if (tokens.size() != 2 || !parsePositiveInt(tokens[1], msgNum)) {
            view.showMessage("Cu phap: dele <stt>");
            return;
        }

        std::string statusMsg;
        client.deleteEmail(msgNum, statusMsg);
        view.showMessage(statusMsg);
        return;
    }

    if (cmd == "close") {
        std::string statusMsg;
        client.quit(statusMsg);
        view.showMessage(statusMsg);
        return;
    }

    if (cmd == "quit" || cmd == "exit") {
        std::string statusMsg;
        client.quit(statusMsg);
        view.showMessage(statusMsg);
        running = false;
        return;
    }

    view.showMessage("Lenh khong hop le. Go 'help' de xem danh sach lenh.");
}