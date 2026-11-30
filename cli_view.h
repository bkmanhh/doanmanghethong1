#ifndef CLI_VIEW_H
#define CLI_VIEW_H

#include <string>
#include <vector>

#include "pop3_types.h"

class CLIView {
public:
    void showWelcome();
    void showHelp();
    std::string readCommandLine();
    std::string readPassword();
    void showMessage(const std::string& msg);
    void showEmailList(const std::vector<EmailInfo>& emails);
    void showEmailContent(int msgNum, const std::string& content, const std::string& savedPath);
};

#endif // CLI_VIEW_H