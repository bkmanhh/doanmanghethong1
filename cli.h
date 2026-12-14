#ifndef _CLI_H_
#define _CLI_H_

#include <string>
#include <vector>
#include "pop3_types.h"

class CmdLineInterface;

typedef void (CmdLineInterface::*CLI_CMD_FUNC)(std::string[], int);

#define CLI_CAST(p_func_type) static_cast<CLI_CMD_FUNC>(p_func_type)

const unsigned short CMD_MAX_NUM = 64;
const unsigned short CMD_MAX_ARG_NUM = 16;

const unsigned short CMD_NOOP_ID  = CMD_MAX_NUM + 1;
const unsigned short CMD_UNKNOWN_ID = CMD_MAX_NUM;
const unsigned short CMD_QUIT_ID = CMD_MAX_NUM + 3;

const std::string CMD_QUIT_NAME = "quit";

class CmdLineInterface
{
private:
    std::string cmdPrompt;
    CLI_CMD_FUNC cmdDoFunc[CMD_MAX_NUM];
    bool bRunning;
    unsigned short numCommands;
    std::string cmdNameList[CMD_MAX_NUM];

protected:
    unsigned int cmdDefaulID;

public:
    CmdLineInterface();
    CmdLineInterface(const std::string& prompt);
    void setCmdPrompt(const std::string& prompt);
    void clearScreen();
    void showCmdPrompt();
    void addCmd(const std::string& name, CLI_CMD_FUNC f);
    void run();
    void run(char* initArgv[], int initArgc);

    // Cac ham hien thi va nhap lieu POP3 (gop tu CLIView)
    void showWelcome();
    void showHelp();
    std::string readCommandLine();
    std::string readPassword();
    void showMessage(const std::string& msg);
    void showEmailList(const std::vector<EmailInfo>& emails);
    void showEmailContent(int msgNum, const std::string& content, const std::string& savedPath);

protected:
    virtual void initCmd();
    virtual void initConsole();

private:
    void readCmd(std::string& cmd);
    unsigned short parseCmd(const std::string& cmd, std::string cmd_argv[], int& cmd_argc);
    void doUnknown();
    void doQuit();
    void doCmd(unsigned short id, std::string cmd_argv[], int cmd_argc);
};

#endif // _CLI_H_