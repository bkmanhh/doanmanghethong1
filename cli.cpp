#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include "cli.h"

using namespace std;

CmdLineInterface::CmdLineInterface()
{
    numCommands = 0;
    cmdDefaulID = 0;
    cmdPrompt = "cli>";
    bRunning = false;
}

CmdLineInterface::CmdLineInterface(const string& prompt)
{
    numCommands = 0;
    cmdDefaulID = 0;
    cmdPrompt = prompt;
    bRunning = false;
}

void CmdLineInterface::clearScreen()
{
#ifdef __linux__
    system("clear");
#elif _WIN32
    system("cls");
#endif
}

void CmdLineInterface::setCmdPrompt(const string& prompt)
{
    this->cmdPrompt = prompt;
}

void CmdLineInterface::showCmdPrompt()
{
    cout << this->cmdPrompt;
}

void CmdLineInterface::addCmd(const string& name, CLI_CMD_FUNC f)
{
    this->cmdDoFunc[this->numCommands] = f;
    cmdNameList[this->numCommands] = name;
    this->numCommands++;
}

void CmdLineInterface::initCmd()
{
}

void CmdLineInterface::initConsole()
{
}

void CmdLineInterface::readCmd(string& cmd)
{
    getline(cin, cmd);
}

unsigned short CmdLineInterface::parseCmd(const string& cmd, string cmd_argv[], int& cmd_argc)
{
    cmd_argc = 0;

    if (!cmd.empty())
    {
        istringstream iss(cmd);
        while (iss.good() && cmd_argc < CMD_MAX_ARG_NUM)
        {
            iss >> cmd_argv[cmd_argc++];
        }
    }

    if (cmd_argc > 0)
    {
        for (unsigned short i = 0; i < this->numCommands; i++)
        {
            if (cmd_argv[0] == cmdNameList[i])
                return i;
        }
        if (cmd_argv[0] == CMD_QUIT_NAME)
            return CMD_QUIT_ID;
    }
    else
        return CMD_NOOP_ID;
    return CMD_UNKNOWN_ID;
}

void CmdLineInterface::doUnknown()
{
    cout << "Lenh khong duoc ho tro\nGo lenh help de duoc tro giup\n";
}

void CmdLineInterface::doQuit()
{
    this->bRunning = false;
    cout << "Chuong trinh ket thuc\n";
}

void CmdLineInterface::doCmd(unsigned short id, string cmd_argv[], int cmd_argc)
{
    if (id == CMD_NOOP_ID)
    {
        return;
    }
    else if (id == CMD_UNKNOWN_ID)
    {
        doUnknown();
    }
    else if (id == CMD_QUIT_ID)
    {
        doQuit();
    }
    else
    {
        CLI_CMD_FUNC f = this->cmdDoFunc[id];
        if (f != NULL)
            (this->*f)(cmd_argv, cmd_argc);
    }
}

void CmdLineInterface::run(char* initArgv[], int initArgc)
{
    string cmd;
    string cmdArgArray[CMD_MAX_ARG_NUM];
    int cmdArgCount;
    unsigned short cid;
    bRunning = true;

    if (initArgc > 1 && numCommands > cmdDefaulID)
    {
        for (int i = 0; i < initArgc; ++i)
        {
            cmdArgArray[i] = initArgv[i];
        }
        cmdArgCount = initArgc;
        doCmd(cmdDefaulID, cmdArgArray, cmdArgCount);
    }

    while (bRunning)
    {
        showCmdPrompt();
        readCmd(cmd);
        cid = parseCmd(cmd, cmdArgArray, cmdArgCount);
        doCmd(cid, cmdArgArray, cmdArgCount);
    }
}

void CmdLineInterface::run()
{
    string cmd;
    string cmdArgArray[CMD_MAX_ARG_NUM];
    int cmdArgCount;
    unsigned short cid;
    bRunning = true;
    while (bRunning)
    {
        showCmdPrompt();
        readCmd(cmd);
        cid = parseCmd(cmd, cmdArgArray, cmdArgCount);
        doCmd(cid, cmdArgArray, cmdArgCount);
    }
}

// ============================================================
// Cac ham hien thi va nhap lieu POP3 (truoc day nam trong CLIView)
// ============================================================

void CmdLineInterface::showWelcome()
{
    cout << "POP3 Client" << endl;
}

void CmdLineInterface::showHelp()
{
    cout << left << setw(36) << "open <host> [port]" << "Ket noi POP3 server (mac dinh port 110)" << endl;
    cout << left << setw(36) << "login <user>" << "Dang nhap (nhap user truoc, mat khau sau)" << endl;
    cout << left << setw(36) << "list" << "Xem danh sach email (LIST / UIDL)" << endl;
    cout << left << setw(36) << "retr <stt>" << "Tai email ve thu muc Inbox (.eml)" << endl;
    cout << left << setw(36) << "dele <stt>" << "Danh dau xoa email (DELE)" << endl;
    cout << left << setw(36) << "close" << "Dong ket noi hien tai" << endl;
    cout << left << setw(36) << "quit" << "Thoat chuong trinh (QUIT)" << endl;
    cout << left << setw(36) << "help" << "Xem danh sach lenh" << endl;
}

string CmdLineInterface::readCommandLine()
{
    cout << "pop3client>";
    string line;
    if (!getline(cin, line)) {
        return "quit";
    }
    size_t start = line.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

string CmdLineInterface::readPassword()
{
    cout << "Password: ";
    string pass;
    if (!getline(cin, pass)) {
        return "";
    }
    size_t end = pass.find_last_not_of("\r\n");
    if (end == string::npos) {
        return "";
    }
    return pass.substr(0, end + 1);
}

void CmdLineInterface::showMessage(const string& msg)
{
    cout << msg << endl;
}

void CmdLineInterface::showEmailList(const vector<EmailInfo>& emails)
{
    if (emails.empty()) {
        cout << "Hop thu hien tai khong co email nao." << endl;
        return;
    }

    cout << left
         << setw(6) << "STT"
         << setw(24) << "UID"
         << setw(14) << "Kich thuoc(B)"
         << "Trang thai" << endl;

    for (const auto& item : emails) {
        string status = item.deleted ? "DELETED" : (item.downloaded ? "DOWNLOADED" : "UNREAD");
        cout << left
             << setw(6) << item.msgNumber
             << setw(24) << (item.uid.empty() ? "-" : item.uid)
             << setw(14) << item.sizeOctets
             << status << endl;
    }
}

void CmdLineInterface::showEmailContent(int msgNum, const string& content, const string& savedPath)
{
    cout << "--- Noi dung email #" << msgNum << " ---" << endl;
    cout << content << endl;
    if (!savedPath.empty()) {
        cout << "Da luu file: " << savedPath << endl;
    }
}