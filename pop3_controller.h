// pop3_controller.h
#ifndef POP3_CONTROLLER_H
#define POP3_CONTROLLER_H

#include "cli_view.h"
#include "email_storage.h"
#include "pop3_client.h"

class POP3ClientController {
private:
    static constexpr int MAX_LOGIN = 3;

    POP3Client client;
    CLIView view;
    EmailStorage storage;

    void handleConnect();
    void handleLogin();
    void handleList();
    void handleDownload();
    void handleDelete();
    void handleQuit();

public:
    POP3ClientController();
    void run();
};

#endif 
