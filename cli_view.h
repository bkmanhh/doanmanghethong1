#ifndef CLI_VIEW_H
#define CLI_VIEW_H

#include <iostream>
#include <string>
#include <vector>

#include "pop3_types.h"

class CLIView {
private:
    std::istream& input;
    std::ostream& output;

public:
    CLIView(std::istream& in = std::cin, std::ostream& out = std::cout);

    void showMenu(POP3State state) const;
    std::string readInput(const std::string& prompt = "") const;
    std::string readPassword(const std::string& prompt = "Nhap mat khau: ") const;
    void showMessage(const std::string& msg) const;
    void showMailList(const std::vector<EmailInfo>& emails) const;
};

#endif 