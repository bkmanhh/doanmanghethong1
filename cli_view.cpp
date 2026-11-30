#include "cli_view.h"

#include <iomanip>
#include <iostream>

void CLIView::showWelcome() {
    std::cout << "POP3 Client" << std::endl;
}

void CLIView::showHelp() {
    std::cout << std::left << std::setw(36) << "open <host> [port]" << "Ket noi POP3 server (mac dinh port 110)" << std::endl;
    std::cout << std::left << std::setw(36) << "login <user>" << "Dang nhap (nhap user truoc, mat khau sau)" << std::endl;
    std::cout << std::left << std::setw(36) << "list" << "Xem danh sach email (LIST / UIDL)" << std::endl;
    std::cout << std::left << std::setw(36) << "retr <stt>" << "Tai email ve thu muc Inbox (.eml)" << std::endl;
    std::cout << std::left << std::setw(36) << "dele <stt>" << "Danh dau xoa email (DELE)" << std::endl;
    std::cout << std::left << std::setw(36) << "close" << "Dong ket noi hien tai" << std::endl;
    std::cout << std::left << std::setw(36) << "quit" << "Thoat chuong trinh (QUIT)" << std::endl;
    std::cout << std::left << std::setw(36) << "help" << "Xem danh sach lenh" << std::endl;
}

std::string CLIView::readCommandLine() {
    std::cout << "pop3client>";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "quit";
    }
    size_t start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

std::string CLIView::readPassword() {
    std::cout << "Password: ";
    std::string pass;
    if (!std::getline(std::cin, pass)) {
        return "";
    }
    size_t end = pass.find_last_not_of("\r\n");
    if (end == std::string::npos) {
        return "";
    }
    return pass.substr(0, end + 1);
}

void CLIView::showMessage(const std::string& msg) {
    std::cout << msg << std::endl;
}

void CLIView::showEmailList(const std::vector<EmailInfo>& emails) {
    if (emails.empty()) {
        std::cout << "Hop thu hien tai khong co email nao." << std::endl;
        return;
    }
    std::cout << std::left
              << std::setw(6) << "STT"
              << std::setw(24) << "UID"
              << std::setw(14) << "Kich thuoc(B)"
              << "Trang thai" << std::endl;
    for (const auto& item : emails) {
        std::string status = item.deleted ? "DELETED" : (item.downloaded ? "DOWNLOADED" : "UNREAD");
        std::cout << std::left
                  << std::setw(6) << item.msgNumber
                  << std::setw(24) << (item.uid.empty() ? "-" : item.uid)
                  << std::setw(14) << item.sizeOctets
                  << status << std::endl;
    }
}

void CLIView::showEmailContent(int msgNum, const std::string& content, const std::string& savedPath) {
    std::cout << "--- Noi dung email #" << msgNum << " ---" << std::endl;
    std::cout << content << std::endl;
    if (!savedPath.empty()) {
        std::cout << "Da luu file: " << savedPath << std::endl;
    }
}