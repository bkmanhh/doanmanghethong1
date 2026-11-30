#include "pop3_controller.h"

#include <cstdlib>
#include <limits>
#include <string>

namespace {
bool parsePositiveInt(const std::string& raw, int& outVal) {
    if (raw.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    errno = 0;
    long val = std::strtol(raw.c_str(), &endPtr, 10);
    if (errno != 0 || endPtr == raw.c_str() || *endPtr != '\0') {
        return false;
    }
    if (val <= 0 || val > std::numeric_limits<int>::max()) {
        return false;
    }
    outVal = static_cast<int>(val);
    return true;
}

bool parsePort(const std::string& raw, unsigned short& outPort) {
    if (raw.empty()) {
        outPort = 110;
        return true;
    }
    int portVal = 0;
    if (!parsePositiveInt(raw, portVal) || portVal > 65535) {
        return false;
    }
    outPort = static_cast<unsigned short>(portVal);
    return true;
}
} // namespace

POP3ClientController::POP3ClientController()
    : client(MAX_LOGIN), view(), storage("Inbox") {}

void POP3ClientController::handleConnect() {
    if (client.getState() != POP3State::CLOSED) {
        view.showMessage("Phien hien tai dang mo. Hay dang xuat truoc khi ket noi moi.");
        return;
    }

    std::string host = view.readInput("Nhap dia chi POP3 Server (IP hoac domain): ");
    if (host.empty()) {
        view.showMessage("Dia chi Server khong duoc de trong.");
        return;
    }

    std::string portStr = view.readInput("Nhap cong (mac dinh 110): ");
    unsigned short port = 110;
    if (!parsePort(portStr, port)) {
        view.showMessage("So cong khong hop le (1 - 65535).");
        return;
    }

    if (!client.open(host, port)) {
        view.showMessage("Ket noi toi POP3 Server that bai. Vui long kiem tra lai dia chi, cong hoac mang.");
        return;
    }

    view.showMessage("Ket noi thanh cong! Server san sang (trang thai AUTHORIZATION).");
}

void POP3ClientController::handleLogin() {
    if (client.getState() != POP3State::AUTHORIZATION) {
        view.showMessage("Ban can ket noi toi Server truoc khi dang nhap (trang thai AUTHORIZATION).");
        return;
    }

    std::string user = view.readInput("Nhap ten tai khoan (username): ");
    if (user.empty()) {
        view.showMessage("Ten tai khoan khong duoc de trong.");
        return;
    }

    std::string pass = view.readPassword("Nhap mat khau (password): ");

    std::string statusMsg;
    bool ok = client.login(user, pass, statusMsg);
    view.showMessage(statusMsg);

    if (!ok && client.getState() == POP3State::CLOSED) {
        view.showMessage("Phien da bi dong do dang nhap sai qua " + std::to_string(MAX_LOGIN) + " lan.");
    }
}

void POP3ClientController::handleList() {
    if (client.getState() != POP3State::TRANSACTION) {
        view.showMessage("Ban chua dang nhap hop thu (trang thai TRANSACTION).");
        return;
    }

    std::string statusMsg;
    if (!client.listEmails(statusMsg)) {
        view.showMessage(statusMsg);
        return;
    }

    view.showMessage(statusMsg);
    view.showMailList(client.getEmailList());
}

void POP3ClientController::handleDownload() {
    if (client.getState() != POP3State::TRANSACTION) {
        view.showMessage("Ban chua dang nhap hop thu (trang thai TRANSACTION).");
        return;
    }

    const auto& list = client.getEmailList();
    if (list.empty()) {
        view.showMessage("Danh sach email dang trong. Hay chon chuc nang xem danh sach email (3) truoc.");
        return;
    }

    std::string numStr = view.readInput("Nhap so thu tu email can tai: ");
    int msgNum = 0;
    if (!parsePositiveInt(numStr, msgNum) || static_cast<size_t>(msgNum) > list.size()) {
        view.showMessage("So thu tu email khong hop le.");
        return;
    }

    const EmailInfo& target = list[static_cast<size_t>(msgNum - 1)];
    if (target.deleted) {
        view.showMessage("Email nay da bi danh dau xoa, khong the tai.");
        return;
    }

    std::string content;
    std::string statusMsg;
    if (!client.retrieveEmail(msgNum, content, statusMsg)) {
        view.showMessage(statusMsg);
        return;
    }

    std::string uidForFile = target.uid.empty() ? ("msg_" + std::to_string(msgNum)) : target.uid;
    if (!storage.saveEmail(uidForFile, content)) {
        view.showMessage("Loi khi luu email xuong o dia.");
        return;
    }

    view.showMessage("Da tai va luu email thanh cong tai: " + storage.getEmailFilePath(uidForFile));
}

void POP3ClientController::handleDelete() {
    if (client.getState() != POP3State::TRANSACTION) {
        view.showMessage("Ban chua dang nhap hop thu (trang thai TRANSACTION).");
        return;
    }

    const auto& list = client.getEmailList();
    if (list.empty()) {
        view.showMessage("Danh sach email dang trong.");
        return;
    }

    std::string numStr = view.readInput("Nhap so thu tu email can danh dau xoa: ");
    int msgNum = 0;
    if (!parsePositiveInt(numStr, msgNum) || static_cast<size_t>(msgNum) > list.size()) {
        view.showMessage("So thu tu email khong hop le.");
        return;
    }

    std::string statusMsg;
    if (!client.deleteEmail(msgNum, statusMsg)) {
        view.showMessage(statusMsg);
        return;
    }

    view.showMessage(statusMsg);
}

void POP3ClientController::handleQuit() {
    std::string statusMsg;
    client.quit(statusMsg);
    view.showMessage(statusMsg);
}

void POP3ClientController::run() {
    bool running = true;
    while (running) {
        view.showMenu(client.getState());
        std::string choice = view.readInput("Chon chuc nang (1-6): ");

        if (choice == "1") {
            handleConnect();
        } else if (choice == "2") {
            handleLogin();
        } else if (choice == "3") {
            handleList();
        } else if (choice == "4") {
            handleDownload();
        } else if (choice == "5") {
            handleDelete();
        } else if (choice == "6") {
            handleQuit();
            running = false;
        } else {
            view.showMessage("Lua chon khong hop le. Vui long nhap tu 1 den 6.");
        }
    }
}