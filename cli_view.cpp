// cli_view.cpp
#include "cli_view.h"

#include <iomanip>

#ifdef _WIN32
#include <conio.h>
#endif

CLIView::CLIView(std::istream& in, std::ostream& out)
    : input(in), output(out) {}

void CLIView::showMenu(POP3State state) const {
    std::string stateLabel = "CLOSED";
    switch (state) {
        case POP3State::CLOSED:
            stateLabel = "CLOSED";
            break;
        case POP3State::AUTHORIZATION:
            stateLabel = "AUTHORIZATION";
            break;
        case POP3State::TRANSACTION:
            stateLabel = "TRANSACTION";
            break;
        case POP3State::UPDATE:
            stateLabel = "UPDATE";
            break;
    }

    output << "\n================ POP3 CLIENT ================" << '\n';
    output << "Trang thai phien: " << stateLabel << '\n';
    output << "1. Ket noi toi POP3 Server" << '\n';
    output << "2. Dang nhap hop thu (USER / PASS)" << '\n';
    output << "3. Xem danh sach email (LIST / UIDL)" << '\n';
    output << "4. Tai email ve may (.eml)" << '\n';
    output << "5. Danh dau xoa email (DELE)" << '\n';
    output << "6. Dang xuat / Thoat phien (QUIT)" << '\n';
    output << "=============================================" << '\n';
}

std::string CLIView::readInput(const std::string& prompt) const {
    if (!prompt.empty()) {
        output << prompt;
        output.flush();
    }
    std::string line;
    if (!std::getline(input, line)) {
        return "";
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

std::string readPasswordFallback(std::istream& in, std::ostream& out, const std::string& prompt) {
    out << prompt;
    out.flush();
    std::string pass;
    if (!std::getline(in, pass)) {
        return "";
    }
    if (!pass.empty() && pass.back() == '\r') {
        pass.pop_back();
    }
    return pass;
}

std::string CLIView::readPassword(const std::string& prompt) const {
#ifdef _WIN32
    if (&input == &std::cin) {
        output << prompt;
        output.flush();
        std::string pass;
        char ch;
        while ((ch = _getch()) != '\r' && ch != '\n') {
            if (ch == '\b' || ch == 127) {
                if (!pass.empty()) {
                    pass.pop_back();
                    output << "\b \b";
                    output.flush();
                }
            } else if (static_cast<unsigned char>(ch) >= 32) {
                pass.push_back(ch);
                output << '*';
                output.flush();
            }
        }
        output << '\n';
        return pass;
    }
#endif
    return readPasswordFallback(input, output, prompt);
}

void CLIView::showMessage(const std::string& msg) const {
    output << msg << '\n';
}

void CLIView::showMailList(const std::vector<EmailInfo>& emails) const {
    if (emails.empty()) {
        output << "Hop thu rong." << '\n';
        return;
    }

    output << "\n--- DANH SACH EMAIL ---" << '\n';
    output << std::left
           << std::setw(6) << "STT"
           << std::setw(28) << "UID"
           << std::setw(16) << "Kich thuoc (B)"
           << "Trang thai" << '\n';
    output << "----------------------------------------------------------------" << '\n';

    for (const auto& mail : emails) {
        std::string status = mail.deleted ? "[Da xoa]" : (mail.downloaded ? "[Da tai]" : "Binh thuong");
        output << std::left
               << std::setw(6) << mail.msgNumber
               << std::setw(28) << mail.uid
               << std::setw(16) << mail.sizeOctets
               << status << '\n';
    }
}