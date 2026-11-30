#ifndef POP3_CONTROLLER_H
#define POP3_CONTROLLER_H

#include <string>

#include "cli_view.h"
#include "email_storage.h"
#include "pop3_client.h"

class POP3ClientController {
private:
    POP3Client client;
    EmailStorage storage;
    CLIView view;
    bool running;

    void handleCommand(const std::string& cmdLine);

public:
    explicit POP3ClientController(const std::string& inboxDir = "Inbox");
    void run();
};

#endif // POP3_CONTROLLER_H